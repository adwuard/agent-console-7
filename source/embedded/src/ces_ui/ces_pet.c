/** The assistant's little duck. Timing is independent of display refresh rate. */
#include "ces_pet.h"
#include "ces_pet_frames.h"
#include "ces_i18n.h"
#include "ces_settings.h"
#include "ces_theme.h"
#include "ces_ui.h"
#include "tal_api.h"
#include <math.h>
#include <string.h>

#define PET_KEY "ces_pet_v1"
#define TOP 84
#define GROUND 374
#define STAGE_HEIGHT (CES_USER_Y - TOP - 8)
#define CENTER 512
#define MIN_X 332
#define MAX_X 692
#define HEARTS 5
#define MAX_XP 45
#define SLEEP_AFTER 11000
#define WALK_AFTER 3400
#define DRESS_REVEAL 1500

typedef enum { IDLE, WALK, CUDDLE, JUMP, FEED, DRESS, NAP, PERFORM } ACTION;
typedef struct {
    uint8_t orb, suit, xp;
} PROFILE;
typedef struct {
    lv_obj_t *root, *orb, *actor, *level, *treat, *wardrobe, *suits[PET_SUITS];
    PROFILE profile;
    ACTION action;
    uint32_t start, last_play, walk_ms, rewarded;
    int x, from, goal, rise, fx, drawn_x;
    uint8_t previous, shown_suit, idle_index, trick_index, bill;
    CES_PET_CUE playing, pending, after_page, last_cue;
    CES_PET_EFFECT effect;
    uint32_t emotion_at;
    int sway;
    bool model_story;
    bool pressed, visible, reduced, left, next_left, danced;
    CES_PET_POSE pose;
    CES_ORB_STATE_E voice;
    const lv_image_dsc_t *frame;
} PET;
static PET pet;

static void start(ACTION a)
{
    pet.action = a;
    pet.start = lv_tick_get();
}

static void perform(CES_PET_CUE cue, bool model)
{
    pet.playing = cue;
    pet.model_story = model;
    start(PERFORM);
}

void ces_pet_return(CES_PET_CUE story)
{
    if (ces_pet_enabled()) pet.after_page = story;
}

void ces_pet_emotion(const char *name)
{
    if (!ces_pet_enabled()) return;
    CES_PET_CUE cue = ces_pet_cue(name);
    /* The SDK also sends NEUTRAL when the speaker stops. Leave the
     * final reaction intact. Never keep a pointer to the SDK message. */
    if (!cue || (cue == pet.last_cue && lv_tick_elaps(pet.emotion_at) < 1800)) return;
    pet.emotion_at = lv_tick_get();
    pet.pending = pet.last_cue = cue;
    pet.after_page = CUE_NONE;
    pet.last_play = pet.emotion_at;
}

static int level(void) { return 1 + pet.profile.xp / HEARTS; }

static void update_choices(void)
{
    lv_label_set_text_fmt(pet.level, "Lv. %d", level());
    for (int i = 0; i < PET_SUITS; ++i) {
        bool selected = i == pet.profile.suit;
        lv_obj_set_style_border_color(pet.suits[i], CES_C(selected ? CES_COLOR_ACCENT : CES_COLOR_LINE), 0);
        lv_obj_set_style_border_width(pet.suits[i], selected ? 3 : 1, 0);
    }
    lv_obj_invalidate(pet.root);
}

static bool save(PROFILE profile)
{
    if (tal_kv_set(PET_KEY, (const uint8_t *)&profile, sizeof(profile)) != OPRT_OK) {
        ces_ui_toast(ces_str(CES_STR_SAVE_FAILED));
        return false;
    }
    pet.profile = profile;
    update_choices();
    return true;
}

static void reward(void)
{
    if (pet.profile.xp == MAX_XP || lv_tick_elaps(pet.rewarded) < 1000) return;
    PROFILE p = pet.profile;
    p.xp++;
    if (save(p)) pet.rewarded = lv_tick_get();
}

static void draw_sprite(lv_layer_t *layer, const lv_image_dsc_t *art, int x, int y, int sx, int sy, int opacity,
                        lv_color_t tint, int recolor)
{
    if (!art || opacity <= 0 || sx <= 0 || sy <= 0) return;
    lv_draw_image_dsc_t d;
    lv_draw_image_dsc_init(&d);
    d.src = art;
    d.opa = opacity;
    d.pivot = (lv_point_t){art->header.w / 2, art->header.h / 2};
    d.scale_x = sx;
    d.scale_y = sy;
    d.recolor = tint;
    d.recolor_opa = recolor;
    x -= d.pivot.x;
    y -= d.pivot.y;
    lv_area_t a = {x, y, x + art->header.w - 1, y + art->header.h - 1};
    lv_draw_image(layer, &d, &a);
}

static void stamp(lv_layer_t *l, const lv_image_dsc_t *img, int x, int y, int scale, int opacity)
{
    draw_sprite(l, img, x, y, scale, scale, opacity, lv_color_black(), 0);
}

/* Diffuse floor light and a contact shadow that recedes at the top of a jump. */
static void stage_draw(lv_event_t *e)
{
    lv_layer_t *l = lv_event_get_layer(e);
    lv_area_t a;
    lv_obj_get_coords(pet.root, &a);
    bool light = ces_theme_get() == CES_THEME_IVORY;
    /* The ellipse has the projected aspect of a circle seen at 20 degrees. */
    draw_sprite(l, &ces_art_pet_pool, a.x1 + CENTER, a.y1 + 167, 722, 1220, light ? 24 : 47,
                CES_C(CES_COLOR_ORB_IDLE), 255);
    draw_sprite(l, &ces_art_pet_pool, a.x1 + CENTER, a.y1 + 231, 625, 748, light ? 57 : 86,
                CES_C(CES_COLOR_ORB_IDLE), 255);
    int filled = pet.profile.xp == MAX_XP ? HEARTS : pet.profile.xp % HEARTS;
    for (int i = 0; i < HEARTS; ++i) {
        draw_sprite(l, &ces_art_pet_heart, a.x1 + 88 + 25 * i, a.y1 + 118, 208, 208, i < filled ? 255 : 212,
                    CES_C(CES_COLOR_LINE), i < filled ? 0 : 255);
    }
}

static void badge(lv_layer_t *layer, int x, int y, const char *text, int opa, bool large)
{
    lv_draw_label_dsc_t d;
    lv_draw_label_dsc_init(&d);
    d.text = text;
    d.font = large ? ces_fonts->sans_24 : ces_fonts->sans_16;
    d.color = CES_C(CES_COLOR_INK_SOFT);
    d.opa = opa;
    lv_area_t a = {x, y, x + 60, y + 35};
    lv_draw_label(layer, &d, &a);
}

/* A changing-room gag. Pick tile colours from the fluffy yellow belly.
 * The grid jitters at 8 Hz and scatters as the new outfit pops into view. */
static void mosaic(lv_layer_t *layer, int x, int ground, int age)
{
    const uint16_t *pixels = (const uint16_t *)pet.frame->data;
    int phase = age / 125;
    int spread = LV_MAX(0, age - 1210);
    for (int row = 0; row < 6; ++row)
        for (int col = 0; col < 10; ++col) {
            if ((row == 0 || row == 5) && (col == 0 || col == 9)) continue;
            int seed = col * 13 + row * 7 + phase * 11;
            int u = LV_CLAMP(78, 65 + 14 * col + (seed % 9) - 4, 177);
            int v = 157 + row * 14 + (seed * 5) % 11;
            uint16_t rgb = pixels[v * 256 + u];
            lv_color_t color =
                lv_color_make((rgb >> 11) * 255 / 31, ((rgb >> 5) & 63) * 255 / 63, (rgb & 31) * 255 / 31);
            lv_draw_rect_dsc_t tile;
            lv_draw_rect_dsc_init(&tile);
            lv_color_t candy = lv_color_hex(seed % 4 == 0 ? 0xff9d95 : seed % 4 == 1 ? 0xffcd66 : 0xffb87a);
            tile.bg_color = lv_color_mix(candy, color, 76 + seed % 4 * 21);
            tile.bg_opa = LV_MAX(0, 255 - spread * 2);
            int tx = x - 70 + col * 14 + (col - 5) * spread / 18;
            int ty = ground - 105 + row * 14 + (row - 3) * spread / 19;
            lv_area_t box = {tx, ty, tx + 13, ty + 13};
            lv_draw_rect(layer, &tile, &box);
        }
    if (pet.pose == PET_SURPRISE) badge(layer, x + 83, ground - 224, "!!", 235, true);
}

static void streak(lv_layer_t *layer, lv_color_t color, int opa, int w, int x, int y, int dx, int dy)
{
    lv_draw_line_dsc_t line;
    lv_draw_line_dsc_init(&line);
    line.color = color;
    line.opa = opa;
    line.width = w;
    line.round_start = line.round_end = true;
    line.p1 = (lv_point_precise_t){x, y};
    line.p2 = (lv_point_precise_t){x + dx, y + dy};
    lv_draw_line(layer, &line);
}

/* Keep the effects beside the head, out of the caption area. t is the
 * periodic phase, independent of the pose beats and the speech envelope. */
static void accent_draw(lv_layer_t *layer, int x, int y, int t)
{
    if (pet.effect == FX_PUFF) {
        int pulse = (int)(28 * sinf(t * .04909f));
        stamp(layer, &ces_art_pet_temper, x - 105, y - 224, 236 + pulse, 255);
    }
    if (pet.effect == FX_ALERT || pet.effect == FX_QUESTION || pet.effect == FX_DOTS) {
        const char *s = pet.effect == FX_ALERT ? "!!" : pet.effect == FX_QUESTION ? "?" : "...";
        badge(layer, x + 108, y - 237 - (int)(5 * sinf(t * .02454f)), s, 225, true);
        return;
    }
    for (int i = 0; i < 6; ++i) {
        int q = (t + 107 * i) % 256, side = (i & 1) ? 1 : -1;
        int alpha = LV_MIN(244, LV_MIN(q, 255 - q) * 6);
        int px = x + side * (100 + 12 * (i / 2) + (int)(6 * sinf(q * .025f)));
        int py = y - 93 - q * 155 / 255;
        switch (pet.effect) {
        case FX_HEARTS:
            stamp(layer, &ces_art_pet_heart, px, py, 140 + q / 3, alpha);
            break;
        case FX_SPARKS: {
            stamp(layer, &ces_art_pet_spark, px, py, 63 + alpha / 2 + (i % 3) * 18, alpha);
            break;
        }
        case FX_DRIZZLE:
            streak(layer, lv_color_hex(0x6dc7fb), alpha, 3, px - q / 18, y - 247 + q * 3 / 4, -3, 11);
            break;
        case FX_PUFF: {
            if (side < 0 && q > 135) break;
            int d = 7 + q / 15;
            lv_draw_rect_dsc_t puff;
            lv_draw_rect_dsc_init(&puff);
            puff.bg_color = lv_color_mix(lv_color_white(), lv_color_hex(0xff855f), q);
            puff.radius = LV_RADIUS_CIRCLE;
            puff.bg_opa = alpha * 2 / 3;
            lv_area_t box = {px - d / 2, py - d / 2, px + d / 2, py + d / 2};
            lv_draw_rect(layer, &puff, &box);
            break;
        }
        case FX_BUBBLES: {
            int r = 5 + q / 24;
            lv_draw_rect_dsc_t bubble;
            lv_draw_rect_dsc_init(&bubble);
            bubble.bg_color = lv_color_hex(0x8adfff);
            bubble.bg_opa = alpha / 5;
            bubble.border_color = lv_color_hex(i % 3 ? 0x76d8f6 : 0xf4b6dc);
            bubble.border_opa = alpha * 3 / 4;
            bubble.border_width = 2;
            bubble.radius = LV_RADIUS_CIRCLE;
            lv_area_t box = {px - r, py - r, px + r, py + r};
            lv_draw_rect(layer, &bubble, &box);
            streak(layer, lv_color_white(), alpha, 2, px - r / 2, py - r / 2, 2, -1);
            break;
        }
        case FX_DOZE:
            if (i % 2) badge(layer, px - 16, py, "z", alpha, q > 100);
            break;
        default:
            break;
        }
    }
}

static void actor_draw(lv_event_t *e)
{
    lv_layer_t *l = lv_event_get_layer(e);
    lv_area_t a;
    lv_obj_get_coords(pet.actor, &a);
    int x = a.x1 + 165, ground = a.y1 + GROUND - TOP;
    int depth = (pet.x - CENTER) * (pet.x - CENTER) / 1800;
    ground -= depth;
    int y = ground - pet.rise;
    int h = LV_MAX(0, pet.rise);
    int t = pet.fx;
    int scale = 256 - depth / 2;
    draw_sprite(l, &ces_art_pet_shadow, x, ground - 2, scale + h, scale + h, 208 - 3 * h, lv_color_black(), 255);
    if (pet.pose >= PET_SURPRISE) {
        if (pet.pose == PET_HIDE) x += ((t / 62) % 2) * 6 - 3;
        stamp(l, pet.frame, x, y - 125, 256, 255);
        mosaic(l, x, y, t);
        return;
    }
    stamp(l, pet.frame, x + pet.sway, y - 125 * scale / 256, scale, 255);
    if (pet.bill < PET_BILL_FRAMES) {
        /* Resting poses differ slightly in face position and head size. */
        static const struct { int8_t x, y; uint8_t shrink; } anchor[PET_SUITS] = {
            {-2, -34, 17}, {-4, -30, 36}, {-1, -36, 36}
        };
        int dx = anchor[pet.shown_suit].x, dy = anchor[pet.shown_suit].y;
        stamp(l, ces_pet_bill_frame(pet.bill), x + dx * scale / 256, y - (125 - dy) * scale / 256,
              scale * (256 - anchor[pet.shown_suit].shrink) / 256, 255);
    }
    if (pet.reduced) return;
    if (pet.effect != FX_NONE) {
        accent_draw(l, x, y, t);
    } else if (pet.action == NAP) {
        for (int i = 0; i < 3; i++) {
            int q = (t + 85 * i) % 256;
            badge(l, x + 69 + q / 5, y - 175 - q / 3, "z", LV_MIN(245, LV_MIN(q, 255 - q) * 5), q > 120);
        }
    } else if (pet.action == FEED && t < 145) {
        int size = t < 98 ? 218 : 218 * (145 - t) / 47;
        stamp(l, &ces_art_pet_cookie, x - (98 - LV_MIN(98, t)), y - 86 - LV_MIN(98, t) * 56 / 100, size, 255);
    } else if (pet.action == JUMP || pet.action == CUDDLE || pet.action == DRESS || pet.action == FEED) {
        for (int i = 0; i < 4; i++) {
            int q = t - (i % 2) * 32;
            if (q < 0 || q >= 220) continue;
            int dx = (i < 2 ? -1 : 1) * (88 + (i % 2) * 17 + q / 8);
            int dy = 135 + (i % 2) * 31 + q / 3;
            int scale = 190 + (i % 2) * 55;
            stamp(l, &ces_art_pet_heart, x + dx, y - dy, scale, LV_MIN(255, LV_MIN(q, 220 - q) * 7));
        }
    } else if (pet.voice == CES_ORB_THINK) {
        badge(l, x + 111, y - 226 - t / 32, "?", 220, true);
    }
}

static void walk_to(int x)
{
    pet.goal = LV_CLAMP(MIN_X, x, MAX_X);
    pet.from = pet.x;
    pet.walk_ms = 350 + LV_ABS(pet.goal - pet.from) * 5;
    start(WALK);
}

static void pet_touch(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
        if (pet.pressed) {
            pet.pressed = false;
            pet.last_play = lv_tick_get();
            pet.danced = false;
            start(JUMP);
        }
        return;
    }
    if (code != LV_EVENT_PRESSED) return;
    lv_indev_t *input = lv_event_get_indev(e);
    if (!input) return;
    lv_point_t p;
    lv_indev_get_point(input, &p);
    pet.last_play = lv_tick_get();
    pet.pending = pet.after_page = CUE_NONE;
    if (LV_ABS(p.x - pet.x) <= 94 && p.y >= GROUND - 249 - pet.rise) {
        pet.pressed = true;
        start(CUDDLE);
        reward();
    } else if (p.x >= 210 && p.x <= 814) {
        walk_to(p.x);
    }
}

static void choose(lv_event_t *e)
{
    int i = (int)(intptr_t)lv_event_get_user_data(e);
    pet.last_play = lv_tick_get();
    pet.pending = pet.after_page = CUE_NONE;
    if (i == PET_SUITS) {
        start(FEED);
        reward();
    } else {
        PROFILE p = pet.profile;
        p.suit = i;
        /* A second selection during the gag changes only the reveal. */
        bool changing = pet.action == DRESS && !pet.reduced && lv_tick_elaps(pet.start) < DRESS_REVEAL;
        uint8_t previous = pet.profile.suit;
        if (i == pet.profile.suit) {
            if (changing) return;
            /* Tap the equipped portrait again for a new little trick. */
            static const CES_PET_CUE tricks[] = {CUE_BUBBLES, CUE_SEARCH, CUE_STAR,   CUE_COOL,
                                                 CUE_SILLY,   CUE_RAIN,   CUE_BAKE,   CUE_NOTES,
                                                 CUE_LOVE,    CUE_ANGRY,  CUE_PUZZLE, CUE_LAUGH};
            perform(tricks[pet.trick_index++ % (sizeof(tricks) / sizeof(tricks[0]))], false);
        } else if (save(p) && !changing) {
            pet.previous = previous;
            start(DRESS);
        }
    }
}

static lv_obj_t *label(lv_obj_t *parent, const lv_font_t *font, int x, int y, int w)
{
    lv_obj_t *obj = lv_label_create(parent);
    lv_obj_set_style_text_font(obj, font, 0);
    lv_obj_set_style_bg_opa(obj, LV_OPA_TRANSP, 0);
    ces_bind_text(obj, CES_COLOR_INK, 0);
    lv_obj_set_width(obj, w);
    lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(obj, x, y);
    return obj;
}

static lv_obj_t *button(int x, int y, int w, int h, int id)
{
    lv_obj_t *b = lv_button_create(pet.root);
    lv_obj_remove_style_all(b);
    lv_obj_remove_flag(b, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_pos(b, x, y);
    lv_obj_set_size(b, w, h);
    lv_obj_set_style_radius(b, LV_RADIUS_CIRCLE, 0);
    ces_bind_bg(b, CES_COLOR_CARD, 0);
    ces_bind_bg(b, CES_COLOR_SURFACE, LV_STATE_PRESSED);
    lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
    ces_bind_border(b, CES_COLOR_LINE, 0);
    lv_obj_set_style_border_width(b, 1, 0);
    lv_obj_add_event_cb(b, choose, LV_EVENT_CLICKED, (void *)(intptr_t)id);
    return b;
}

void ces_pet_refresh(void)
{
    if (!pet.root) return;
    lv_label_set_text(pet.treat, ces_str(CES_STR_PET_FEED));
    lv_label_set_text(pet.wardrobe, ces_str(CES_STR_PET_OUTFITS));
    update_choices();
}

bool ces_pet_enabled(void) { return pet.root && !pet.profile.orb; }

static void show_mode(void)
{
    lv_obj_update_flag(pet.orb, LV_OBJ_FLAG_HIDDEN, !pet.profile.orb);
    lv_obj_update_flag(pet.root, LV_OBJ_FLAG_HIDDEN, pet.profile.orb);
    pet.visible = false;
    pet.pressed = false;
    pet.pending = pet.after_page = pet.last_cue = CUE_NONE;
}

bool ces_pet_enable(bool enabled)
{
    if (!pet.root) return false;
    if (enabled == ces_pet_enabled()) return true;
    PROFILE p = pet.profile;
    p.orb = !enabled;
    if (!save(p)) return false;
    show_mode();
    return true;
}

void ces_pet_create(lv_obj_t *parent, lv_obj_t *orb_scene)
{
    uint8_t *data = NULL;
    size_t n = 0;
    memset(&pet, 0, sizeof(pet));
    if (tal_kv_get(PET_KEY, &data, &n) == OPRT_OK && data && n == sizeof(PROFILE)) {
        PROFILE p;
        memcpy(&p, data, sizeof(p));
        if (p.suit < PET_SUITS && p.orb <= 1 && p.xp <= MAX_XP) pet.profile = p;
    }
    if (data) tal_kv_free(data);
    pet.orb = orb_scene;
    pet.x = CENTER;
    pet.rewarded = lv_tick_get() - 1000;
    pet.root = lv_obj_create(parent);
    lv_obj_remove_style_all(pet.root);
    lv_obj_remove_flag(pet.root, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(pet.root, CES_SCREEN_W, STAGE_HEIGHT);
    lv_obj_set_pos(pet.root, 0, TOP);
    lv_obj_add_event_cb(pet.root, stage_draw, LV_EVENT_DRAW_MAIN, NULL);
    lv_obj_add_event_cb(pet.root, pet_touch, LV_EVENT_ALL, NULL);
    pet.actor = lv_obj_create(pet.root);
    lv_obj_remove_style_all(pet.actor);
    lv_obj_remove_flag(pet.actor, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(pet.actor, 330, STAGE_HEIGHT);
    lv_obj_set_pos(pet.actor, CENTER - 165, 0);
    lv_obj_add_event_cb(pet.actor, actor_draw, LV_EVENT_DRAW_MAIN, NULL);
    pet.level = label(pet.root, ces_fonts->sans_24, 52, 68, 172);
    lv_obj_t *btn = button(66, 159, 144, 58, PET_SUITS);
    lv_obj_t *icon = lv_image_create(btn);
    lv_image_set_src(icon, &ces_art_pet_cookie);
    lv_image_set_scale(icon, 186);
    lv_obj_align(icon, LV_ALIGN_LEFT_MID, 1, 0);
    pet.treat = label(btn, ces_fonts->sans_16, 0, 0, 90);
    lv_obj_align(pet.treat, LV_ALIGN_RIGHT_MID, -2, 0);
    pet.wardrobe = label(pet.root, ces_fonts->sans_16, 808, 20, 156);
    const lv_image_dsc_t *art[] = {&ces_art_pet_classic, &ces_art_pet_lobster, &ces_art_pet_panda};
    for (int i = 0; i < PET_SUITS; i++) {
        pet.suits[i] = button(850, 53 + i * 82, 72, 72, i);
        icon = lv_image_create(pet.suits[i]);
        lv_image_set_src(icon, art[i]);
        lv_image_set_scale(icon, 228);
        lv_obj_center(icon);
    }
    pet.bill = PET_BILL_FRAMES;
    pet.frame = ces_pet_frame(pet.profile.suit, PET_REST, false);
    if (!pet.frame) pet.profile.orb = 1;
    ces_pet_refresh();
    show_mode();
}

/* Most speech ticks move only the jaw. Include the small offsets between
 * costumes and the perspective shift at both ends of the walking path. */
static void invalidate_bill(void)
{
    lv_area_t a;
    lv_obj_get_coords(pet.actor, &a);
    int x = a.x1 + 165, y = a.y1 + GROUND - TOP - pet.rise - 150;
    lv_area_t patch = {x - 36, y - 44, x + 36, y + 44};
    lv_obj_invalidate_area(pet.actor, &patch);
}

void ces_pet_tick(bool visible, CES_ORB_STATE_E voice, float energy)
{
    if (!ces_pet_enabled()) return;
    if (!visible) {
        if (pet.visible) pet.pending = CUE_NONE;
        pet.visible = false;
        pet.pressed = false;
        return;
    }
    uint32_t now = lv_tick_get();
    if (!pet.visible) {
        if (lv_tick_elaps(pet.emotion_at) > 3000) pet.pending = CUE_NONE;
        pet.visible = true;
        pet.x = CENTER;
        pet.last_play = now;
        start(IDLE);
    }
    pet.reduced = ces_settings_reduce_motion();
    if (pet.after_page && pet.reduced) pet.after_page = CUE_NONE;
    if (voice != pet.voice || voice != CES_ORB_IDLE) {
        pet.last_play = now;
        if (pet.voice != voice) {
            if (voice == CES_ORB_LISTEN) {
                pet.pending = pet.after_page = pet.last_cue = CUE_NONE;
            } else if (voice == CES_ORB_SPEAK && pet.action == PERFORM && pet.model_story) {
                /* Some streams deliver the tag just before the first PCM. */
                if (!pet.pending && lv_tick_elaps(pet.start) < 600) pet.pending = pet.playing;
            }
            if (pet.action == WALK || pet.action == NAP || !pet.pressed) start(IDLE);
        }
    }
    pet.voice = voice;
    uint32_t ms = lv_tick_elaps(pet.start), idle = lv_tick_elaps(pet.last_play);
    CES_PET_POSE pose = PET_REST;
    unsigned suit = pet.profile.suit;
    unsigned bill = PET_BILL_FRAMES; /* No overlay outside speech. */
    int rise = 0, fx = 0, sway = 0;
    CES_PET_EFFECT effect = FX_NONE;
    bool left = false;
    /* Keep lip sync while speaking. Show the accent immediately, then
     * play the last distinct reaction once the speech finishes. */
    if (voice == CES_ORB_IDLE && !pet.pressed) {
        if (pet.pending && lv_tick_elaps(pet.emotion_at) > 8000 && idle > 500) pet.pending = CUE_NONE;
        if (pet.pending && (pet.action == IDLE || pet.action == WALK || pet.action == NAP ||
                            (pet.action == PERFORM && !pet.model_story))) {
            perform(pet.pending, true);
            pet.pending = CUE_NONE;
        } else if (pet.after_page && pet.action == IDLE) {
            perform(pet.after_page, false);
            pet.after_page = CUE_NONE;
        }
    }
    if (pet.action == IDLE && voice == CES_ORB_IDLE) {
        if (idle >= SLEEP_AFTER)
            start(NAP);
        else if (!pet.reduced && ms >= WALK_AFTER) {
            static const CES_PET_CUE idle_stories[] = {CUE_NONE, CUE_SEARCH, CUE_BUBBLES, CUE_NONE,
                                                       CUE_BOOK, CUE_STAR,   CUE_PUZZLE};
            if (pet.x != CENTER)
                walk_to(CENTER);
            else {
                CES_PET_CUE next =
                    idle_stories[pet.idle_index++ % (sizeof(idle_stories) / sizeof(idle_stories[0]))];
                if (next)
                    perform(next, false);
                else {
                    walk_to(CENTER + (pet.next_left ? -128 : 128));
                    pet.next_left = !pet.next_left;
                }
            }
        }
    }
    ms = lv_tick_elaps(pet.start);
    switch (pet.action) {
    case IDLE:
        if (voice == CES_ORB_SPEAK) {
            float aperture = LV_CLAMP(0.f, energy, 1.f);
            if (pet.reduced) aperture *= .38f;
            bill = (unsigned)roundf(aperture * (PET_BILL_FRAMES - 1));
            if (pet.pending) {
                effect = ces_pet_accent(pet.pending);
                fx = (lv_tick_elaps(pet.emotion_at) / 6) % 256;
            }
        } else if (voice == CES_ORB_LISTEN)
            pose = PET_LISTEN;
        else if (voice == CES_ORB_THINK) {
            pose = ms % 3700 < 2100 ? PET_THINK : PET_DETECTIVE;
            if (pet.reduced) pose = PET_THINK;
            fx = (ms / 5) % 256;
        } else if (!pet.reduced) {
            if (idle >= SLEEP_AFTER - 920)
                pose = PET_YAWN;
            else if (ms % 2750 > 2600)
                pose = PET_BLINK;
            else if (ms % 3300 < 1400)
                pose = PET_TALK;
        }
        if (!pet.reduced) {
            float nod = voice == CES_ORB_SPEAK ? 0.f : energy * 3.f;
            rise = (int)roundf(1.6f * sinf(ms * .0032f) + nod);
        }
        break;
    case WALK: {
        if (ms >= pet.walk_ms || pet.reduced) {
            pet.x = pet.goal;
            start(IDLE);
            break;
        }
        left = pet.goal < pet.from;
        float t = (float)ms / pet.walk_ms;
        pet.x = pet.from + (int)roundf((pet.goal - pet.from) * t * t * (3 - 2 * t));
        static const CES_PET_POSE cycle[] = {PET_STEP_A, PET_PASS, PET_STEP_B, PET_PASS};
        pose = cycle[ms / 135 % 4];
        rise = (int)roundf(6 * fabsf(sinf(ms * .01163553f)));
        break;
    }
    case CUDDLE:
        pose = PET_HUG;
        fx = ms % 920 * 255 / 920;
        break;
    case DRESS:
    case JUMP: {
        bool costume = pet.action == DRESS;
        if (costume && !pet.reduced) {
            if (ms < 160) {
                suit = pet.previous;
                pose = PET_BLINK;
                rise = -5;
                break;
            }
            if (ms < DRESS_REVEAL) {
                fx = ms - 160;
                pose = fx < 285 ? PET_SURPRISE : fx < 775 ? PET_HIDE : fx < 1150 ? PET_PEEK : PET_HIDE;
                rise = pose == PET_SURPRISE ? 5 : pose == PET_PEEK ? 2 : -3;
                break;
            }
            ms -= DRESS_REVEAL - 180; /* Reveal on the first airborne frame. */
        }
        int duration = costume ? 1040 : 1150;
        fx = LV_MIN(255, (int)ms * 255 / duration);
        pose = costume ? PET_TALK : PET_HUG;
        if (ms >= 180 && ms < 740) {
            float t = (ms - 180) / 560.f;
            rise = (int)roundf((costume ? 29 : 37) * 4 * t * (1 - t));
            pose = PET_LEAP;
        } else if (ms >= 740 && ms < 870) {
            rise = -4;
            pose = PET_BLINK;
        }
        if (ms >= (uint32_t)duration) {
            if (!costume && level() >= 2 && !pet.danced && !pet.reduced) {
                pet.danced = true;
                start(JUMP);
            } else
                start(IDLE);
        }
        break;
    }
    case FEED:
        fx = LV_MIN(255, (int)ms * 255 / 1520);
        pose = fx < 105 ? PET_WIDE : fx < 145 ? PET_REST : fx < 213 ? PET_BITE : PET_HUG;
        if (ms >= 1520) start(IDLE);
        break;
    case PERFORM: {
        CES_PET_SAMPLE sample;
        if (!ces_pet_sample(pet.playing, ms, pet.reduced, &sample)) {
            start(IDLE);
            break;
        }
        pose = sample.pose;
        rise = sample.rise;
        sway = sample.sway;
        effect = sample.effect;
        fx = (ms / 6) % 256;
        break;
    }
    case NAP:
        pose = PET_SLEEP;
        rise = (int)roundf(1.9f * sinf(ms * .0028f));
        fx = (ms % 2180) * 255 / 2180;
        break;
    }
    if (pet.reduced) {
        effect = FX_NONE;
        rise = 0;
        fx = 0;
        if (pet.action == JUMP || pet.action == DRESS || pet.action == FEED) pose = PET_HUG;
    }
    const lv_image_dsc_t *frame = ces_pet_frame(suit, pose, left);
    if (!frame) return;
    if (pet.x != pet.drawn_x) {
        lv_obj_set_x(pet.actor, pet.x - 165);
        pet.drawn_x = pet.x;
    }
    bool jaw_changed = pet.bill != bill;
    pet.bill = bill;
    if (pet.frame != frame || pet.pose != pose || pet.shown_suit != suit || pet.left != left || pet.rise != rise ||
        pet.fx != fx || pet.sway != sway || pet.effect != effect) {
        pet.effect = effect;
        pet.sway = sway;
        pet.frame = frame;
        pet.shown_suit = suit;
        pet.pose = pose;
        pet.left = left;
        pet.rise = rise;
        pet.fx = fx;
        lv_obj_invalidate(pet.actor);
    } else if (jaw_changed) {
        invalidate_bill();
    }
}

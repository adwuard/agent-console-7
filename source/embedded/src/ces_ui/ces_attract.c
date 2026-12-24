/**
 * @file ces_attract.c
 * @brief TuyaOpen kiosk screen. Tap an agent to open it, or tap anywhere to dismiss.
 */
#include "ces_attract.h"
#include "ces_cursor.h"
#include "ces_attract_stage.h"
#include "ces_bright.h"
#include "ces_mode.h"
#include "ces_pages.h"
#include "ces_oven.h"
#include "ces_settings.h"
#include "ces_theme.h"
#include "ces_todo.h"
#include "tal_api.h"

#ifndef LVGL_PC_SIMULATOR
#include "ai_manage_mode.h"
#endif

#define ATTRACT_TICK_MS 200
#define ATTRACT_IDLE_DEF_SEC 30
#define ATTRACT_IDLE_MIN_SEC 15
#define ATTRACT_IDLE_MAX_SEC 60
#define KV_ATTRACT_SEC "ces_attract_s"

#define TX 56
#define ROW_W 364
#define ORANGE 0xFF652C
#define WHITE 0xFFFFFF

extern const lv_image_dsc_t ces_art_logos;
extern const lv_image_dsc_t ces_art_title;
extern const lv_image_dsc_t ces_art_tagline;

static lv_obj_t *s_overlay;
static lv_obj_t *s_orb;
static lv_obj_t *s_hint;
static bool     s_vis;
static bool     s_first;
static uint32_t s_last_active;
static int      s_idle_sec = ATTRACT_IDLE_DEF_SEC;
static bool     s_cfg_loaded;

static const char *const s_agents[CES_PAGE_MAX] = {
    [CES_PAGE_CHAT] = "Personal Agent",
    [CES_PAGE_TODO] = "Todo Agent",
    [CES_PAGE_OVEN] = "Smart Oven Agent",
    [CES_PAGE_WEATHER] = "Weather Agent",
};

static lv_obj_t *box(lv_obj_t *parent, int x, int y, int w, int h)
{
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(o, w, h);
    lv_obj_set_pos(o, x, y);
    return o;
}

static lv_obj_t *mk_label(lv_obj_t *parent, const lv_font_t *font, uint32_t color, const char *text)
{
    lv_obj_t *l = lv_label_create(parent);
    lv_label_set_text(l, text);
    lv_obj_set_style_text_font(l, font, 0);
    lv_obj_set_style_text_color(l, CES_C(color), 0);
    return l;
}

static void artwork(const lv_image_dsc_t *src, int x, int y)
{
    lv_obj_t *img = lv_image_create(s_overlay);
    lv_image_set_src(img, src);
    lv_obj_set_pos(img, x, y);
}

/* All children, including the tappable agent rows, pass presses to the overlay. */
static void bubble_events(lv_obj_t *o)
{
    uint32_t cnt = lv_obj_get_child_count(o);
    lv_obj_add_flag(o, LV_OBJ_FLAG_EVENT_BUBBLE);
    for (uint32_t i = 0; i < cnt; i++) {
        bubble_events(lv_obj_get_child(o, i));
    }
}

static void overlay_pressed_cb(lv_event_t *e)
{
    (void)e;
    ces_attract_activity();
}

static void agent_pressed_cb(lv_event_t *e)
{
    if (s_vis && !ces_settings_is_open() && !ces_todo_editing()) {
        ces_pages_show((CES_PAGE_E)(intptr_t)lv_event_get_user_data(e));
    }
    /* The press bubbles to the overlay, which handles the fade-out. */
}

static void stroke(lv_obj_t *parent, int x, int y, uint32_t color,
                   const lv_point_precise_t *points, uint32_t count)
{
    lv_obj_t *line = lv_line_create(parent);
    lv_line_set_points(line, points, count);
    lv_obj_set_style_line_color(line, CES_C(color), 0);
    lv_obj_set_style_line_width(line, 2, 0);
    lv_obj_set_style_line_rounded(line, true, 0);
    lv_obj_set_pos(line, x, y);
}

static void agent_row(CES_PAGE_E page)
{
    static const lv_point_precise_t chevron[] = {{0, 0}, {6, 6}, {0, 12}};
    static const lv_point_precise_t check[] = {{5, 10}, {9, 14}, {16, 6}};
    static const lv_point_precise_t panel[] = {{0, 0}, {19, 0}};
    static const lv_point_precise_t handle[] = {{0, 0}, {9, 0}};
    lv_obj_t *row = box(s_overlay, TX, 261 + page * 50, ROW_W, 50);
    lv_obj_add_flag(row, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(row, agent_pressed_cb, LV_EVENT_PRESSED, (void *)(intptr_t)page);
    lv_obj_set_style_border_side(row, LV_BORDER_SIDE_BOTTOM, 0);
    lv_obj_set_style_border_color(row, CES_C(0x363338), 0);
    lv_obj_set_style_border_width(row, 1, 0);

    if (page == CES_PAGE_CHAT) {
        for (int i = 0; i < 5; ++i) {
            int h = i == 2 ? 20 : (i & 1) ? 12 : 4;
            lv_obj_t *bar = box(row, 2 + i * 5, 25 - h / 2, 2, h);
            lv_obj_set_style_bg_color(bar, CES_C(ORANGE), 0);
            lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
        }
    } else {
        lv_obj_t *icon = box(row, 2, 14, 22, 22);
        lv_obj_set_style_border_width(icon, 2, 0);
        lv_obj_set_style_border_color(icon, CES_C(ORANGE), 0);
        lv_obj_set_style_radius(icon, page == CES_PAGE_TODO ? LV_RADIUS_CIRCLE : 4, 0);
        if (page == CES_PAGE_TODO) {
            stroke(row, 2, 14, ORANGE, check, 3);
        } else if (page == CES_PAGE_WEATHER) {
            lv_obj_set_size(icon, 14, 14);
            lv_obj_set_pos(icon, 6, 18);
            lv_obj_set_style_radius(icon, LV_RADIUS_CIRCLE, 0);
            static const int rays[][2] = {{0,11},{8,8},{11,0},{8,-8},{0,-11},{-8,-8},{-11,0},{-8,8}};
            for (int i = 0; i < 8; ++i) {
                lv_obj_t *dot = box(row, 12 + rays[i][0], 24 + rays[i][1], 3, 3);
                lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
                lv_obj_set_style_bg_color(dot, CES_C(ORANGE), 0);
                lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
            }
        } else {
            stroke(row, 3, 21, ORANGE, panel, 2);
            stroke(row, 8, 25, ORANGE, handle, 2);
            for (int x = 6; x <= 11; x += 5) {
                lv_obj_t *knob = box(row, x, 17, 2, 2);
                lv_obj_set_style_bg_color(knob, CES_C(ORANGE), 0);
                lv_obj_set_style_bg_opa(knob, LV_OPA_COVER, 0);
            }
        }
    }
    lv_obj_t *lab = mk_label(row, &lv_font_montserrat_24, WHITE, s_agents[page]);
    lv_obj_align(lab, LV_ALIGN_LEFT_MID, 42, 0);
    stroke(row, ROW_W - 12, 19, 0xA7A5AC, chevron, 3);
}

static void build(lv_obj_t *orb)
{
    static const lv_point_precise_t arrow[] = {{0, 7}, {19, 7}, {12, 0}, {19, 7}, {12, 14}};
    s_orb = orb;
    s_overlay = box(lv_layer_top(), 0, 0, CES_SCREEN_W, CES_SCREEN_H);
    lv_obj_add_flag(s_overlay, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_bg_color(s_overlay, CES_C(CES_STAGE_BG), 0);
    lv_obj_set_style_bg_opa(s_overlay, LV_OPA_COVER, 0);
    lv_obj_add_event_cb(s_overlay, overlay_pressed_cb, LV_EVENT_PRESSED, NULL);
    ces_attract_stage_create(s_overlay);

    artwork(&ces_art_logos, TX - 2, 45);
    artwork(&ces_art_title, TX - 2, 124);
    artwork(&ces_art_tagline, TX - 2, 224);

    for (int i = 0; i < CES_PAGE_MAX; i++) {
        agent_row((CES_PAGE_E)i);
    }

    lv_obj_t *cta = box(s_overlay, TX, 482, 238, 56);
    lv_obj_set_style_radius(cta, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(cta, CES_C(0xF05219), 0);
    lv_obj_set_style_bg_opa(cta, LV_OPA_COVER, 0);
    lv_obj_t *lab = mk_label(cta, &lv_font_montserrat_24, WHITE, "Tap to Start");
    lv_obj_align(lab, LV_ALIGN_LEFT_MID, 28, 0);
    stroke(cta, 189, 21, WHITE, arrow, 5);
    s_hint = mk_label(s_overlay, LV_FONT_DEFAULT, 0xBDB9B7, "Hold the red button to talk");
    lv_obj_set_pos(s_hint, TX + 3, 550);
    bubble_events(s_overlay);
    lv_obj_add_flag(s_overlay, LV_OBJ_FLAG_HIDDEN);
}

static void anim_opa_cb(void *var, int32_t v)
{
    lv_obj_set_style_opa((lv_obj_t *)var, (lv_opa_t)v, 0);
}

static void fade_done(lv_anim_t *a)
{
    (void)a;
    if (!s_vis) {
        lv_obj_add_flag(s_overlay, LV_OBJ_FLAG_HIDDEN);
    } else if (s_orb != NULL) {
        lv_obj_add_flag(s_orb, LV_OBJ_FLAG_HIDDEN);
    }
}

static void fade(lv_opa_t from, lv_opa_t to, uint32_t duration)
{
    lv_anim_t a;
    lv_anim_delete(s_overlay, anim_opa_cb);
    if (ces_settings_reduce_motion()) {
        anim_opa_cb(s_overlay, to);
        fade_done(NULL);
        return;
    }
    lv_anim_init(&a);
    lv_anim_set_var(&a, s_overlay);
    lv_anim_set_exec_cb(&a, anim_opa_cb);
    lv_anim_set_values(&a, from, to);
    lv_anim_set_duration(&a, duration);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
    lv_anim_set_completed_cb(&a, fade_done);
    lv_anim_start(&a);
}

static void attract_show(void)
{
    if ((s_overlay == NULL) || s_vis) {
        return;
    }
    s_vis = true;
    lv_obj_move_to_index(s_overlay, -1);
    ces_bright_raise_overlay();
    lv_obj_update_flag(s_hint, LV_OBJ_FLAG_HIDDEN, ces_talk_mode_get() != CES_TALK_HOLD);
    lv_obj_remove_flag(s_overlay, LV_OBJ_FLAG_HIDDEN);
    ces_attract_stage_start(ces_settings_reduce_motion());
    fade(LV_OPA_TRANSP, LV_OPA_COVER, 260);
}

static void attract_dismiss(void)
{
    if (!s_vis) {
        return;
    }
    s_vis = false;
    ces_attract_stage_stop();
    if (s_orb != NULL) {
        lv_obj_remove_flag(s_orb, LV_OBJ_FLAG_HIDDEN);
    }
    fade(lv_obj_get_style_opa(s_overlay, 0), LV_OPA_TRANSP, 180);
}

static void cfg_load(void)
{
    uint8_t *val = NULL;
    size_t   len = 0;

    if (s_cfg_loaded) {
        return;
    }
    s_cfg_loaded = true;

    if ((OPRT_OK == tal_kv_get(KV_ATTRACT_SEC, &val, &len)) && (val != NULL) && (len == 1)) {
        int sec = val[0];

        /* 0 = kiosk screensaver disabled. */
        if ((sec == 0) || ((sec >= ATTRACT_IDLE_MIN_SEC) && (sec <= ATTRACT_IDLE_MAX_SEC))) {
            s_idle_sec = sec;
        }
    }
    if (val != NULL) {
        tal_kv_free(val);
    }
}

static void attract_tick(lv_timer_t *t)
{
    bool     busy = false;
    uint32_t now;

    (void)t;

#ifndef LVGL_PC_SIMULATOR
    busy = (ai_mode_get_state() != AI_MODE_STATE_IDLE);
#endif
    busy = busy || ces_cursor_busy() || ces_todo_editing() || ces_oven_editing() ||
           (ces_pages_active() == CES_PAGE_OVEN && ces_oven_query().on);

    now = lv_tick_get();

    if (busy) {
        s_last_active = now;
    }

    if (s_vis) {
        if (busy) {
            attract_dismiss();
        }
        return;
    }

    if (busy) {
        return;
    }

    if (s_first) {
        s_first = false;
        if (s_idle_sec > 0) {
            attract_show();
        }
        return;
    }

    if ((s_idle_sec > 0) &&
        (lv_display_get_inactive_time(NULL) >= (uint32_t)s_idle_sec * 1000U) &&
        ((now - s_last_active) >= (uint32_t)s_idle_sec * 1000U)) {
        attract_show();
    }
}

/***********************************************************
***********************public function**********************
***********************************************************/
bool ces_attract_visible(void)
{
    return s_vis;
}

void ces_attract_activity(void)
{
    s_first = false;
    s_last_active = lv_tick_get();
    attract_dismiss();
}

void ces_attract_init(lv_obj_t *orb)
{
    if (s_overlay != NULL) {
        return;
    }

    cfg_load();
    build(orb);

    s_last_active = lv_tick_get() - (uint32_t)s_idle_sec * 1000U;
    s_first       = true;

    lv_timer_create(attract_tick, ATTRACT_TICK_MS, NULL);
}

void ces_attract_set_idle_sec(int sec)
{
    uint8_t v;

    /* 0 disables the screensaver; otherwise clamp to the supported range. */
    if (sec != 0) {
        if (sec < ATTRACT_IDLE_MIN_SEC) {
            sec = ATTRACT_IDLE_MIN_SEC;
        }
        if (sec > ATTRACT_IDLE_MAX_SEC) {
            sec = ATTRACT_IDLE_MAX_SEC;
        }
    }

    cfg_load();
    if (sec != s_idle_sec) {
        s_idle_sec = sec;
        if ((sec == 0) && s_vis) {
            attract_dismiss();
        }
        v = (uint8_t)sec;
        tal_kv_set(KV_ATTRACT_SEC, &v, sizeof(v));
    }
}

int ces_attract_get_idle_sec(void)
{
    cfg_load();
    return s_idle_sec;
}

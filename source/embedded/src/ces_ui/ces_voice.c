/** Push-to-talk button, scrolling microphone level and reply captions. */
#include "ces_voice.h"
#include "ces_settings.h"
#include "ces_text.h"
#include "ces_theme.h"
#include <math.h>
#include <stdatomic.h>
#include <string.h>

#define BARS 42
#define STEP 7
#define BAR_MS 64
#define OPEN_MS 200
#define STRIP_H 54
#define STRIP_W (CES_PTT_CX - CES_PTT_STRIP_X)
#define FADE_MS 220
#define HOLD_MS 4200

static struct {
    lv_obj_t *caption, *strip;
    uint8_t heights[BARS]; /* Newest sample is nearest the microphone. */
    uint32_t updated, sample_at, extent;
    int offset;
    bool listening;
    uint32_t started, last_reply;
    bool reply, overlay;
    lv_opa_t bg_opa, opacity;
} voice;

/* The SDK delivers PCM on a different thread. Keep the strongest frame in
 * each bar interval so brief sounds survive a slow display refresh. */
static _Atomic uint32_t mic_power;

uint32_t ces_voice_mic_frame(const int16_t *pcm, uint32_t count)
{
    if (!pcm || !count) return 0;
    uint32_t peak = 0;
    uint64_t sum = 0;
    for (uint32_t i = 0; i < count; ++i) {
        int32_t v = pcm[i];
        uint32_t magnitude = (uint32_t)(v < 0 ? -v : v);
        if (magnitude > peak) peak = magnitude;
        sum += magnitude * magnitude;
    }
    uint32_t power = (uint32_t)(sum / count);
    uint32_t old = atomic_load_explicit(&mic_power, memory_order_relaxed);
    while (power > old && !atomic_compare_exchange_weak_explicit(
               &mic_power, &old, power, memory_order_relaxed, memory_order_relaxed)) {}
    return peak;
}

static void strip_draw(lv_event_t *e)
{
    lv_area_t a;
    lv_obj_get_coords(voice.strip, &a);
    lv_layer_t *layer = lv_event_get_layer(e);
    lv_draw_line_dsc_t bar;
    lv_draw_line_dsc_init(&bar);
    bar.width = 4;
    bar.round_start = bar.round_end = 1;
    int y = (a.y1 + a.y2 + 1) / 2;
    int x = a.x2 - CES_PTT_D / 2 - 14 - voice.offset;
    for (int i = 0; i < BARS && x >= a.x1 + 20; ++i, x -= STEP) {
        int h = 1 + voice.heights[i];
        bar.color = lv_color_mix(CES_C(CES_COLOR_INK), CES_C(CES_COLOR_ACCENT), 255 * i / BARS);
        bar.opa = (lv_opa_t)(255 - 160 * i / (BARS - 1));
        bar.p1.x = bar.p2.x = x;
        bar.p1.y = y - h;
        bar.p2.y = y + h;
        lv_draw_line(layer, &bar);
    }
}

static void update_strip(bool listening)
{
    uint32_t now = lv_tick_get();
    uint32_t dt = now - voice.updated;
    voice.updated = now;
    bool reduced = ces_settings_reduce_motion();
    if (listening && !voice.listening) {
        memset(voice.heights, 0, sizeof(voice.heights));
        voice.sample_at = now - BAR_MS;
        lv_obj_remove_flag(voice.strip, LV_OBJ_FLAG_HIDDEN);
    }
    voice.listening = listening;
    if (!listening) {
        atomic_exchange_explicit(&mic_power, 0, memory_order_relaxed);
        if (!voice.extent) return;
    }

    uint32_t previous = voice.extent;
    if (reduced) voice.extent = listening ? OPEN_MS : 0;
    else if (listening) voice.extent = LV_MIN(OPEN_MS, previous + LV_CLAMP(1U, dt, 60U));
    else voice.extent = dt < previous ? previous - dt : 0;
    if (!voice.extent) {
        lv_obj_add_flag(voice.strip, LV_OBJ_FLAG_HIDDEN);
        return;
    }
    if (previous != voice.extent) {
        int t = OPEN_MS - voice.extent;
        int width = STRIP_W - (STRIP_W - STRIP_H) * t * t / (OPEN_MS * OPEN_MS);
        lv_obj_set_width(voice.strip, width);
        lv_obj_set_x(voice.strip, CES_PTT_CX - width);
    }
    if (!listening) return;

    /* Use elapsed time, not draw count, to move history to the left. */
    uint32_t elapsed = now - voice.sample_at;
    uint32_t steps = elapsed / BAR_MS;
    if (steps) {
        voice.sample_at += steps * BAR_MS;
        unsigned n = LV_MIN(steps, BARS);
        memmove(voice.heights + n, voice.heights, BARS - n);
        memset(voice.heights, 0, n);
        float rms = sqrtf((float)atomic_exchange_explicit(&mic_power, 0, memory_order_relaxed));
        /* Compress loud speech without pinning every peak at full height. */
        voice.heights[0] = (uint8_t)(20.f * rms / (rms + 480.f));
    }
    int offset = reduced ? 0 : (int)(elapsed % BAR_MS * STEP / BAR_MS);
    if (steps || offset != voice.offset) lv_obj_invalidate(voice.strip);
    voice.offset = offset;
}

static void mic_draw(lv_event_t *e)
{
    lv_area_t a;
    lv_obj_get_coords(lv_event_get_target(e), &a);
    lv_layer_t *layer = lv_event_get_layer(e);
    int x = (a.x1 + a.x2 + 1) / 2;
    int y = (a.y1 + a.y2 + 1) / 2;
    lv_draw_line_dsc_t line;
    lv_draw_line_dsc_init(&line);
    line.color = lv_color_white();
    line.round_start = line.round_end = 1;
    line.width = 12;
    line.p1.x = line.p2.x = x;
    line.p1.y = y - 11;
    line.p2.y = y - 1;
    lv_draw_line(layer, &line);

    lv_draw_arc_dsc_t arc;
    lv_draw_arc_dsc_init(&arc);
    arc.color = line.color;
    arc.width = 3;
    arc.center.x = x;
    arc.center.y = y - 2;
    arc.radius = 13;
    arc.start_angle = 0;
    arc.end_angle = 180;
    arc.rounded = 1;
    lv_draw_arc(layer, &arc);
    line.width = 3;
    line.p1.y = y + 10;
    line.p2.y = y + 16;
    lv_draw_line(layer, &line);
    line.p1.y = line.p2.y;
    line.p1.x = x - 6;
    line.p2.x = x + 6;
    lv_draw_line(layer, &line);
}

static void dismiss_cb(lv_event_t *e)
{
    (void)e;
    voice.reply = false;
    lv_obj_add_flag(voice.caption, LV_OBJ_FLAG_HIDDEN);
}

lv_obj_t *ces_voice_create(lv_obj_t *parent, lv_obj_t *caption)
{
    voice.caption = caption;
    voice.opacity = LV_OPA_COVER;
    lv_obj_set_pos(caption, CES_REPLY_X, CES_REPLY_Y);
    lv_obj_set_size(caption, CES_SCREEN_W - 2 * CES_REPLY_X, CES_REPLY_H);
    lv_obj_move_foreground(caption);
    lv_obj_add_event_cb(caption, dismiss_cb, LV_EVENT_CLICKED, NULL);
    ces_bind_bg(caption, CES_COLOR_CARD, 0);
    lv_obj_set_style_radius(caption, 18, 0);
    lv_obj_set_style_pad_hor(caption, 18, 0);

    voice.strip = lv_obj_create(parent);
    lv_obj_remove_style_all(voice.strip);
    lv_obj_remove_flag(voice.strip, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(voice.strip, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_size(voice.strip, STRIP_H, STRIP_H);
    lv_obj_set_pos(voice.strip, CES_PTT_CX - STRIP_H, CES_PTT_CY - STRIP_H / 2);
    ces_bind_bg(voice.strip, CES_COLOR_SURFACE, 0);
    ces_bind_border(voice.strip, CES_COLOR_LINE, 0);
    lv_obj_set_style_bg_opa(voice.strip, 246, 0);
    lv_obj_set_style_border_width(voice.strip, 1, 0);
    lv_obj_set_style_radius(voice.strip, LV_RADIUS_CIRCLE, 0);
    lv_obj_add_event_cb(voice.strip, strip_draw, LV_EVENT_DRAW_MAIN, NULL);

    lv_obj_t *mic = lv_button_create(parent);
    lv_obj_remove_style_all(mic);
    lv_obj_remove_flag(mic, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(mic, CES_PTT_D, CES_PTT_D);
    lv_obj_set_pos(mic, CES_PTT_CX - CES_PTT_D / 2, CES_PTT_CY - CES_PTT_D / 2);
    lv_obj_set_style_radius(mic, LV_RADIUS_CIRCLE, 0);
    ces_bind_bg(mic, CES_COLOR_RED, 0);
    ces_bind_bg(mic, CES_COLOR_RED_DEEP, LV_STATE_PRESSED);
    lv_obj_set_style_bg_opa(mic, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(mic, lv_color_white(), 0);
    lv_obj_set_style_border_opa(mic, LV_OPA_30, 0);
    lv_obj_set_style_border_width(mic, 2, 0);
    lv_obj_set_style_shadow_color(mic, lv_color_hex(0xD92620), 0);
    lv_obj_set_style_shadow_width(mic, 16, 0);
    lv_obj_set_style_shadow_opa(mic, LV_OPA_30, 0);
    lv_obj_add_event_cb(mic, mic_draw, LV_EVENT_DRAW_MAIN, NULL);
    return mic;
}

void ces_voice_begin_input(void)
{
    voice.reply = false;
}

void ces_voice_reply(const char *chunk)
{
    if (!chunk || !*chunk) return;
    if (!voice.reply) voice.started = lv_tick_get();
    voice.last_reply = lv_tick_get();
    voice.reply = true;
}

void ces_voice_tick(bool listening, bool speaking, bool chat, bool allow_overlay)
{
    update_strip(listening);
    if (voice.reply && (speaking || ces_typewriter_busy())) voice.last_reply = lv_tick_get();
    uint32_t age = lv_tick_elaps(voice.last_reply);
    if (age >= HOLD_MS + FADE_MS) voice.reply = false;
    lv_obj_t *box = voice.caption;
    if (listening || (!chat && (!voice.reply || !allow_overlay))) {
        lv_obj_add_flag(box, LV_OBJ_FLAG_HIDDEN);
        return;
    }
    bool overlay = !chat;
    if (voice.overlay != overlay) {
        voice.overlay = overlay;
        /* Cover only the page title, leaving temperature, timer and power accessible. */
        int x = chat ? CES_REPLY_X : 40;
        lv_obj_set_pos(box, x, chat ? CES_REPLY_Y : 86);
        lv_obj_set_size(box, CES_SCREEN_W - 2 * x, chat ? CES_REPLY_H : 68);
        if (chat) lv_obj_remove_flag(box, LV_OBJ_FLAG_CLICKABLE);
        else lv_obj_add_flag(box, LV_OBJ_FLAG_CLICKABLE);
    }
    unsigned opacity = LV_OPA_COVER;
    if (voice.reply && !ces_settings_reduce_motion()) {
        opacity = LV_MIN(FADE_MS, lv_tick_elaps(voice.started)) * 255 / FADE_MS;
        if (age > HOLD_MS) opacity = (HOLD_MS + FADE_MS - age) * 255 / FADE_MS;
    }
    /* Skip identical opacity writes on the 40 ms display tick. */
    /* Only captions over other pages need a backing for legibility. */
    lv_opa_t bg_opa = overlay && voice.reply ? 240 : LV_OPA_TRANSP;
    lv_opa_t layer_opa = chat ? LV_OPA_COVER : opacity;
    if (bg_opa != voice.bg_opa) {
        voice.bg_opa = bg_opa;
        lv_obj_set_style_bg_opa(box, bg_opa, 0);
    }
    if (layer_opa != voice.opacity) {
        voice.opacity = layer_opa;
        lv_obj_set_style_opa(box, layer_opa, 0);
    }
    lv_obj_remove_flag(box, LV_OBJ_FLAG_HIDDEN);
}

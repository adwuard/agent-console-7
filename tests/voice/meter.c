/* Drive the LVGL clock directly so the same audio history can be checked at
 * irregular display intervals, without a microphone or a live SDK session. */
#undef NDEBUG
#include <assert.h>
#include "ces_voice.c"

static bool reduced;
bool ces_settings_reduce_motion(void) { return reduced; }
bool ces_typewriter_busy(void) { return false; }
lv_color_t ces_theme_color(uint32_t key) { return lv_color_hex(key); }
void ces_bind_bg(lv_obj_t *obj, CES_COLOR_E role, lv_style_selector_t sel)
{
    lv_obj_set_style_bg_color(obj, CES_C(role), sel);
}
void ces_bind_border(lv_obj_t *obj, CES_COLOR_E role, lv_style_selector_t sel)
{
    lv_obj_set_style_border_color(obj, CES_C(role), sel);
}
void lvMsgEventReg(lv_obj_t *obj, lv_event_code_t code) {}
void lvMsgEventDel(lv_obj_t *obj) {}
void lvMsgHandle(void) {}

static void tick(uint32_t ms, bool listening)
{
    lv_tick_inc(ms);
    ces_voice_tick(listening, false, false, true);
    lv_obj_update_layout(lv_screen_active());
}

int main(void)
{
    lv_init();
    lv_display_create(CES_SCREEN_W, CES_SCREEN_H);
    lv_obj_t *caption = lv_obj_create(lv_screen_active());
    lv_obj_t *mic = ces_voice_create(lv_screen_active(), caption);
    assert(!lv_obj_has_flag(voice.strip, LV_OBJ_FLAG_CLICKABLE));
    assert(lv_obj_has_flag(voice.strip, LV_OBJ_FLAG_HIDDEN));
    int previous = 0;
    for (int i = 0; i < 5; ++i) {
        tick(40, true);
        int width = lv_obj_get_width(voice.strip);
        assert(width > previous && lv_obj_get_x(voice.strip) + width == CES_PTT_CX);
        assert(lv_obj_get_x(mic) == CES_PTT_CX - CES_PTT_D / 2);
        previous = width;
    }
    assert(previous == STRIP_W);

    /* Retain the strongest frame, move it left, and fill missed bars with silence. */
    const int16_t loud[] = {INT16_MIN, INT16_MAX}, quiet[] = {-480, 480};
    assert(!ces_voice_mic_frame(NULL, 0));
    assert(ces_voice_mic_frame(loud, 2) == 32768);
    assert(ces_voice_mic_frame(quiet, 2) == 480);
    tick(BAR_MS - (lv_tick_get() - voice.sample_at), true);
    assert(voice.heights[0] == 19 && !voice.offset);
    tick(BAR_MS / 2, true);
    assert(voice.offset > 0 && voice.heights[0] == 19);
    ces_voice_mic_frame(quiet, 2);
    tick(BAR_MS / 2, true);
    assert(voice.heights[0] == 10 && voice.heights[1] == 19);
    tick(3 * BAR_MS, true);
    assert(!voice.heights[0] && voice.heights[3] == 10 && voice.heights[4] == 19);
    tick(BARS * BAR_MS, true);
    for (int i = 0; i < BARS; ++i) assert(!voice.heights[i]);

    tick(40, false);
    assert(lv_obj_get_width(voice.strip) < STRIP_W);
    tick(OPEN_MS, false);
    assert(lv_obj_has_flag(voice.strip, LV_OBJ_FLAG_HIDDEN));
    reduced = true;
    tick(1, true);
    assert(lv_obj_get_width(voice.strip) == STRIP_W && !voice.offset);
    tick(1, false);
    assert(lv_obj_has_flag(voice.strip, LV_OBJ_FLAG_HIDDEN));
    ces_voice_reply("OK");
    tick(1, false);
    assert(!lv_obj_has_flag(caption, LV_OBJ_FLAG_HIDDEN));
    lv_obj_send_event(caption, LV_EVENT_CLICKED, NULL);
    tick(1, false);
    assert(lv_obj_has_flag(caption, LV_OBJ_FLAG_HIDDEN));
    lv_deinit();
    return 0;
}

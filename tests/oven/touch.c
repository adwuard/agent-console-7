/* Headless LVGL pointer test with the same fonts and images as the Pi. */
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include "tal_api.h"
#include "ces_pages.h"
#include "ces_todo.h"
#include "ces_weather.h"
#include "ces_oven_control.h"
/* Inspect the selected view and roller positions without adding production hooks. */
#include "ces_oven_ui.c"
#include "ces_voice.c"

static _Alignas(LV_DRAW_BUF_ALIGN) uint8_t buffer[1024 * 600 * 4];
static lv_indev_t *input;
static lv_indev_data_t sample;
static int panel_y;

void ces_ui_toast(const char *s) { puts(s); }
static bool reduced, kv_error, settings_busy;
static int saved_theme = -1;
bool ces_settings_reduce_motion(void) { return reduced; }
bool ces_settings_is_open(void) { return false; }
bool ces_ui_can_navigate(void) { return true; }
bool ces_settings_agent_busy(void) { return settings_busy; }
void ces_settings_agent_open(void) { settings_busy = true; }
void ces_settings_agent_dismiss(void) { settings_busy = false; }
void ces_settings_agent_cancel(void) {}
void ces_attract_activity(void) {}
void ces_weather_create(lv_obj_t *panel) {}
void ces_weather_refresh(void) {}
void ces_weather_agent_cancel(void) {}
void ces_weather_visible(bool visible) {}
static CES_WEATHER_VIEW last_weather;
void ces_weather_select(CES_WEATHER_VIEW view) { last_weather = view; }
bool ces_weather_picking(void) { return false; }
bool ces_weather_precipitating(void) { return false; }
static uint8_t saved_pet[3];
static bool has_pet;
int tal_kv_get(const char *key, uint8_t **buf, size_t *len)
{
    if (!has_pet || strcmp(key, "ces_pet_v1")) return -1;
    *len = sizeof(saved_pet);
    *buf = malloc(*len);
    assert(*buf);
    memcpy(*buf, saved_pet, *len);
    return 0;
}
int tal_kv_set(const char *key, const void *buf, size_t len)
{
    if (!strcmp(key, "ces_pet_v1")) {
        if (kv_error) return -1;
        assert(len == sizeof(saved_pet));
        memcpy(saved_pet, buf, len);
        has_pet = true;
    }
    if (!strcmp(key, "ces_theme_v1")) {
        if (kv_error) return -1;
        assert(len == 1);
        saved_theme = *(const uint8_t *)buf;
    }
    return 0;
}

/* The SDK adds optional message hooks to LVGL. No transport in this test. */
void lvMsgEventReg(lv_obj_t *obj, lv_event_code_t code) {}
void lvMsgEventDel(lv_obj_t *obj) {}
void lvMsgHandle(void) {}

static void flush(lv_display_t *d, const lv_area_t *area, uint8_t *pixels)
{
    lv_display_flush_ready(d);
}

static void read_cb(lv_indev_t *indev, lv_indev_data_t *data)
{
    *data = sample;
}

static void advance(int ms)
{
    for (int i = 0; i < ms; i += 20) {
        lv_tick_inc(20);
        lv_timer_handler();
    }
}

static void touch(int x, int y, bool down)
{
    sample.point.x = x;
    sample.point.y = y + panel_y;
    sample.state = down ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
    lv_indev_read(input);
    advance(60);
}

static void tap(int x, int y)
{
    touch(x, y, true);
    touch(x, y, false);
    advance(300);
}

static void settle_gestures(void)
{
    for (int i = 0; i < 650 && ces_cursor_busy(); ++i) advance(20);
    assert(!ces_cursor_busy());
}

static void check_controls(void)
{
    for (int i = 0; i < CES_RECIPE_COUNT; ++i) {
        for (int lang = 0; lang < CES_LANG_MAX; ++lang)
            assert(ces_recipe_find(ces_str_for_lang(lang, ces_recipes[i].title)) == i);
    }
    assert(ces_recipe_find("  MARGHERITA-PIZZA ") == 3);
    assert(ces_recipe_find("曲 奇") == 7);
    assert(ces_recipe_find("pizza or cookies") < 0);
    assert(ces_recipe_find("don't start pizza") < 0);
    assert(!ces_oven_control("set", 180, -1, 25, -1));
    assert(!ces_oven_query().on && ces_oven_query().seconds == 1500);
    assert(ces_oven_control("start", 190, 12, 1, -1));
    assert(ces_oven_control("set", 190, -1, 5, 300));
    assert(ces_oven_control("stop it later", -1, -1, -1, -1));
    assert(ces_oven_control("start", 190, -1, -1, 0));
    assert(ces_oven_query().temp == 180 && !ces_oven_query().on);
    settle_gestures();
    ces_pages_focus_text("帮我把烤箱温度设为一百八十度，定时两小时三十分五秒，然后开始。");
    CES_OVEN_STATE_T state = ces_oven_query();
    assert(state.on && state.seconds == 9005 && state.temp == 180);
    settle_gestures();
    assert(ui.running && ui.visible == ui.main && !strncmp(lv_label_get_text(ui.clock), "02:", 3));
    assert(lv_roller_get_selected(ui.hour) == 2 && lv_roller_get_selected(ui.min) == 30 &&
           lv_roller_get_selected(ui.sec) == 5);
    advance(2000);
    int remaining = ces_oven_query().remaining;
    /* Older agents can echo a combined transcript as three separate tools. */
    assert(!ces_oven_agent_command(CES_OVEN_TEMP, 180));
    assert(!ces_oven_agent_command(CES_OVEN_TIMER, 9005));
    assert(!ces_oven_agent_command(CES_OVEN_START, 0));
    assert(!ces_cursor_busy() && ces_oven_query().remaining == remaining);
    assert(!ces_oven_control(" START ", 180, 2, 30, 5));
    assert(ces_oven_query().remaining == remaining && remaining < 9005);
    ces_pages_focus_text("把温度调到 200 度");
    assert(ces_oven_query().temp == 200 && ces_oven_query().remaining == remaining);
    assert(!ces_oven_control("加时", -1, -1, 5, -1));
    assert(ces_oven_query().remaining == remaining + 300);
    assert(!ces_oven_control("停止", -1, -1, -1, -1));
    assert(!ces_oven_query().on);
    settle_gestures();
    assert(!ui.running && ui.visible == ui.main);
    ces_pages_focus_text("不要启动烤箱");
    ces_pages_focus_text("提醒我明天启动烤箱");
    ces_pages_focus_text("启动烤箱吗？");
    ces_pages_focus_text("烤箱调到205度，定时13小时，开始");
    ces_pages_focus_text("烤箱温度设置为一百八度，开始");
    ces_pages_focus_text("烤箱设置为180度，定时20分钟，不要开始");
    assert(!ces_oven_query().on && ces_oven_query().temp == 200 && ces_oven_query().seconds == 9005);
    ces_pages_focus_text("启动烤箱");
    assert(ces_oven_query().on);
    ces_pages_focus_text("停止烤箱");
    assert(!ces_oven_query().on);
    settle_gestures();
    ces_pages_focus_text("烤箱温度设为一百七十度，定时半小时");
    assert(!ces_oven_query().on && ces_oven_query().temp == 170 && ces_oven_query().seconds == 1800);
    settle_gestures();
    ces_pages_focus_text("看看今天天气");
    ces_pages_focus_text("明天呢？");
    assert(last_weather == CES_FORECAST);
    ces_pages_focus_text("那昨天呢");
    assert(last_weather == CES_HISTORY);
    ces_pages_focus_text("返回主助手");
    settle_gestures();
    assert(ces_pages_active() == CES_PAGE_CHAT);
}

static void check_weather_navigation(void)
{
    /* Device trace: ASR identified weather, then a settings tool arrived. */
    ces_pages_show(CES_PAGE_TODO);
    ces_pages_focus_text("打开天气");
    assert(!ces_pages_open_settings() && !settings_busy);
    settle_gestures();
    assert(ces_pages_active() == CES_PAGE_WEATHER && last_weather == CES_HOURLY);
    assert(!ces_pages_open_settings() && !settings_busy);
    ces_pages_focus_text("打开设置");
    assert(settings_busy);
    ces_pages_focus_text("明天的天气呢");
    assert(!settings_busy && last_weather == CES_FORECAST);
    ces_pages_show(CES_PAGE_OVEN);
    ces_pages_focus_text("打开天气");
    settle_gestures();
    assert(ces_pages_active() == CES_PAGE_WEATHER && last_weather == CES_HOURLY);
    advance(10000);
    assert(ces_pages_open_settings());
    settings_busy = false;
    ces_pages_show(CES_PAGE_CHAT);
}

static void check_list_navigation(void)
{
    int count = ces_todo_count();
    CES_OVEN_STATE_T before = ces_oven_query();
    ces_pages_focus_text("帮我看看食谱");
    assert(ces_pages_open_recipes()); /* MCP echo while the tab animation is queued */
    settle_gestures();
    assert(ces_pages_active() == CES_PAGE_OVEN && ui.visible == ui.gallery);
    assert(!ces_camera_playing());

    ces_pages_focus_text("看有什么备忘录");
    assert(!ces_todo_agent_action("list", 0, ""));
    settle_gestures();
    assert(ces_pages_active() == CES_PAGE_TODO && ces_todo_count() == count);
    ces_pages_focus_text("帮我看看食谱。");
    settle_gestures();
    assert(ces_pages_active() == CES_PAGE_OVEN && ui.visible == ui.gallery);

    assert(ces_oven_gallery(false));
    advance(300);
    ces_pages_focus_text("帮我看看食谱");
    settle_gestures();
    assert(ui.visible == ui.gallery);
    ces_pages_focus_text("帮我看一下 ToDo");
    settle_gestures();
    assert(ces_pages_active() == CES_PAGE_TODO);

    reduced = true;
    ces_pages_show(CES_PAGE_OVEN);
    ces_pages_focus_text("TODO。");
    assert(ces_pages_active() == CES_PAGE_TODO);
    ces_pages_focus_text("食谱");
    assert(ces_pages_active() == CES_PAGE_OVEN && ui.visible == ui.gallery);
    ces_pages_focus_text("看看有什么 to do");
    assert(ces_pages_active() == CES_PAGE_TODO);
    reduced = false;

    ces_pages_show(CES_PAGE_CHAT);
    settings_busy = true;
    ces_pages_focus_text("帮我看看食谱");
    ces_pages_focus_text("看有什么备忘录");
    assert(!ces_cursor_busy() && ces_pages_active() == CES_PAGE_CHAT);
    settings_busy = false;
    ces_pages_focus_text("不要打开食谱");
    ces_pages_focus_text("不用看备忘录");
    settle_gestures();
    assert(ces_pages_active() == CES_PAGE_CHAT);
    ces_pages_focus_text("看看有什么备忘录");
    settle_gestures();
    assert(ces_pages_active() == CES_PAGE_TODO);
    assert(ces_todo_count() == count);
    CES_OVEN_STATE_T after = ces_oven_query();
    assert(after.on == before.on && after.temp == before.temp && after.seconds == before.seconds &&
           after.recipe == before.recipe);
    ces_pages_show(CES_PAGE_CHAT);
    advance(300);
}

static void check_gallery_seam(void)
{
    lv_area_t shelf;
    lv_obj_get_coords(ui.shelf, &shelf);
    for (int row = 0; row < 2; ++row) {
        lv_area_t last, first;
        lv_obj_get_coords(lv_obj_get_parent(ui.names[3 + 4 * row]), &last);
        lv_obj_get_coords(lv_obj_get_parent(ui.names[8 + 4 * row]), &first);
        assert(last.x2 > shelf.x1 && first.x1 < shelf.x2);
        assert(first.x1 - last.x2 - 1 == 20);
    }
}

static void check_themes(void)
{
    assert(ces_theme_get() == CES_THEME_EMBER);
    kv_error = true;
    assert(!ces_theme_select(CES_THEME_IVORY));
    assert(ces_theme_get() == CES_THEME_EMBER && saved_theme == -1);
    kv_error = false;
    assert(!ces_theme_select(CES_THEME_COUNT));
    for (int i = 1; i <= CES_THEME_COUNT; ++i) {
        CES_THEME_E id = (CES_THEME_E)(i % CES_THEME_COUNT);
        assert(ces_theme_select(id) && id == saved_theme);
        ces_pages_refresh();
        advance(100);
        assert(lv_color_eq(lv_obj_get_style_bg_color(ui.main, 0), CES_C(CES_COLOR_BG)));
        assert(lv_color_eq(lv_obj_get_style_text_color(ui.title, 0), CES_C(CES_COLOR_INK)));
        assert(lv_color_eq(lv_obj_get_style_bg_color(ui.min, LV_PART_SELECTED), CES_C(CES_COLOR_ACCENT)));
        assert(lv_color_eq(lv_obj_get_style_text_color(ui.power_label, 0), CES_C(CES_COLOR_ON_ACCENT)));
    }
}

static unsigned mic_presses;

static void mic_pressed(lv_event_t *event)
{
    (void)event;
    ++mic_presses;
}

static void check_voice(void)
{
    lv_obj_t *tw = ces_typewriter_create(lv_screen_active());
    uint32_t children = lv_obj_get_child_count(lv_screen_active());
    lv_obj_t *mic = ces_voice_create(lv_screen_active(), tw);
    advance(60);
    assert(lv_obj_get_width(mic) == 72 && lv_obj_get_height(mic) == 72);
    lv_obj_add_event_cb(mic, mic_pressed, LV_EVENT_PRESSED, NULL);
    tap(CES_PTT_CX - 31, CES_PTT_CY - panel_y);
    tap(CES_PTT_CX, CES_PTT_CY + 31 - panel_y);
    assert(mic_presses == 2);
    assert(!ces_oven_query().on);
    /* Expanding the non-interactive strip never displaces the touch target. */
    assert(lv_obj_has_flag(voice.strip, LV_OBJ_FLAG_HIDDEN));
    assert(!lv_obj_has_flag(voice.strip, LV_OBJ_FLAG_CLICKABLE));
    assert(lv_color_eq(lv_obj_get_style_bg_color(mic, 0), CES_C(CES_COLOR_RED)));
    touch(CES_PTT_CX, CES_PTT_CY - panel_y, true);
    int last_width = 0;
    for (int i = 0; i < 8; ++i) {
        ces_voice_tick(true, false, false, true);
        advance(40);
        assert(lv_obj_get_child_count(lv_screen_active()) == children + 2);
        assert(!lv_obj_has_flag(voice.strip, LV_OBJ_FLAG_HIDDEN));
        int width = lv_obj_get_width(voice.strip);
        assert(width >= last_width && width <= STRIP_W);
        if (!i) assert(width < STRIP_W);
        assert(lv_obj_get_x(voice.strip) + width == CES_PTT_CX);
        last_width = width;
        assert(lv_obj_get_x(mic) == CES_PTT_CX - CES_PTT_D / 2);
        assert(lv_obj_get_width(mic) == CES_PTT_D);
        assert(lv_color_eq(lv_obj_get_style_bg_color(mic, 0), CES_C(CES_COLOR_RED_DEEP)));
    }
    assert(last_width == STRIP_W);
    const int16_t loud[] = {INT16_MIN, INT16_MAX};
    const int16_t quiet[] = {-480, 480};
    assert(!ces_voice_mic_frame(NULL, 0));
    assert(ces_voice_mic_frame(loud, 2) == 32768);
    assert(ces_voice_mic_frame(quiet, 2) == 480);
    ces_voice_tick(true, false, false, true);
    assert(voice.heights[0] == 19);
    advance(BAR_MS - 4);
    ces_voice_tick(true, false, false, true);
    assert(voice.offset > 0 && voice.heights[0] == 19);
    ces_voice_mic_frame(quiet, 2);
    advance(20);
    ces_voice_tick(true, false, false, true);
    assert(voice.heights[0] == 10 && voice.heights[1] == 19);
    advance(200);
    ces_voice_tick(true, false, false, true);
    assert(!voice.heights[0] && voice.heights[3] == 10 && voice.heights[4] == 19);
    touch(CES_PTT_CX, CES_PTT_CY - panel_y, false);
    ces_voice_tick(false, false, false, true);
    advance(40);
    assert(lv_obj_get_width(voice.strip) < STRIP_W);
    advance(OPEN_MS);
    ces_voice_tick(false, false, false, true);
    assert(lv_obj_has_flag(voice.strip, LV_OBJ_FLAG_HIDDEN));
    assert(lv_color_eq(lv_obj_get_style_bg_color(mic, 0), CES_C(CES_COLOR_RED)));
    assert(mic_presses == 3);
    assert(lv_obj_has_flag(tw, LV_OBJ_FLAG_HIDDEN));
    const char *reply = "AI: 已设好定时。";
    ces_typewriter_push(tw, reply);
    ces_voice_reply(reply);
    advance(600);
    ces_voice_tick(false, true, false, true);
    advance(40);
    assert(!lv_obj_has_flag(tw, LV_OBJ_FLAG_HIDDEN));
    assert(lv_obj_get_style_bg_opa(tw, 0) > LV_OPA_80);
    ces_voice_tick(false, true, true, true);
    assert(lv_obj_get_style_bg_opa(tw, 0) == LV_OPA_TRANSP);
    lv_obj_update_layout(tw);
    assert(lv_obj_get_y(tw) == CES_REPLY_Y);
    ces_voice_tick(false, true, false, true);
    advance(40);
    tap(593, 32); /* dismiss over the camera button, no click through */
    assert(!voice.reply && lv_obj_has_flag(tw, LV_OBJ_FLAG_HIDDEN) && ui.visible == ui.main);
    ces_voice_reply(reply);
    ces_voice_tick(false, true, false, true);
    ces_voice_tick(false, false, false, false);
    assert(lv_obj_has_flag(tw, LV_OBJ_FLAG_HIDDEN));
    advance(HOLD_MS + FADE_MS + 20);
    ces_voice_tick(false, false, false, true);
    assert(lv_obj_has_flag(tw, LV_OBJ_FLAG_HIDDEN));
    ces_voice_tick(false, false, true, true);
    assert(!lv_obj_has_flag(tw, LV_OBJ_FLAG_HIDDEN));
    reduced = true;
    ces_voice_tick(true, false, true, true);
    assert(voice.extent == OPEN_MS && !voice.offset);
    for (int i = 0; i < BARS; ++i) assert(!voice.heights[i]);
    assert(lv_obj_has_flag(tw, LV_OBJ_FLAG_HIDDEN));
    ces_voice_tick(false, false, true, true);
    assert(lv_obj_has_flag(voice.strip, LV_OBJ_FLAG_HIDDEN));
    assert(!lv_obj_has_flag(tw, LV_OBJ_FLAG_HIDDEN));
    reduced = false;
}

static int center_x(lv_obj_t *o)
{
    lv_area_t a;
    lv_obj_get_coords(o, &a);
    return (a.x1 + a.x2 + 1) / 2;
}

static void check_agent_cursor(void)
{
    lv_obj_t *mascot = lv_obj_get_child(lv_layer_sys(), -1);
    assert(!lv_obj_has_flag(mascot, LV_OBJ_FLAG_CLICKABLE));
    assert(lv_obj_has_flag(mascot, LV_OBJ_FLAG_HIDDEN));
    assert(ces_oven_agent_command(CES_OVEN_TEMP, 251));
    assert(!ces_cursor_busy());
    assert(!ces_oven_agent_command(CES_OVEN_TEMP, 80));
    assert(!ces_oven_agent_command(CES_OVEN_ADD, 300));
    assert(!ces_oven_agent_command(CES_OVEN_START, 0));
    /* The response is immediate. The screen is still waiting for the menu tap. */
    assert(ces_oven_query().temp == 80 && ces_oven_query().on);
    assert(ces_pages_active() == CES_PAGE_CHAT && !ui.running);
    advance(120);
    assert(!lv_obj_has_flag(mascot, LV_OBJ_FLAG_HIDDEN));
    assert(center_x(mascot) > CES_ORB_CX && center_x(mascot) < 604);
    advance(620);
    assert(center_x(mascot) == 604 && ces_pages_active() == CES_PAGE_CHAT);
    bool drag = false, add = false;
    int slider_down_ms = 0, power_down_ms = 0;
    for (int i = 0; i < 450 && ces_cursor_busy(); ++i) {
        advance(20);
        lv_obj_update_layout(mascot);
        int value = lv_slider_get_value(ui.slider);
        if (value == 180 && lv_obj_has_state(ui.slider, LV_STATE_PRESSED)) slider_down_ms += 20;
        if (value < 180 && value > 80) {
            assert(slider_down_ms >= 160);
            assert(ces_pages_active() == CES_PAGE_OVEN && !ui.running);
            assert(lv_obj_has_state(ui.slider, LV_STATE_PRESSED));
            assert(LV_ABS(center_x(mascot) - (144 + (value - 50)*260/200)) <= 2);
            assert(atoi(lv_label_get_text(ui.temp)) == value);
            drag = true;
        }
        if (lv_obj_has_state(lv_obj_get_parent(ui.quick[1]), LV_STATE_PRESSED)) {
            assert(drag && value == 80 && !ui.running);
            add = true;
        }
        if (lv_obj_has_state(ui.power, LV_STATE_PRESSED)) {
            assert(add && ui.displayed_seconds == 1200);
            power_down_ms += 20;
        }
    }
    assert(power_down_ms >= 160 && ui.running && !ces_cursor_busy());
    assert(center_x(mascot) == center_x(ui.power));
    advance(2800);
    assert(!lv_obj_has_flag(mascot, LV_OBJ_FLAG_HIDDEN));
    assert(!ces_oven_agent_command(CES_OVEN_TEMP, 220));
    advance(40);
    assert(LV_ABS(center_x(mascot) - center_x(ui.power)) < 24);
    settle_gestures();
    advance(100);
    /* Both independently drawn sprites must be visible to the left of the
     * slider's numeric readout, even on the dark theme (BGRA framebuffer). */
    lv_area_t slider;
    lv_obj_get_coords(ui.slider, &slider);
    int x = center_x(mascot), y = (slider.y1 + slider.y2 + 1) / 2;
    int yellow = 0, red = 0;
    for (int row = y - 90; row < y; ++row) {
        for (int col = x - 110; col < x + 20; ++col) {
            const uint8_t *p = &buffer[4 * (1024 * row + col)];
            if (col < x - 32 && p[2] > 210 && p[1] > 150 && p[0] < 110) ++yellow;
            if (col > x - 25 && p[2] > 170 && p[1] < 110 && p[0] < 95) ++red;
        }
    }
    assert(yellow > 500 && red > 100);
    advance(2840);
    assert(!lv_obj_has_flag(mascot, LV_OBJ_FLAG_HIDDEN));
    advance(180);
    assert(!lv_obj_has_flag(mascot, LV_OBJ_FLAG_HIDDEN));
    advance(260);
    assert(lv_obj_has_flag(mascot, LV_OBJ_FLAG_HIDDEN));
    assert(!ces_oven_agent_command(CES_OVEN_STOP, 0));
    assert(!ces_oven_agent_command(CES_OVEN_TIMER, 120));
    settle_gestures();
    assert(!ui.running && ui.visible == ui.main && ui.displayed_seconds == 120);
    assert(!ces_oven_agent_command(CES_OVEN_RUN, 14));
    settle_gestures();
    assert(ui.visible == ui.main && ui.running && center_x(mascot) == center_x(ui.power));
    assert(ces_oven_query().recipe == 14 && lv_obj_get_scroll_x(ui.shelf) == SHELF_PAGE_STEP);
    assert(!ces_oven_agent_command(CES_OVEN_STOP, 0));
    assert(!ces_oven_agent_command(CES_OVEN_TEMP, 73));
    /* A touch immediately takes over, skips remaining presentation, keeps the accepted value. */
    advance(180);
    tap(349, 36);
    assert(!ces_cursor_busy() && lv_obj_has_flag(mascot, LV_OBJ_FLAG_HIDDEN));
    assert(ces_pages_active() == CES_PAGE_CHAT && lv_slider_get_value(ui.slider) == 73);
    assert(!ces_todo_agent_action("add", 0, "Check the demo"));
    int id = ces_todo_id(ces_todo_count()-1);
    assert(!ces_todo_agent_action("remove", ces_todo_id(0), ""));
    assert(!ces_todo_agent_action("complete", id, ""));
    settle_gestures();
    bool done;
    ces_todo_text(ces_todo_count()-1, &done);
    assert(done && ces_pages_active() == CES_PAGE_TODO && center_x(mascot) < 200);
    /* A second page request may arrive before the first page is visible. */
    assert(ces_pages_open_recipes());
    assert(ces_pages_open_tasks());
    assert(ces_pages_open_recipes());
    assert(!ces_oven_agent_command(CES_OVEN_TEMP, 170));
    settle_gestures();
    assert(ces_pages_active() == CES_PAGE_OVEN && ui.visible == ui.main);
    assert(lv_slider_get_value(ui.slider) == 170 && center_x(mascot) < 405);
    ces_pages_show(CES_PAGE_CHAT);
    reduced = true;
    assert(!ces_oven_agent_command(CES_OVEN_TEMP, 180));
    assert(!ces_cursor_busy() && ces_pages_active() == CES_PAGE_OVEN);
    assert(lv_slider_get_value(ui.slider) == 180 && lv_obj_has_flag(mascot, LV_OBJ_FLAG_HIDDEN));
    reduced = false;
}

int main(int argc, char **argv)
{
    lv_init();
    lv_display_t *d = lv_display_create(1024, 600);
    lv_display_set_buffers(d, buffer, NULL, sizeof(buffer), LV_DISPLAY_RENDER_MODE_FULL);
    lv_display_set_flush_cb(d, flush);
    ces_theme_init();
    input = lv_indev_create();
    lv_indev_set_type(input, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(input, read_cb);
    ces_pages_init(lv_screen_active());
    advance(500);

    if (argc == 2 && !strcmp(argv[1], "cursor")) {
        check_agent_cursor();
        return 0;
    }
    if (argc == 2 && !strcmp(argv[1], "pet")) {
        extern void check_pet(void (*touch)(int,int,bool), void (*advance)(int), bool *reduced, bool *kv_error);
        check_pet(touch, advance, &reduced, &kv_error);
        return 0;
    }
    check_weather_navigation();
    check_list_navigation();
    /* Edges of the enlarged menu targets, including either side of a divider. */
    tap(413, 14);
    assert(ces_pages_active() == CES_PAGE_TODO);
    tap(669, 69);
    assert(ces_pages_active() == CES_PAGE_WEATHER);
    tap(410, 68);
    assert(ces_pages_active() == CES_PAGE_CHAT);
    ces_pages_focus_text("不要打开烤箱摄像头");
    assert(ui.visible == ui.main && !ces_camera_playing());
    tap(356, 45);
    ces_pages_focus_text("帮我看“烤箱里面有什么”");
    int queued = ces_pages_inspect_oven();
    assert(queued >= 0 && !ces_camera_playing());
    settle_gestures();
    assert((int)ui.last_clip == queued);
    assert(ces_pages_active() == CES_PAGE_OVEN && ui.visible == ui.camera);
    int preview = (int)ui.last_clip;
    assert(ces_camera_playing() && !ces_oven_query().on);
    advance(1600);
    assert(ces_pages_inspect_oven() == preview);
    advance(1900);
    /* A delayed tool must reuse the same final frame without restarting. */
    assert(!ces_camera_playing() && ces_pages_inspect_oven() == preview);
    assert(!ces_camera_playing() && !ces_oven_query().on);
    tap(356, 45);
    int tool_first = ces_pages_inspect_oven();
    assert(tool_first >= 0 && tool_first < CES_CAMERA_CLIPS);
    advance(400);
    ces_pages_focus_text("帮我看烤箱里面有什么");
    settle_gestures();
    assert(ui.last_clip == (unsigned)tool_first && !ces_oven_query().on);
    assert(ces_camera_snapshot(ui.last_clip).data == ces_camera_snapshot(tool_first).data);
    tap(356, 45);
    ces_pages_focus_text("烤箱有什么功能？");
    assert(ui.visible == ui.main && !ces_camera_playing());
    ces_pages_focus_text("What's in the oven?");
    settle_gestures();
    assert(ui.visible == ui.camera && ces_camera_playing());
    tap(356, 45);
    assert(!ces_camera_playing());
    ces_pages_focus_text("切换到烤箱");
    settle_gestures();
    assert(ces_pages_active() == CES_PAGE_OVEN);
    tap(384, 46);
    assert(ces_pages_active() == CES_PAGE_CHAT);
    tap(541, 69);
    assert(ces_pages_active() == CES_PAGE_OVEN);
    panel_y = 84;
    check_themes();

    for (int i = 0; i < CES_RECIPE_COUNT; ++i) {
        ces_lang_set(i % CES_LANG_MAX);
        ces_oven_ui_refresh();
        tap(160, 246);
        assert(ui.visible == ui.gallery);
        if (i == 8) {
            touch(871, 140, true);
            touch(641, 140, true);
            touch(355, 140, true);
            check_gallery_seam();
            touch(135, 140, true);
            touch(110, 140, false);
            advance(600);
            assert(lv_obj_get_scroll_x(ui.shelf) == SHELF_PAGE_STEP);
            assert(!strcmp(lv_label_get_text(ui.page_label), "2 / 2"));
        }
        tap(147 + (i % 4) * 230, 130 + ((i % 8) / 4) * 188);
        assert(ui.visible == ui.main && ces_oven_query().recipe == i && !ces_oven_query().on);
    }
    tap(260, 150);
    assert(ui.visible == ui.gallery);
    tap(408, 474);
    advance(500);
    assert(lv_obj_get_scroll_x(ui.shelf) == 0);
    assert(!strcmp(lv_label_get_text(ui.page_label), "1 / 2"));
    tap(600, 474);
    advance(500);
    assert(lv_obj_get_scroll_x(ui.shelf) == SHELF_PAGE_STEP);
    touch(141, 140, true);
    touch(386, 140, true);
    touch(656, 140, true);
    check_gallery_seam();
    touch(894, 140, false);
    advance(600);
    assert(lv_obj_get_scroll_x(ui.shelf) == 0);
    tap(890, 42);
    assert(ui.visible == ui.main);

    for (unsigned clip = 0; clip < CES_CAMERA_CLIPS; ++clip) {
        assert(ces_oven_show_camera(clip) && ces_camera_playing());
        CES_JPEG_T key = ces_camera_snapshot(clip);
        assert(key.data && key.size > 512 && key.size <= 5400);
        advance(3080);
        assert(ces_camera_playing());
        advance(320);
        assert(!ces_camera_playing() && ui.visible == ui.camera && !ces_oven_query().on);
        tap(890, 42);
    }
    assert(ces_oven_command(CES_OVEN_PREVIEW, 7) == NULL);
    tap(591, 303);
    tap(719, 305);
    tap(818, 306);
    assert(ces_oven_query().seconds == 720 + 30 + 300 + 900);
    tap(781, 126);
    assert(ces_oven_editing());
    ces_pages_focus_text("帮我看看食谱");
    ces_pages_focus_text("看有什么备忘录");
    assert(ces_oven_editing() && ces_pages_active() == CES_PAGE_OVEN && !ces_cursor_busy());
    assert(ces_pages_inspect_oven() == -1 && !ces_camera_playing());
    tap(741, 278);
    assert(lv_roller_get_selected(ui.sec) == 31);
    tap(619, 430);
    assert(!ces_oven_editing() && ces_oven_query().seconds == 1951);
    tap(694, 190);
    tap(741, 278);
    tap(394, 427);
    assert(ces_oven_query().seconds == 1951);

    tap(705, 399);
    assert(ces_oven_query().on);
    tap(602, 307);
    assert(ces_oven_query().remaining >= 1980);
    tap(183, 252);
    tap(149, 130);
    assert(ui.visible == ui.gallery && ces_oven_query().recipe == 7);
    tap(877, 40);
    tap(727, 413);
    assert(!ces_oven_query().on);
    tap(776, 125);
    tap(781, 45);
    assert(ces_oven_query().seconds == 0);
    tap(722, 391);
    assert(ces_oven_editing());
    tap(377, 446);
    tap(459, 420);
    assert(ces_oven_query().temp == 180);
    touch(313, 423, true);
    touch(180, 423, true);
    touch(180, 423, false);
    advance(360);
    assert(ces_oven_query().temp < 100);

    for (int j = 0; j < 40; ++j) {
        ces_oven_gallery(true);
        advance(40);
        ces_oven_gallery(false);
        advance(20);
    }
    advance(600);
    assert(ui.visible == ui.main);

    /* Holding Stop across expiry must not click the newly displayed Start. */
    assert(!ces_oven_command(CES_OVEN_TIMER, 1));
    assert(!ces_oven_command(CES_OVEN_START, 0));
    ces_pages_focus_text("看一下 todo");
    assert(!ces_cursor_busy() && ces_pages_active() == CES_PAGE_OVEN);
    advance(820);
    touch(722, 398, true);
    advance(560);
    touch(722, 398, false);
    assert(!ces_oven_query().on && ces_oven_query().done);
    check_controls();
    check_voice();
    return 0;
}

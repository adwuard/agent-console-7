/** Oven views share a single LVGL timer. No worker threads or screen loads. */
#include "ces_oven.h"
#include "ces_oven_control.h"
#include "ces_camera.h"
#include "ces_cursor.h"
#include "ces_pages.h"
#include "ces_settings.h"
#include "ces_theme.h"
#include "ces_ui.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define PAPER CES_COLOR_CARD
#define BUTTON CES_COLOR_ACCENT
#define PHOTO_W 420
#define PHOTO_H 210

typedef struct {
    lv_obj_t *main, *gallery, *editor, *visible, *requested;
    lv_obj_t *arrows[2];
    bool agent_editor;
    unsigned requested_clip;
    int requested_shelf;
    unsigned pending;
    lv_obj_t *title, *status, *dot, *photo, *recipes;
    lv_obj_t *temp_caption, *temp, *slider;
    lv_obj_t *clock, *caption, *edit, *progress, *power, *power_label;
    lv_obj_t *quick[3];
    lv_obj_t *gallery_title, *hint, *back, *shelf, *page_label;
    lv_obj_t *camera, *cam_open, *cam_title, *cam_back, *cam_replay;
    unsigned last_clip;
    uint32_t preview_at;
    bool return_after_video;
    lv_obj_t *names[CES_RECIPE_COUNT], *params[CES_RECIPE_COUNT];
    lv_obj_t *edit_title, *hour, *min, *sec, *unit_hour, *unit_min, *unit_sec, *cancel, *save, *clear;
    bool dragging;
    bool running;
    bool pressed_stop;
    int displayed_seconds;
} OVEN_UI_T;

static OVEN_UI_T ui;
static const int increments[] = {30, 300, 900};

static lv_obj_t *box(lv_obj_t *parent, int x, int y, int w, int h, int radius, uint32_t color)
{
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_size(o, w, h);
    lv_obj_set_style_radius(o, radius, 0);
    ces_bind_bg(o, color, 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    return o;
}

static lv_obj_t *label(lv_obj_t *parent, int x, int y, const lv_font_t *font, uint32_t color)
{
    lv_obj_t *l = lv_label_create(parent);
    lv_label_set_text(l, "");
    lv_obj_set_style_text_font(l, font, 0);
    ces_bind_text(l, color, 0);
    lv_obj_set_pos(l, x, y);
    return l;
}

static void tappable(lv_obj_t *obj, lv_event_cb_t cb, int value)
{
    lv_obj_add_flag(obj, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_opa(obj, LV_OPA_70, LV_STATE_PRESSED);
    lv_obj_add_event_cb(obj, cb, LV_EVENT_CLICKED, (void *)(intptr_t)value);
}

/* Return the label, so language changes do not depend on child indices. */
static lv_obj_t *button(lv_obj_t *parent, int x, int y, int w, int h, uint32_t bg,
                        lv_event_cb_t cb, int value, const lv_font_t *font)
{
    lv_obj_t *b = box(parent, x, y, w, h, h/2, bg);
    tappable(b, cb, value);
    lv_obj_t *l = label(b, 0, 0, font, bg == BUTTON ? CES_COLOR_ON_ACCENT : CES_COLOR_INK);
    lv_obj_center(l);
    return l;
}

static void slide(void *obj, int32_t x)
{
    lv_obj_set_style_translate_x(obj, x, 0);
}

static void show_view(lv_obj_t *next)
{
    if (!next || next == ui.visible) {
        return;
    }
    if (ui.visible == ui.camera) {
        ces_camera_stop();
        ui.return_after_video = false;
    }
    lv_anim_delete(ui.visible, slide);
    lv_obj_add_flag(ui.visible, LV_OBJ_FLAG_HIDDEN);
    if (!ces_cursor_busy()) ui.requested = next;
    ui.visible = next;
    lv_obj_remove_flag(next, LV_OBJ_FLAG_HIDDEN);
    slide(next, 0);
    if (!ces_settings_reduce_motion() && lv_obj_is_visible(next)) {
        lv_anim_t a;
        lv_anim_init(&a);
        lv_anim_set_var(&a, next);
        lv_anim_set_exec_cb(&a, slide);
        lv_anim_set_values(&a, next == ui.main ? -30 : 30, 0);
        lv_anim_set_duration(&a, 210);
        lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
        lv_anim_start(&a);
    }
}

bool ces_oven_editing(void)
{
    return ui.dragging || (ui.editor && ui.visible == ui.editor && !ui.agent_editor);
}

bool ces_oven_gallery(bool show)
{
    if (!ui.main || ces_oven_editing()) {
        return false;
    }
    if (!show && ui.visible == ui.camera && ces_camera_playing()) {
        ui.return_after_video = true;
        return true;
    }
    show_view(show ? ui.gallery : ui.main);
    return true;
}

void ces_oven_ui_reset(void)
{
    ui.dragging = ui.agent_editor = false;
    if (!ces_cursor_busy()) ui.requested = ui.main;
    show_view(ui.main);
    ces_oven_ui_update();
}

static bool submit(CES_OVEN_ACTION_E action, int value)
{
    const char *err = ces_oven_command(action, value);
    if (!err) {
        return true;
    }
    CES_STR_ID_E msg = CES_STR_SAVE_FAILED;
    if (!strcmp(err, "timer_limit") || !strcmp(err, "invalid_duration")) {
        msg = CES_STR_OVEN_LIMIT;
    } else if (!strcmp(err, "oven_running")) {
        msg = CES_STR_OVEN_BUSY;
    } else if (!strcmp(err, "set_timer_first")) {
        msg = CES_STR_OVEN_EDIT;
    }
    ces_ui_toast(ces_str(msg));
    ces_oven_ui_update();
    return false;
}

static void recipes_cb(lv_event_t *e)
{
    ces_oven_gallery((intptr_t)lv_event_get_user_data(e) != 0);
}

static void select_cb(lv_event_t *e)
{
    if (submit(CES_OVEN_PREVIEW, (int)(intptr_t)lv_event_get_user_data(e))) {
        show_view(ui.main);
    }
}

static void temp_cb(lv_event_t *e)
{
    int temp = ces_oven_query().temp + (int)(intptr_t)lv_event_get_user_data(e);
    submit(CES_OVEN_TEMP, LV_CLAMP(CES_OVEN_MIN_C, temp, CES_OVEN_MAX_C));
}

static void slider_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_PRESSED) {
        ui.dragging = true;
    } else if (code == LV_EVENT_VALUE_CHANGED && ui.dragging) {
        lv_label_set_text_fmt(ui.temp, "%d°C", (int)lv_slider_get_value(ui.slider));
    } else if (code == LV_EVENT_RELEASED && ui.dragging) {
        ui.dragging = false;
        submit(CES_OVEN_TEMP, lv_slider_get_value(ui.slider));
    } else if (code == LV_EVENT_PRESS_LOST) {
        ui.dragging = false;
        ces_oven_ui_update();
    }
}

static void add_cb(lv_event_t *e)
{
    submit(CES_OVEN_ADD, (int)(intptr_t)lv_event_get_user_data(e));
}

static void select_duration(int seconds)
{
    lv_roller_set_selected(ui.hour, seconds / 3600, LV_ANIM_OFF);
    lv_roller_set_selected(ui.min, seconds / 60 % 60, LV_ANIM_OFF);
    lv_roller_set_selected(ui.sec, seconds % 60, LV_ANIM_OFF);
}

static void edit_cb(lv_event_t *e)
{
    (void)e;
    CES_OVEN_STATE_T state = ces_oven_query();
    int seconds = state.on ? state.remaining : state.seconds;
    show_view(ui.editor);
    select_duration(seconds);
}

static void finish_cb(lv_event_t *e)
{
    int choice = (int)(intptr_t)lv_event_get_user_data(e);
    if (choice >= 0) {
        int seconds = choice ? (int)(lv_roller_get_selected(ui.hour) * 3600 +
                                     lv_roller_get_selected(ui.min) * 60 + lv_roller_get_selected(ui.sec)) : 0;
        if (!submit(CES_OVEN_TIMER, seconds)) {
            return;
        }
    }
    show_view(ui.main);
}

static void power_pressed_cb(lv_event_t *e)
{
    (void)e;
    ui.pressed_stop = ui.running;
}

static void power_cb(lv_event_t *e)
{
    /* Discard a stale tap if expiry or an MCP action changed the button. */
    if (ui.pressed_stop != ces_oven_query().on) {
        ces_oven_ui_update();
        return;
    }
    if (ui.pressed_stop) {
        submit(CES_OVEN_STOP, 0);
    } else if (!ces_oven_query().seconds) {
        edit_cb(e);
    } else {
        submit(CES_OVEN_START, 0);
    }
}

bool ces_oven_show_camera(unsigned clip)
{
    if (!ui.camera || ces_oven_editing() || !ces_camera_play(clip)) {
        return false;
    }
    if (!ces_cursor_busy()) ui.requested_clip = clip;
    ui.last_clip = clip;
    ui.preview_at = lv_tick_get();
    ui.return_after_video = false;
    show_view(ui.camera);
    return true;
}

static void show_controls(int unused)
{
    (void)unused;
    ui.agent_editor = false;
    show_view(ui.main);
}

static void show_gallery(int unused)
{
    (void)unused;
    show_view(ui.gallery);
}

static void play_camera(int clip)
{
    ces_oven_show_camera((unsigned)clip);
}

/* Leaving the oven resets its dashboard. Plan from that view even when
 * the previous page change has not reached the screen yet. */
void ces_oven_agent_enter(void)
{
    ui.requested = ui.main;
}

static void sync_view(void)
{
    if (!ces_cursor_busy()) {
        ui.requested = ui.visible;
        ui.requested_clip = ui.last_clip;
    }
}

bool ces_oven_agent_gallery(bool show)
{
    if (!ui.main || ces_oven_editing()) return false;
    sync_view();
    if (ui.requested == ui.camera) {
        ces_cursor_wait_while(ces_camera_playing);
        ces_cursor_tap(lv_obj_get_parent(ui.cam_back), show_controls, 0);
        ui.requested = ui.main;
    }
    if (show && ui.requested != ui.gallery) {
        ces_cursor_tap(lv_obj_get_parent(ui.recipes), show_gallery, 0);
        ui.requested = ui.gallery;
    } else if (!show && ui.requested == ui.gallery) {
        ces_cursor_tap(lv_obj_get_parent(ui.back), show_controls, 0);
        ui.requested = ui.main;
    }
    return true;
}

int ces_oven_inspect(void)
{
    /* Pin a clip before queuing the tap. Both transcript and MCP can arrive
     * before the first frame is on screen. */
    if (!ui.camera || ces_oven_editing()) return -1;
    sync_view();
    if (ui.requested == ui.camera && (ui.visible != ui.camera ||
        ces_camera_playing() || lv_tick_elaps(ui.preview_at) < 30000)) {
        return (int)ui.requested_clip;
    }
    ces_oven_agent_gallery(false);
    unsigned clip = lv_rand(0, CES_CAMERA_CLIPS - 1);
    if (!ces_camera_snapshot(clip).data) return -1;
    ui.requested = ui.camera;
    ui.requested_clip = clip;
    ces_cursor_tap(lv_obj_get_parent(ui.cam_open), play_camera, (int)clip);
    return (int)clip;
}

static void camera_cb(lv_event_t *e)
{
    int action = (int)(intptr_t)lv_event_get_user_data(e);
    if (action < 0) {
        show_view(ui.main);
    } else {
        ces_oven_show_camera(action ? ui.last_clip : (ui.last_clip + 1) % CES_CAMERA_CLIPS);
    }
}

static void create_camera(void)
{
    ui.cam_title = label(ui.camera, 64, 21, ces_fonts->serif_30, CES_COLOR_INK);
    ui.cam_back = button(ui.camera, 810, 14, 140, 48, CES_COLOR_SURFACE, camera_cb, -1, ces_fonts->sans_20);
    lv_obj_t *frame = box(ui.camera, 224, 80, CES_CAMERA_W, CES_CAMERA_H, 20, CES_COLOR_INK);
    lv_obj_set_style_clip_corner(frame, true, 0);
    ces_camera_init(lv_image_create(frame));
    ui.cam_replay = button(ui.camera, 413, 428, 198, 54, BUTTON, camera_cb, 1, ces_fonts->sans_20);
}

static void create_dashboard(void)
{
    lv_obj_t *root = ui.main;
    ui.title = label(root, 64, 19, ces_fonts->serif_30, CES_COLOR_INK);
    ui.cam_open = button(root, 524, 14, 174, 48, CES_COLOR_SURFACE, camera_cb, 0, ces_fonts->sans_16);
    ui.status = label(root, 0, 0, ces_fonts->sans_20, CES_COLOR_ACCENT_DEEP);
    lv_obj_set_width(ui.status, 170);
    lv_obj_set_style_text_align(ui.status, LV_TEXT_ALIGN_RIGHT, 0);
    lv_obj_set_pos(ui.status, 707, 25);
    ui.dot = box(root, 890, 33, 12, 12, 6, CES_COLOR_LINE);

    lv_obj_t *cover = box(root, 64, 80, PHOTO_W, PHOTO_H, 24, CES_COLOR_SURFACE);
    lv_obj_set_style_clip_corner(cover, true, 0);
    tappable(cover, recipes_cb, 1);
    ui.photo = lv_image_create(cover);
    ui.recipes = button(cover, 16, 145, 166, 48, PAPER, recipes_cb, 1, ces_fonts->sans_20);

    ui.temp_caption = label(root, 64, 331, ces_fonts->sans_20, CES_COLOR_INK_SOFT);
    ui.temp = label(root, 298, 310, ces_fonts->serif_42, CES_COLOR_INK);
    lv_obj_set_width(ui.temp, 186);
    lv_obj_set_style_text_align(ui.temp, LV_TEXT_ALIGN_RIGHT, 0);
    lv_label_set_text(button(root, 64, 397, 52, 52, CES_COLOR_SURFACE, temp_cb, -5, ces_fonts->sans_24), "–");
    lv_label_set_text(button(root, 432, 397, 52, 52, CES_COLOR_SURFACE, temp_cb, 5, ces_fonts->sans_24), "+");
    ui.slider = lv_slider_create(root);
    lv_obj_set_pos(ui.slider, 144, 418);
    lv_obj_set_size(ui.slider, 260, 10);
    lv_obj_set_ext_click_area(ui.slider, 18);
    lv_slider_set_range(ui.slider, CES_OVEN_MIN_C, CES_OVEN_MAX_C);
    ces_bind_bg(ui.slider, CES_COLOR_LINE, LV_PART_MAIN);
    ces_bind_bg(ui.slider, CES_COLOR_ACCENT, LV_PART_INDICATOR);
    ces_bind_bg(ui.slider, BUTTON, LV_PART_KNOB);
    lv_obj_set_style_pad_all(ui.slider, 10, LV_PART_KNOB);
    lv_obj_add_event_cb(ui.slider, slider_cb, LV_EVENT_ALL, NULL);

    lv_obj_t *timer = box(root, 524, 80, 384, 388, 26, PAPER);
    ui.caption = label(timer, 26, 32, ces_fonts->sans_20, CES_COLOR_INK_SOFT);
    ui.edit = button(timer, 188, 22, 170, 48, CES_COLOR_SURFACE, edit_cb, 0, ces_fonts->sans_16);
    ui.clock = label(timer, 18, 88, ces_fonts->serif_42, CES_COLOR_INK);
    lv_obj_set_width(ui.clock, 348);
    lv_obj_set_style_text_align(ui.clock, LV_TEXT_ALIGN_CENTER, 0);
    tappable(ui.clock, edit_cb, 0);
    lv_obj_t *track = box(timer, 26, 166, 332, 7, 4, CES_COLOR_SURFACE);
    ui.progress = box(track, 0, 0, 0, 7, 4, CES_COLOR_ACCENT);
    for (int i = 0; i < 3; ++i) {
        ui.quick[i] = button(timer, 26 + 114*i, 201, 104, 54, CES_COLOR_SURFACE,
                             add_cb, increments[i], ces_fonts->sans_16);
    }
    ui.power_label = button(timer, 26, 296, 332, 64, BUTTON, power_cb, 0, ces_fonts->sans_24);
    ui.power = lv_obj_get_parent(ui.power_label);
    lv_obj_add_event_cb(ui.power, power_pressed_cb, LV_EVENT_PRESSED, NULL);
}

#define CARD_W 210
#define CARD_GAP 20
#define CARD_STEP (CARD_W + CARD_GAP)
/* Keep a full column gap between pages without adding a trailing margin. */
#define SHELF_PAGE_STEP (4 * CARD_STEP)
#define SHELF_W (SHELF_PAGE_STEP - CARD_GAP)

static void shelf_scrolled(lv_event_t *e)
{
    (void)e;
    if (!ces_cursor_busy()) ui.requested_shelf = lv_obj_get_scroll_x(ui.shelf) >= SHELF_PAGE_STEP / 2;
    lv_label_set_text(ui.page_label, lv_obj_get_scroll_x(ui.shelf) >= SHELF_PAGE_STEP / 2 ? "2 / 2" : "1 / 2");
}

static void go_to_shelf(int page)
{
    lv_obj_scroll_to_x(ui.shelf, page * SHELF_PAGE_STEP, ces_settings_reduce_motion() ? LV_ANIM_OFF : LV_ANIM_ON);
}

static void shelf_page(lv_event_t *e)
{
    go_to_shelf((int)(intptr_t)lv_event_get_user_data(e));
}

static void create_gallery(void)
{
    ui.gallery_title = label(ui.gallery, 64, 16, ces_fonts->serif_30, CES_COLOR_INK);
    ui.hint = label(ui.gallery, 300, 29, ces_fonts->sans_16, CES_COLOR_INK_SOFT);
    ui.back = button(ui.gallery, 815, 14, 140, 48, CES_COLOR_SURFACE, recipes_cb, 0, ces_fonts->sans_20);
    ui.shelf = box(ui.gallery, 62, 70, SHELF_W, 362, 0, CES_COLOR_BG);
    lv_obj_add_flag(ui.shelf, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_SCROLL_ONE);
    lv_obj_set_scroll_dir(ui.shelf, LV_DIR_HOR);
    lv_obj_set_scroll_snap_x(ui.shelf, LV_SCROLL_SNAP_START);
    lv_obj_set_scrollbar_mode(ui.shelf, LV_SCROLLBAR_MODE_OFF);
    for (int i = 0; i < 2; ++i) {
        lv_obj_t *arrow = button(ui.gallery, 392 + 176*i, 454, 64, 46, CES_COLOR_SURFACE, shelf_page, i, ces_fonts->sans_24);
        lv_label_set_text(arrow, i ? ">" : "<");
        ui.arrows[i] = lv_obj_get_parent(arrow);
    }
    ui.page_label = label(ui.gallery, 464, 466, ces_fonts->sans_16, CES_COLOR_INK_SOFT);
    lv_obj_set_width(ui.page_label, 96);
    lv_obj_set_style_text_align(ui.page_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text(ui.page_label, "1 / 2");
    lv_obj_add_event_cb(ui.shelf, shelf_scrolled, LV_EVENT_SCROLL_END, NULL);

    lv_obj_t *page = NULL;
    for (int i = 0; i < CES_RECIPE_COUNT; ++i) {
        if (i % 8 == 0) {
            page = box(ui.shelf, SHELF_PAGE_STEP * (i / 8), 0, SHELF_W, 362, 0, CES_COLOR_BG);
            lv_obj_add_flag(page, LV_OBJ_FLAG_SNAPPABLE);
        }
        lv_obj_t *card = box(page, CARD_STEP * (i % 4), 188*((i%8)/4), CARD_W, 174, 18, PAPER);
        tappable(card, select_cb, i);
        lv_obj_set_style_clip_corner(card, true, 0);
        lv_obj_t *image = lv_image_create(card);
        lv_image_set_src(image, ces_recipes[i].photo);
        lv_image_set_pivot(image, 0, 0);
        lv_image_set_scale(image, 128);
        ui.names[i] = label(card, 14, 110, ces_fonts->sans_20, CES_COLOR_INK);
        ui.params[i] = label(card, 14, 141, ces_fonts->sans_16, CES_COLOR_INK_SOFT);
    }
}

static lv_obj_t *roller(int x, int max)
{
    char options[3*60];
    for (int i = 0; i <= max; ++i) {
        snprintf(options + 3*i, 3, "%02d", i);
        if (i < max) {
            options[3*i + 2] = '\n';
        }
    }
    lv_obj_t *r = lv_roller_create(ui.editor);
    lv_roller_set_options(r, options, LV_ROLLER_MODE_NORMAL);
    lv_obj_set_style_text_font(r, ces_fonts->serif_30, 0);
    lv_obj_set_style_text_line_space(r, 10, 0);
    ces_bind_text(r, CES_COLOR_INK_FAINT, 0);
    ces_bind_bg(r, PAPER, 0);
    lv_obj_set_style_border_width(r, 0, 0);
    lv_obj_set_style_radius(r, 20, 0);
    ces_bind_bg(r, BUTTON, LV_PART_SELECTED);
    ces_bind_text(r, CES_COLOR_ON_ACCENT, LV_PART_SELECTED);
    lv_obj_set_style_anim_duration(r, ces_settings_reduce_motion() ? 0 : 130, 0);
    lv_obj_set_width(r, 168);
    lv_roller_set_visible_row_count(r, 5);
    lv_obj_set_pos(r, x, 108);
    return r;
}

static void create_editor(void)
{
    ui.edit_title = label(ui.editor, 64, 20, ces_fonts->serif_30, CES_COLOR_INK);
    ui.clear = button(ui.editor, 696, 16, 225, 48, CES_COLOR_SURFACE, finish_cb, 0, ces_fonts->sans_16);
    ui.unit_hour = label(ui.editor, 200, 70, ces_fonts->sans_20, CES_COLOR_INK_SOFT);
    ui.unit_min = label(ui.editor, 428, 70, ces_fonts->sans_20, CES_COLOR_INK_SOFT);
    ui.unit_sec = label(ui.editor, 656, 70, ces_fonts->sans_20, CES_COLOR_INK_SOFT);
    lv_obj_t *units[] = {ui.unit_hour, ui.unit_min, ui.unit_sec};
    for (int i = 0; i < 3; ++i) {
        lv_obj_set_width(units[i], 168);
        lv_obj_set_style_text_align(units[i], LV_TEXT_ALIGN_CENTER, 0);
    }
    ui.hour = roller(200, CES_OVEN_MAX_S / 3600);
    ui.min = roller(428, 59);
    ui.sec = roller(656, 59);
    lv_label_set_text(label(ui.editor, 392, 197, ces_fonts->serif_42, CES_COLOR_INK), ":");
    lv_label_set_text(label(ui.editor, 620, 197, ces_fonts->serif_42, CES_COLOR_INK), ":");
    ui.cancel = button(ui.editor, 294, 409, 204, 60, CES_COLOR_SURFACE, finish_cb, -1, ces_fonts->sans_20);
    ui.save = button(ui.editor, 526, 409, 204, 60, BUTTON, finish_cb, 1, ces_fonts->sans_20);
}

static void breathe(void *obj, int32_t opacity)
{
    lv_obj_set_style_bg_opa(obj, opacity, 0);
}

static void update_status(bool on)
{
    lv_anim_delete(ui.dot, breathe);
    breathe(ui.dot, LV_OPA_COVER);
    lv_obj_set_style_bg_color(ui.dot, CES_C(on ? CES_COLOR_ACCENT : CES_COLOR_LINE), 0);
    if (on && !ces_settings_reduce_motion()) {
        lv_anim_t a;
        lv_anim_init(&a);
        lv_anim_set_var(&a, ui.dot);
        lv_anim_set_exec_cb(&a, breathe);
        lv_anim_set_values(&a, LV_OPA_COVER, LV_OPA_30);
        lv_anim_set_duration(&a, 820);
        lv_anim_set_playback_duration(&a, 820);
        lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
        lv_anim_start(&a);
    }
}

static void update_clock(CES_OVEN_STATE_T state)
{
    int seconds = state.on ? state.remaining : state.done ? 0 : state.seconds;
    ui.displayed_seconds = seconds;
    if (seconds >= 3600)
        lv_label_set_text_fmt(ui.clock, "%02d:%02d:%02d", seconds/3600, seconds/60%60, seconds%60);
    else
        lv_label_set_text_fmt(ui.clock, "%02d:%02d", seconds/60, seconds%60);
    int width = state.on ? (int)(332LL * (state.total - state.remaining) / state.total)
                         : state.done ? 332 : 0;
    lv_obj_set_width(ui.progress, width);
}

static void render_state(CES_OVEN_STATE_T state)
{
    const CES_RECIPE_T *recipe = state.recipe >= 0 ? &ces_recipes[state.recipe] : NULL;
    lv_label_set_text(ui.title, ces_str(recipe ? recipe->title : CES_STR_MENU_OVEN));
    const lv_image_dsc_t *src = recipe ? recipe->photo : ces_recipes[0].photo;
    if (lv_image_get_src(ui.photo) != src) {
        lv_image_set_src(ui.photo, src);
    }
    lv_label_set_text(ui.status, ces_str(state.on ? CES_STR_OVEN_HEATING :
                                        state.done ? CES_STR_OVEN_DONE : CES_STR_OVEN_READY));
    if (!ui.dragging) {
        lv_label_set_text_fmt(ui.temp, "%d°C", state.temp);
        lv_slider_set_value(ui.slider, state.temp, ces_settings_reduce_motion() ? LV_ANIM_OFF : LV_ANIM_ON);
    }
    lv_label_set_text(ui.caption, ces_str(state.on ? CES_STR_OVEN_LEFT : CES_STR_OVEN_TIME));
    if (state.done && state.seconds >= 3600) {
        lv_label_set_text_fmt(ui.power_label, "%s  %02d:%02d:%02d", ces_str(CES_STR_OVEN_START),
                              state.seconds / 3600, state.seconds / 60 % 60, state.seconds % 60);
    } else if (state.done) {
        lv_label_set_text_fmt(ui.power_label, "%s  %02d:%02d", ces_str(CES_STR_OVEN_START),
                              state.seconds / 60, state.seconds % 60);
    } else {
        lv_label_set_text(ui.power_label, ces_str(state.on ? CES_STR_OVEN_STOP :
                                                 state.seconds ? CES_STR_OVEN_START : CES_STR_OVEN_EDIT));
    }
    lv_obj_set_style_bg_color(ui.power, CES_C(state.on ? CES_COLOR_INK : BUTTON), 0);
    ui.running = state.on;
    update_status(state.on);
    update_clock(state);
}

void ces_oven_ui_update(void)
{
    if (ui.main && !ui.pending) render_state(ces_oven_query());
}

static void preview_temperature(int temp)
{
    lv_slider_set_value(ui.slider, temp, LV_ANIM_OFF);
    lv_label_set_text_fmt(ui.temp, "%d°C", temp);
}

static void preview_time(int seconds)
{
    ui.agent_editor = true;
    show_view(ui.editor);
    select_duration(seconds);
}

static void preview_recipe(int recipe)
{
    show_controls(0);
    render_state((CES_OVEN_STATE_T){.recipe = recipe, .temp = ces_recipes[recipe].temp,
                                    .seconds = ces_recipes[recipe].seconds});
}

static void present_result(const void *result)
{
    /* Show intermediate steps in order. The final countdown uses live time. */
    --ui.pending;
    render_state(ui.pending ? *(const CES_OVEN_STATE_T *)result : ces_oven_query());
}

void ces_oven_agent_cancel(void)
{
    if (ui.agent_editor) show_controls(0);
    ui.requested = ui.visible;
    ui.requested_clip = ui.last_clip;
    ui.requested_shelf = lv_obj_get_scroll_x(ui.shelf) >= SHELF_PAGE_STEP / 2;
    if (ui.pending) {
        ui.pending = 0;
        ces_oven_ui_update();
    }
}

static void queue_timer(int seconds)
{
    ces_cursor_tap(lv_obj_get_parent(ui.edit), preview_time, seconds);
    ces_cursor_tap(lv_obj_get_parent(seconds ? ui.save : ui.clear), show_controls, 0);
}

const char *ces_oven_agent_configure(int temp, int seconds, bool start)
{
    if (ces_oven_editing()) return "editor_open";
    if (ces_oven_voice_echo(temp, seconds, start)) return NULL;
    bool was_on = ces_oven_query().on;
    const char *error = ces_oven_configure(temp, seconds, start);
    if (error || (start && was_on)) return error;
    if (!ces_pages_open_oven()) {
        ces_oven_ui_update();
        return NULL;
    }

    CES_OVEN_STATE_T result = ces_oven_query();
    ++ui.pending;
    ces_oven_agent_gallery(false);
    if (temp != CES_OVEN_UNSET) ces_cursor_drag(ui.slider, preview_temperature, temp);
    if (seconds != CES_OVEN_UNSET) queue_timer(seconds);
    if (start) ces_cursor_tap(ui.power, NULL, 0);
    ces_cursor_render(present_result, &result, sizeof(result));
    return NULL;
}

const char *ces_oven_agent_command(CES_OVEN_ACTION_E action, int value)
{
    if (action == CES_OVEN_START) return ces_oven_agent_configure(CES_OVEN_UNSET, CES_OVEN_UNSET, true);
    if (action == CES_OVEN_TEMP) return ces_oven_agent_configure(value, CES_OVEN_UNSET, false);
    if (action == CES_OVEN_TIMER) return ces_oven_agent_configure(CES_OVEN_UNSET, value, false);
    /* Never let an old start animation visually outlive a stop. */
    if (action == CES_OVEN_STOP && ui.pending) ces_cursor_cancel();
    if (action == CES_OVEN_STOP && ces_oven_editing()) ces_oven_ui_reset();
    if (ces_oven_editing()) return "editor_open";
    CES_OVEN_STATE_T before = ces_oven_query();
    const char *error = ces_oven_apply(action, value);
    if (error) return error;
    if (!ces_pages_open_oven()) {
        ces_oven_ui_update();
        return NULL;
    }
    if (action == CES_OVEN_RUN && before.on) return NULL;

    ++ui.pending;
    CES_OVEN_STATE_T result = ces_oven_query();
    if (action == CES_OVEN_RUN) {
        ces_oven_agent_gallery(true);
        int shelf = value / 8;
        if (ui.requested_shelf != shelf) {
            ces_cursor_tap(ui.arrows[shelf], go_to_shelf, shelf);
            ui.requested_shelf = shelf;
        }
        ces_cursor_tap(lv_obj_get_parent(ui.names[value]), preview_recipe, value);
        ui.requested = ui.main;
        ces_cursor_tap(ui.power, NULL, 0);
    } else {
        ces_oven_agent_gallery(false);
        if (action == CES_OVEN_ADD) {
            int i = 0;
            while (i < 3 && increments[i] != value) ++i;
            if (i < 3) {
                ces_cursor_tap(lv_obj_get_parent(ui.quick[i]), NULL, 0);
            } else {
                queue_timer(result.on ? result.remaining : result.seconds);
            }
        } else if (before.on) {
            ces_cursor_tap(ui.power, NULL, 0);
        }
    }
    ces_cursor_render(present_result, &result, sizeof(result));
    return NULL;
}

static void tick_cb(lv_timer_t *t)
{
    (void)t;
    if (ui.return_after_video && !ces_camera_playing()) {
        show_view(ui.main);
    }
    if (ui.running && !ui.pending) {
        CES_OVEN_STATE_T state = ces_oven_query();
        if (!state.on) {
            ces_oven_ui_update();
        } else if (state.remaining != ui.displayed_seconds) {
            update_clock(state);
        }
    }
}

void ces_oven_ui_refresh(void)
{
    if (!ui.main) {
        return;
    }
    lv_label_set_text_fmt(ui.recipes, "%s  >", ces_str(CES_STR_OVEN_RECIPES));
    lv_label_set_text(ui.temp_caption, ces_str(CES_STR_OVEN_TEMP));
    lv_label_set_text(ui.edit, ces_str(CES_STR_OVEN_EDIT));
    for (int i = 0; i < 3; ++i) {
        int sec = increments[i];
        lv_label_set_text_fmt(ui.quick[i], "+%d %s", sec < 60 ? sec : sec/60,
                              ces_str(sec < 60 ? CES_STR_OVEN_SEC : CES_STR_OVEN_MIN));
    }
    lv_label_set_text(ui.cam_open, ces_str(CES_STR_OVEN_CAMERA));
    lv_label_set_text_fmt(ui.cam_title, "%s  ·  %s", ces_str(CES_STR_OVEN_CAMERA), ces_str(CES_STR_OVEN_DEMO));
    lv_label_set_text(ui.cam_back, ces_str(CES_STR_OVEN_BACK));
    lv_label_set_text(ui.cam_replay, ces_str(CES_STR_OVEN_REPLAY));
    lv_label_set_text(ui.gallery_title, ces_str(CES_STR_OVEN_RECIPES));
    lv_label_set_text(ui.hint, ces_str(CES_STR_OVEN_CHOOSE));
    lv_label_set_text_fmt(ui.back, "<  %s", ces_str(CES_STR_OVEN_BACK));
    for (int i = 0; i < CES_RECIPE_COUNT; ++i) {
        lv_label_set_text(ui.names[i], ces_str(ces_recipes[i].title));
        lv_label_set_text_fmt(ui.params[i], "%d°C   ·   %d %s", ces_recipes[i].temp,
                              ces_recipes[i].seconds/60, ces_str(CES_STR_OVEN_MIN));
    }
    lv_label_set_text(ui.edit_title, ces_str(CES_STR_OVEN_EDIT));
    lv_label_set_text(ui.clear, ces_str(CES_STR_OVEN_CLEAR));
    lv_label_set_text(ui.unit_hour, ces_str(CES_STR_OVEN_HOUR));
    lv_label_set_text(ui.unit_min, ces_str(CES_STR_OVEN_MIN));
    lv_label_set_text(ui.unit_sec, ces_str(CES_STR_OVEN_SEC));
    lv_label_set_text(ui.cancel, ces_str(CES_STR_WIFI_CANCEL));
    lv_label_set_text(ui.save, ces_str(CES_STR_TODO_SAVE));
    ces_oven_ui_update();
}

void ces_oven_ui_create(lv_obj_t *parent)
{
    ui.requested = ui.visible = ui.main = box(parent, 0, 0, CES_SCREEN_W, 515, 0, CES_COLOR_BG);
    ui.gallery = box(parent, 0, 0, CES_SCREEN_W, 515, 0, CES_COLOR_BG);
    ui.editor = box(parent, 0, 0, CES_SCREEN_W, 515, 0, CES_COLOR_BG);
    ui.camera = box(parent, 0, 0, CES_SCREEN_W, 515, 0, CES_COLOR_BG);
    lv_obj_add_flag(ui.camera, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(ui.gallery, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(ui.editor, LV_OBJ_FLAG_HIDDEN);
    create_dashboard();
    create_gallery();
    create_camera();
    create_editor();
    ces_oven_ui_refresh();
    lv_timer_create(tick_cb, 250, NULL);
}

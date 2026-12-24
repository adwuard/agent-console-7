/**
 * @file ces_pages.c
 * @brief Top menu and the full-width page panels
 *        that slide over the personal-agent conversation.
 */

#include "ces_pages.h"
#include <stdint.h>
#include "ces_intent.h"

#include "ces_attract.h"
#include "ces_cursor.h"
#include "ces_i18n.h"
#include "ces_oven.h"
#include "ces_oven_control.h"
#include "ces_pet.h"
#include "ces_settings.h"
#include "ces_theme.h"
#include "ces_todo.h"
#include "ces_ui.h"
#include "ces_weather.h"

/***********************************************************
************************macro define************************
***********************************************************/
#define PAGE_Y   84
#define PAGE_H   (CES_SCREEN_H - PAGE_Y)
#define ITEM_W   128
#define MENU_H   60
#define MENU_X   284
#define WEATHER_ECHO_MS 10000

/***********************************************************
***********************typedef define***********************
***********************************************************/
typedef struct {
    lv_obj_t *item[CES_PAGE_MAX];
    lv_obj_t *item_label[CES_PAGE_MAX];
    lv_obj_t *panel[CES_PAGE_MAX];
    CES_PAGE_E active, requested;
    bool weather_voice;
    uint32_t weather_at;
} PAGES_T;

/***********************************************************
***********************variable define**********************
***********************************************************/
static PAGES_T s_pg;

/***********************************************************
***********************function define**********************
***********************************************************/
static void anim_opa_cb(void *var, int32_t v)
{
    lv_obj_set_style_opa((lv_obj_t *)var, (lv_opa_t)v, 0);
}

static void anim_y_cb(void *var, int32_t v)
{
    lv_obj_set_style_translate_y((lv_obj_t *)var, v, 0);
}

static void menu_item_cb(lv_event_t *e)
{
    CES_PAGE_E page = (CES_PAGE_E)(intptr_t)lv_event_get_user_data(e);

    ces_pages_show((page == s_pg.active) ? CES_PAGE_CHAT : page);
}

static void menu_refresh(void)
{
    for (int p = CES_PAGE_CHAT; p < CES_PAGE_MAX; ++p) {
        bool on = (s_pg.active == (CES_PAGE_E)p);
        lv_obj_set_style_bg_opa(s_pg.item[p], on ? LV_OPA_20 : LV_OPA_TRANSP, 0);
        lv_obj_set_style_text_color(s_pg.item_label[p],
                                    CES_C(on ? CES_COLOR_ACCENT_DEEP : CES_COLOR_INK_SOFT), 0);
        lv_obj_set_style_text_font(s_pg.item_label[p],
                                   ces_lang_get() == CES_LANG_JA ? ces_fonts->sans_16 : ces_fonts->sans_20, 0);
    }
}

/* Draw separators on the menu itself so every pixel still belongs to a button. */
static void separators(lv_event_t *e)
{
    lv_area_t a;
    lv_obj_get_coords(lv_event_get_target(e), &a);
    lv_draw_line_dsc_t dot;
    lv_draw_line_dsc_init(&dot);
    dot.color = CES_C(CES_COLOR_INK_FAINT);
    dot.width = 2;
    dot.round_start = dot.round_end = 1;
    for (int i = 1; i < CES_PAGE_MAX; ++i) {
        dot.p1.x = dot.p2.x = a.x1 + i * ITEM_W;
        for (int j = -2; j <= 2; ++j) {
            dot.opa = (lv_opa_t)(212 - LV_ABS(j) * 48);
            dot.p1.y = a.y1 + MENU_H / 2 + j * 6 - 1;
            dot.p2.y = dot.p1.y + 1;
            lv_draw_line(lv_event_get_layer(e), &dot);
        }
    }
}

static void menu_create(lv_obj_t *parent)
{
    lv_obj_t *menu = lv_obj_create(parent);
    lv_obj_remove_style_all(menu);
    lv_obj_remove_flag(menu, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_pos(menu, MENU_X, (PAGE_Y - MENU_H) / 2);
    lv_obj_set_size(menu, ITEM_W * CES_PAGE_MAX, MENU_H);
    lv_obj_set_style_radius(menu, 18, 0);
    lv_obj_set_style_clip_corner(menu, true, 0);
    ces_bind_bg(menu, CES_COLOR_CARD, 0);
    lv_obj_set_style_bg_opa(menu, LV_OPA_COVER, 0);
    lv_obj_add_event_cb(menu, separators, LV_EVENT_DRAW_POST, NULL);

    for (int p = CES_PAGE_CHAT; p < CES_PAGE_MAX; ++p) {
        lv_obj_t *btn = lv_button_create(menu);
        lv_obj_remove_style_all(btn);
        lv_obj_remove_flag(btn, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_pos(btn, p * ITEM_W, 0);
        lv_obj_set_size(btn, ITEM_W, MENU_H);
        ces_bind_bg(btn, CES_COLOR_ACCENT, 0);
        lv_obj_set_style_bg_opa(btn, LV_OPA_40, LV_STATE_PRESSED);
        lv_obj_add_event_cb(btn, menu_item_cb, LV_EVENT_CLICKED, (void *)(intptr_t)p);
        s_pg.item[p] = btn;
        s_pg.item_label[p] = lv_label_create(btn);
        lv_obj_center(s_pg.item_label[p]);
    }
}

/***********************************************************
********************public functions************************
***********************************************************/
static void interrupt_agent(void)
{
    s_pg.requested = s_pg.active;
    ces_oven_agent_cancel();
    ces_todo_agent_cancel();
    ces_settings_agent_cancel();
    ces_weather_agent_cancel();
}

void ces_pages_init(lv_obj_t *parent)
{
    ces_cursor_init(interrupt_agent);
    s_pg.active = CES_PAGE_CHAT;
    menu_create(parent);

    for (int p = CES_PAGE_TODO; p < CES_PAGE_MAX; p++) {
        lv_obj_t *panel = lv_obj_create(parent);

        lv_obj_remove_flag(panel, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_pos(panel, 0, PAGE_Y);
        lv_obj_set_size(panel, CES_SCREEN_W, PAGE_H);
        ces_bind_bg(panel, CES_COLOR_BG, 0);
        lv_obj_set_style_bg_opa(panel, LV_OPA_COVER, 0);
        lv_obj_set_style_border_width(panel, 1, 0);
        lv_obj_set_style_border_side(panel, LV_BORDER_SIDE_TOP, 0);
        ces_bind_border(panel, CES_COLOR_LINE, 0);
        lv_obj_set_style_radius(panel, 0, 0);
        lv_obj_set_style_pad_all(panel, 0, 0);
        lv_obj_add_flag(panel, LV_OBJ_FLAG_HIDDEN);
        s_pg.panel[p] = panel;
    }

    ces_todo_ui_create(s_pg.panel[CES_PAGE_TODO]);
    ces_oven_ui_create(s_pg.panel[CES_PAGE_OVEN]);
    ces_weather_create(s_pg.panel[CES_PAGE_WEATHER]);

    ces_pages_refresh();
}

static void show_page(CES_PAGE_E page);

static void reveal(int page)
{
    show_page((CES_PAGE_E)page);
}

static bool request_page(CES_PAGE_E page, bool explicit_request)
{
    if ((unsigned)page >= CES_PAGE_MAX || !ces_ui_can_navigate() ||
        ces_settings_agent_busy() || ces_todo_editing() || ces_weather_picking()) return false;
    if (page != s_pg.requested && (ces_oven_editing() ||
        (s_pg.requested == CES_PAGE_OVEN && ces_oven_query().on))) return false;
    if (!explicit_request && page != CES_PAGE_WEATHER && s_pg.requested != CES_PAGE_CHAT &&
        s_pg.requested != CES_PAGE_WEATHER && s_pg.requested != page) return false;

    ces_attract_activity();
    if (page != s_pg.requested) {
        if (page == CES_PAGE_OVEN) ces_oven_agent_enter();
        s_pg.requested = page;
        ces_cursor_tap(s_pg.item[page], reveal, page);
    }
    return true;
}

bool ces_pages_focus(CES_PAGE_E page)
{
    return request_page(page, false);
}

bool ces_pages_open_agent(void)
{
    return request_page(CES_PAGE_CHAT, true);
}

bool ces_pages_open_oven(void)
{
    return !ces_oven_editing() && request_page(CES_PAGE_OVEN, true);
}

bool ces_pages_open_recipes(void)
{
    return ces_pages_open_oven() && ces_oven_agent_gallery(true);
}

bool ces_pages_open_tasks(void)
{
    return request_page(CES_PAGE_TODO, true);
}

bool ces_pages_open_weather(void)
{
    return request_page(CES_PAGE_WEATHER, true);
}

bool ces_pages_open_settings(void)
{
    /* A delayed settings call can follow a correctly transcribed weather
     * request. Only protect this turn. The gear handles manual taps directly. */
    if (s_pg.weather_voice && lv_tick_elaps(s_pg.weather_at) < WEATHER_ECHO_MS) return false;
    if (!ces_ui_can_navigate() || ces_todo_editing() || ces_oven_editing() || ces_weather_picking()) return false;
    ces_attract_activity();
    ces_settings_agent_open();
    return true;
}

int ces_pages_inspect_oven(void)
{
    if (!ces_pages_open_oven()) return -1;
    return ces_oven_inspect();
}

void ces_pages_focus_text(const char *text)
{
    if (!text || !*text) return;
    s_pg.weather_voice = false;
    if (ces_ui_can_navigate() && !ces_settings_agent_busy() && !ces_weather_picking() &&
        !ces_todo_editing() && ces_oven_voice(text, s_pg.requested == CES_PAGE_OVEN)) return;
    CES_INTENT intent = ces_intent_match(text, s_pg.requested, ces_lang_get());
    switch (intent) {
    case CES_INTENT_AGENT:    ces_pages_open_agent(); break;
    case CES_INTENT_SETTINGS: ces_pages_open_settings(); break;
    case CES_INTENT_TASKS:    ces_pages_open_tasks(); break;
    case CES_INTENT_RECIPES:  ces_pages_open_recipes(); break;
    case CES_INTENT_INSPECT:  ces_pages_inspect_oven(); break;
    case CES_INTENT_OVEN:     ces_pages_open_oven(); break;
    case CES_INTENT_CONTROLS:
        if (ces_pages_open_oven()) ces_oven_agent_gallery(false);
        break;
    case CES_INTENT_HOURLY:
    case CES_INTENT_FORECAST:
    case CES_INTENT_HISTORY:
        s_pg.weather_voice = true;
        s_pg.weather_at = lv_tick_get();
        if (ces_ui_can_navigate() && ces_settings_agent_busy()) ces_settings_agent_dismiss();
        if (ces_pages_open_weather()) {
            ces_weather_select(intent == CES_INTENT_HISTORY ? CES_HISTORY :
                               intent == CES_INTENT_FORECAST ? CES_FORECAST : CES_HOURLY);
        }
        break;
    case CES_INTENT_NONE: break;
    }
}

void ces_pages_show(CES_PAGE_E page)
{
    if ((unsigned)page >= CES_PAGE_MAX) return;
    ces_cursor_cancel();
    s_pg.requested = page;
    show_page(page);
}

static void show_page(CES_PAGE_E page)
{
    lv_obj_t *panel;
    uint32_t  dur = ces_settings_reduce_motion() ? 0 : 200;

    if ((unsigned)page >= CES_PAGE_MAX || page == s_pg.active || !s_pg.item[CES_PAGE_TODO]) {
        return;
    }

    if ((s_pg.active != CES_PAGE_CHAT) && (s_pg.panel[s_pg.active] != NULL)) {
        lv_obj_add_flag(s_pg.panel[s_pg.active], LV_OBJ_FLAG_HIDDEN);
    }
    if (s_pg.active == CES_PAGE_OVEN) {
        ces_oven_ui_reset();
    }
    if (s_pg.active == CES_PAGE_WEATHER) ces_weather_visible(false);
    if (page == CES_PAGE_CHAT) {
        if (s_pg.active == CES_PAGE_OVEN) ces_pet_return(CUE_BAKE);
        if (s_pg.active == CES_PAGE_TODO) ces_pet_return(CUE_NOTES);
        if (s_pg.active == CES_PAGE_WEATHER)
            ces_pet_return(ces_weather_precipitating() ? CUE_RAIN : CUE_BREEZE);
    }
    s_pg.active = page;
    if (page == CES_PAGE_WEATHER) ces_weather_visible(true);

    panel = s_pg.panel[page];
    if ((page != CES_PAGE_CHAT) && (panel != NULL)) {
        lv_anim_t a;

        lv_obj_remove_flag(panel, LV_OBJ_FLAG_HIDDEN);

        lv_anim_delete(panel, anim_opa_cb);
        lv_anim_delete(panel, anim_y_cb);
        lv_obj_set_style_opa(panel, LV_OPA_TRANSP, 0);
        lv_obj_set_style_translate_y(panel, 12, 0);

        lv_anim_init(&a);
        lv_anim_set_var(&a, panel);
        lv_anim_set_exec_cb(&a, anim_opa_cb);
        lv_anim_set_values(&a, LV_OPA_TRANSP, LV_OPA_COVER);
        lv_anim_set_duration(&a, dur);
        lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
        lv_anim_start(&a);

        lv_anim_init(&a);
        lv_anim_set_var(&a, panel);
        lv_anim_set_exec_cb(&a, anim_y_cb);
        lv_anim_set_values(&a, 12, 0);
        lv_anim_set_duration(&a, dur);
        lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
        lv_anim_start(&a);
    }

    menu_refresh();
}

CES_PAGE_E ces_pages_active(void)
{
    return s_pg.active;
}

void ces_pages_refresh(void)
{
    if (s_pg.item_label[CES_PAGE_TODO] == NULL) {
        return;
    }
    lv_label_set_text(s_pg.item_label[CES_PAGE_CHAT], ces_str(CES_STR_MENU_CHAT));
    lv_label_set_text(s_pg.item_label[CES_PAGE_TODO], ces_str(CES_STR_MENU_TODO));
    lv_label_set_text(s_pg.item_label[CES_PAGE_OVEN], ces_str(CES_STR_MENU_OVEN));
    lv_label_set_text(s_pg.item_label[CES_PAGE_WEATHER], ces_str(CES_STR_MENU_WEATHER));
    menu_refresh();
    ces_todo_ui_refresh();
    ces_oven_ui_refresh();
    ces_weather_refresh();
}

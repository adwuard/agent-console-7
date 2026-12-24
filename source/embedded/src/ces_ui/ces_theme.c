/**
 * @file ces_theme.c
 * @brief Design tokens for the CES demo UI: colour, type, layout.
 */

#include "ces_theme.h"
#include "tal_api.h"

/***********************************************************
***********************variable define*********************
***********************************************************/
static const CES_FONTS_T s_fonts = {
    .sans_16   = &lv_font_manrope_16,
    .sans_20   = &lv_font_manrope_20,
    .sans_24   = &lv_font_manrope_24,
    .serif_30  = &lv_font_lora_30,
    .serif_42  = &lv_font_lora_42,
};

const CES_FONTS_T *const ces_fonts = &s_fonts;

#define THEME_KEY "ces_theme_v1"

static const uint32_t palette[CES_THEME_COUNT][CES_COLOR_COUNT] = {
    /* canvas, surface, card, line | primary, secondary, hint | action, text, on action | orb, mic, pressed */
    [CES_THEME_EMBER] = {
        0x080400, 0x30251F, 0x201915, 0x665044, 0xFFF9F4, 0xEADDD1, 0xCAB9AE,
        0xFF652C, 0xFF9962, 0x210A00, 0xFF994F, 0xE62F2A, 0xAD211E
    },
    [CES_THEME_IVORY] = {
        0xF6F3EB, 0xE9E3D7, 0xFFFEFB, 0xB9AE9F, 0x211C19, 0x453C35, 0x5E554E,
        0xAD421A, 0x872F0F, 0xFFFFFF, 0xB7552D, 0xDB2925, 0xA21D1B
    },
    [CES_THEME_OCEAN] = {
        0x06131F, 0x183347, 0x102638, 0x426078, 0xF4FCFF, 0xD2E7F4, 0xB3CBDB,
        0x46E2CB, 0x86F6E8, 0x002420, 0x62CFF5, 0xE62F2A, 0xAD211E
    }
};

static CES_THEME_E current;
static lv_style_t bg[CES_COLOR_COUNT], text[CES_COLOR_COUNT], border[CES_COLOR_COUNT];

lv_color_t ces_theme_color(uint32_t key)
{
    /* The attract screen uses fixed RGB artwork colours. */
    return lv_color_hex(key < CES_COLOR_COUNT ? palette[current][key] : key);
}

CES_THEME_E ces_theme_get(void)
{
    return current;
}

void ces_bind_bg(lv_obj_t *obj, CES_COLOR_E role, lv_style_selector_t selector)
{
    lv_obj_add_style(obj, &bg[role], selector);
}

void ces_bind_text(lv_obj_t *obj, CES_COLOR_E role, lv_style_selector_t selector)
{
    lv_obj_add_style(obj, &text[role], selector);
}

void ces_bind_border(lv_obj_t *obj, CES_COLOR_E role, lv_style_selector_t selector)
{
    lv_obj_add_style(obj, &border[role], selector);
}

static void apply_palette(void)
{
    for (int i = 0; i < CES_COLOR_COUNT; i++) {
        lv_style_set_bg_color(&bg[i], CES_C(i));
        lv_style_set_text_color(&text[i], CES_C(i));
        lv_style_set_border_color(&border[i], CES_C(i));
    }
}

bool ces_theme_select(CES_THEME_E theme)
{
    uint8_t id = (uint8_t)theme;
    if ((unsigned)theme >= CES_THEME_COUNT) return false;
    if (current == theme) return true;
    if (tal_kv_set(THEME_KEY, &id, sizeof(id)) != OPRT_OK) return false;
    current = theme;
    apply_palette();
    lv_obj_report_style_change(NULL);
    lv_obj_invalidate(lv_screen_active());
    return true;
}

void ces_theme_init(void)
{
    uint8_t *val = NULL;
    size_t len = 0;
    if (tal_kv_get(THEME_KEY, &val, &len) == OPRT_OK && val && len == 1 && *val < CES_THEME_COUNT) {
        current = (CES_THEME_E)*val;
    }
    if (val) tal_kv_free(val);

    for (int i = 0; i < CES_COLOR_COUNT; i++) {
        lv_style_init(&bg[i]);
        lv_style_init(&text[i]);
        lv_style_init(&border[i]);
    }
    apply_palette();
    lv_obj_t *screen = lv_screen_active();
    ces_bind_bg(screen, CES_COLOR_BG, 0);
    ces_bind_text(screen, CES_COLOR_INK, 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    lv_obj_set_style_text_font(screen, ces_fonts->sans_20, 0);
}

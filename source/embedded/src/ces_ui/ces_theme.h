/**
 * @file ces_theme.h
 * @brief Design tokens for the CES demo UI: colour, type, layout.
 */
#ifndef __CES_THEME_H__
#define __CES_THEME_H__

#include "lvgl.h"
#include "ces_fonts.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************
************************colour tokens**********************
***********************************************************/
typedef enum {
    CES_THEME_EMBER, CES_THEME_IVORY, CES_THEME_OCEAN, CES_THEME_COUNT
} CES_THEME_E;

typedef enum {
    CES_COLOR_BG, CES_COLOR_SURFACE, CES_COLOR_CARD, CES_COLOR_LINE,
    CES_COLOR_INK, CES_COLOR_INK_SOFT, CES_COLOR_INK_FAINT,
    CES_COLOR_ACCENT, CES_COLOR_ACCENT_DEEP, CES_COLOR_ON_ACCENT,
    CES_COLOR_ORB_IDLE, CES_COLOR_RED, CES_COLOR_RED_DEEP,
    CES_COLOR_COUNT
} CES_COLOR_E;

#define CES_C(key) ces_theme_color(key)
lv_color_t ces_theme_color(uint32_t key);
CES_THEME_E ces_theme_get(void);
bool ces_theme_select(CES_THEME_E theme);

/* Bind permanent colours once on creation. State-dependent colours use CES_C at refresh. */
void ces_bind_bg(lv_obj_t *obj, CES_COLOR_E role, lv_style_selector_t selector);
void ces_bind_text(lv_obj_t *obj, CES_COLOR_E role, lv_style_selector_t selector);
void ces_bind_border(lv_obj_t *obj, CES_COLOR_E role, lv_style_selector_t selector);

/***********************************************************
*************************type scale************************
***********************************************************/
typedef struct {
    const lv_font_t *sans_16;
    const lv_font_t *sans_20;
    const lv_font_t *sans_24;
    const lv_font_t *serif_30;
    const lv_font_t *serif_42;
} CES_FONTS_T;

/* CJK fallbacks are chained inside the generated font files. */
extern const CES_FONTS_T *const ces_fonts;

/***********************************************************
*************************layout****************************
***********************************************************/
#define CES_SCREEN_W 1024
#define CES_SCREEN_H 600

#define CES_PAD_X 64

#define CES_ORB_CX   512
#define CES_ORB_CY   236
#define CES_ORB_R    136

/* PTT / wake microphone, tucked into the bottom-right corner of the screen. */
#define CES_PTT_CX   976
#define CES_PTT_CY   554
#define CES_PTT_D    72
#define CES_PTT_STRIP_X 612

#define CES_STATUS_Y 396
#define CES_USER_Y   432
#define CES_REPLY_X  96
#define CES_REPLY_Y  476
#define CES_REPLY_H  72
#define CES_HINT_Y   566

/***********************************************************
**********************style helpers************************
***********************************************************/
void ces_theme_init(void);

#ifdef __cplusplus
}
#endif

#endif /* __CES_THEME_H__ */

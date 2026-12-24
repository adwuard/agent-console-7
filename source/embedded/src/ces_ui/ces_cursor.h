/** Agent gestures. Call on the LVGL thread or under the display lock.
 * Only presentation is queued. Never post an input event or repeat a model write. */
#pragma once
#include "lvgl.h"

typedef void (*CES_CURSOR_CB)(int value);
typedef lv_obj_t *(*CES_CURSOR_FIND)(int value);

void ces_cursor_init(void (*on_interrupt)(void));
bool ces_cursor_busy(void);
void ces_cursor_cancel(void);

/* Use permanent widgets, or resolve a rebuilt row at the start of the gesture. */
void ces_cursor_tap(lv_obj_t *target, CES_CURSOR_CB clicked, int value);
void ces_cursor_find(CES_CURSOR_FIND find, CES_CURSOR_CB clicked, int value);
void ces_cursor_wait_while(bool (*busy)(void));
void ces_cursor_drag(lv_obj_t *slider, CES_CURSOR_CB preview, int value);
/* Render a copy of the accepted result in sequence, even if more calls arrive. */
void ces_cursor_render(void (*render)(const void *), const void *state, size_t size);

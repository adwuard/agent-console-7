/**
 * @file ces_attract.h
 * @brief Attract-mode marketing screen shown when the demo sits idle.
 */
#ifndef __CES_ATTRACT_H__
#define __CES_ATTRACT_H__

#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Builds the hidden marketing overlay and starts the idle watcher.
 * Call once after the main view exists. The orb stays on the chat page
 * and is hidden while the opaque screensaver covers it.
 */
void ces_attract_init(lv_obj_t *orb);

void ces_attract_activity(void);
bool ces_attract_visible(void);

/* Idle seconds before the screen appears after activity (15..60, 0 = off). Persisted. */
void ces_attract_set_idle_sec(int sec);

int ces_attract_get_idle_sec(void);

#ifdef __cplusplus
}
#endif

#endif /* __CES_ATTRACT_H__ */

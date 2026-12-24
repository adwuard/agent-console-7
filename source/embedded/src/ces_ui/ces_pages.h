/**
 * @file ces_pages.h
 * @brief Top menu pages for chat, tasks, oven and weather.
 *
 * Touch switches immediately. Agent requests queue a tap and return whether
 * navigation was accepted, while ces_pages_active() reports the visible page.
 */
#ifndef __CES_PAGES_H__
#define __CES_PAGES_H__

#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    CES_PAGE_CHAT = 0, /* the existing personal-agent conversation */
    CES_PAGE_TODO,
    CES_PAGE_OVEN,
    CES_PAGE_WEATHER,
    CES_PAGE_MAX
} CES_PAGE_E;

void ces_pages_init(lv_obj_t *parent);

/* Called under the display lock. Never interrupt an editor or running oven. */
bool ces_pages_focus(CES_PAGE_E page);

/* Explicit actions may switch tabs, but never interrupt an editor. */
bool ces_pages_open_agent(void);
bool ces_pages_open_oven(void);
bool ces_pages_open_recipes(void);
bool ces_pages_open_tasks(void);
bool ces_pages_open_weather(void);
bool ces_pages_open_settings(void);

void ces_pages_focus_text(const char *text);

/* Open the simulated camera and return its clip index, or -1 if busy. */
int ces_pages_inspect_oven(void);

void ces_pages_show(CES_PAGE_E page);

CES_PAGE_E ces_pages_active(void);

void ces_pages_refresh(void);

#ifdef __cplusplus
}
#endif

#endif /* __CES_PAGES_H__ */

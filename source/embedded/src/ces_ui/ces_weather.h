#pragma once
#include "lvgl.h"

typedef enum { CES_HOURLY, CES_FORECAST, CES_HISTORY } CES_WEATHER_VIEW;

/* LVGL only. */
void ces_weather_create(lv_obj_t *panel);
void ces_weather_connected(void);
void ces_weather_refresh(void);
void ces_weather_visible(bool visible);
void ces_weather_select(CES_WEATHER_VIEW view);
void ces_weather_agent_cancel(void);
bool ces_weather_picking(void);
bool ces_weather_precipitating(void);

/* Called from the MCP callback, without the display lock. Caller takes ownership. */
struct cJSON *ces_weather_report(CES_WEATHER_VIEW view);

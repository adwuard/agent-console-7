#pragma once
#include "lvgl.h"
typedef enum { WX_UNKNOWN, WX_CLEAR, WX_FAIR, WX_PARTLY, WX_CLOUD, WX_FOG,
               WX_RAIN, WX_SLEET, WX_SNOW, WX_STORM } SKY;
void weather_draw_sky(lv_layer_t *layer, int cx, int cy, SKY sky, bool night, bool small, float seconds);

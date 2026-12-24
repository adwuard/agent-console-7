/** Articulated mascot. All offsets are relative to the actual contact point. */
#pragma once
#include "lvgl.h"

#define CES_DUCK_PAD 120

typedef enum {
    DUCK_HIDDEN, DUCK_FLY, DUCK_LIFT, DUCK_SWING, DUCK_IMPACT,
    DUCK_DRAG, DUCK_BOUNCE, DUCK_WAIT, DUCK_REST, DUCK_FADE
} CES_DUCK_PHASE;

typedef struct {
    int side;    /* 1 = duck to the right of the target, -1 = left */
    int above;   /* -1 for the top row, reach up from below */
} CES_DUCK_SIDE;

typedef struct {
    CES_DUCK_SIDE from, to;
    CES_DUCK_PHASE phase;
    int opacity, progress;
} CES_DUCK_POSE;

void ces_duck_draw(lv_layer_t *layer, lv_point_t contact, const CES_DUCK_POSE *pose);

#pragma once
#include "lvgl.h"
#include <stdbool.h>
#include <stdint.h>

#define CES_CAMERA_CLIPS 2
#define CES_CAMERA_W 576
#define CES_CAMERA_H 324

/* Clip data and snapshots are immutable for the life of the application. */
typedef struct {
    const uint8_t *data;
    uint32_t size;
} CES_JPEG_T;

void ces_camera_init(lv_obj_t *image);
bool ces_camera_play(unsigned clip);
void ces_camera_stop(void);
bool ces_camera_playing(void);
CES_JPEG_T ces_camera_snapshot(unsigned clip);

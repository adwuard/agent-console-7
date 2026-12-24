/**
 * @file ces_attract_stage.h
 * @brief Layered hardware artwork on the idle screen.
 */
#ifndef CES_ATTRACT_STAGE_H
#define CES_ATTRACT_STAGE_H

#include "lvgl.h"

#define CES_STAGE_BG 0x080400

void ces_attract_stage_create(lv_obj_t *parent);
void ces_attract_stage_start(bool reduced_motion);
void ces_attract_stage_stop(void);

#endif

#pragma once
#include "ces_orb.h"
#include "ces_pet_motion.h"

/* Both modes share the same transcript, microphone and speaker. All calls
 * run under the LVGL display lock. The inactive scene is hidden. */
void ces_pet_create(lv_obj_t *parent, lv_obj_t *orb_scene);
bool ces_pet_enabled(void);
bool ces_pet_enable(bool enabled);
void ces_pet_refresh(void);
void ces_pet_emotion(const char *name);
void ces_pet_return(CES_PET_CUE story);
void ces_pet_tick(bool visible, CES_ORB_STATE_E voice, float energy);

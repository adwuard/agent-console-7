#pragma once
#include <stdint.h>
#include "lvgl.h"

/* Audio thread: return the PCM peak for the orb and collect energy for the meter. */
uint32_t ces_voice_mic_frame(const int16_t *pcm, uint32_t count);

/* Single display, LVGL thread only. The caption is the existing typewriter. */
lv_obj_t *ces_voice_create(lv_obj_t *parent, lv_obj_t *caption);
void ces_voice_begin_input(void);
void ces_voice_reply(const char *chunk);
void ces_voice_tick(bool listening, bool speaking, bool chat, bool allow_overlay);

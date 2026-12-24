#pragma once
#include <stdint.h>

/* Player thread. The Pi speaker consumes mono signed 16-bit PCM at 16 kHz.
 * Only timing and energy cross over to LVGL. Returns the peak for the orb. */
uint32_t ces_speech_pcm(const int16_t *pcm, uint32_t samples, uint32_t now_ms);
void ces_speech_reset(void);

/* UI thread. Estimated current playback energy in [0, 1]. */
float ces_speech_energy(uint32_t now_ms);

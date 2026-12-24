#pragma once
#include <stdbool.h>

/* The SDK fills missing optional numeric properties with CES_OVEN_UNSET.
 * Called with the display lock held. */
const char *ces_oven_control(const char *action, int temperature, int hours, int minutes, int seconds);

bool ces_oven_voice(const char *text, bool oven_page);
bool ces_oven_voice_echo(int temp, int seconds, bool start);

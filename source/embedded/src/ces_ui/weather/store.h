#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "cJSON.h"

#define WEATHER_PLACES 12
extern const char *const ces_places[WEATHER_PLACES];

void weather_request(int place, bool force);
/* Caller owns the returned copy. NULL if there has been no change. */
cJSON *weather_snapshot(unsigned *revision);
int weather_place(void);

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include "ces_i18n.h"
#include "ces_pages.h"
#include "ces_weather.h"

/* Transcripts may request a view, never an oven or task mutation. */
typedef enum {
    CES_INTENT_NONE,
    CES_INTENT_AGENT,
    CES_INTENT_SETTINGS,
    CES_INTENT_TASKS,
    CES_INTENT_OVEN,
    CES_INTENT_CONTROLS,
    CES_INTENT_RECIPES,
    CES_INTENT_INSPECT,
    CES_INTENT_HOURLY,
    CES_INTENT_FORECAST,
    CES_INTENT_HISTORY
} CES_INTENT;

CES_INTENT ces_intent_match(const char *text, CES_PAGE_E page, CES_LANG_E language);

/* Tool arguments use whole keys, never partial transcript matches. */
bool ces_intent_key(const char *input, char *out, size_t size);
const char *ces_intent_task_action(const char *input);
bool ces_intent_period(const char *input, CES_WEATHER_VIEW *view);

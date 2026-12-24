/** Shared countdown and settings for the touch UI and MCP. No heating hardware. */
#include "ces_oven.h"
#include "ces_ui.h"
#include "tal_api.h"
#include <stdint.h>

#define KV_OVEN "ces_oven_v1"

static CES_OVEN_STATE_T s_oven = {.temp = 180, .seconds = 900, .recipe = -1};
static uint32_t s_tick;
static bool s_loaded;

static void load_settings(void)
{
    if (s_loaded) {
        return;
    }
    s_loaded = true;
    uint8_t *val = NULL;
    size_t len = 0;
    if (tal_kv_get(KV_OVEN, &val, &len) == OPRT_OK && val && (len == 2 || len == 4)) {
        /* Old versions stored a pair of bytes (temperature, minutes). */
        int seconds = len == 2 ? val[1] * 60 : val[1] | (val[2] << 8);
        if (val[0] >= CES_OVEN_MIN_C && val[0] <= CES_OVEN_MAX_C &&
            seconds <= CES_OVEN_MAX_S && (seconds > 0 || len == 4)) {
            s_oven.temp = val[0];
            s_oven.seconds = seconds;
            if (len == 4 && val[3] > 0 && val[3] <= CES_RECIPE_COUNT) {
                s_oven.recipe = val[3] - 1;
            }
        }
    }
    if (val) {
        tal_kv_free(val);
    }
}

CES_OVEN_STATE_T ces_oven_query(void)
{
    load_settings();
    if (s_oven.on) {
        /* Also synchronize just before any command. Keep sub-second carry
         * through delayed frames, temperature changes and quick additions. */
        uint32_t elapsed = (lv_tick_get() - s_tick) / 1000U;
        s_tick += elapsed * 1000U;
        s_oven.remaining -= (int)elapsed;
        if (s_oven.remaining <= 0) {
            s_oven.remaining = 0;
            s_oven.on = false;
            s_oven.done = true;
            ces_ui_toast(ces_str(CES_STR_OVEN_DONE));
        }
    }
    return s_oven;
}

static const char *commit(CES_OVEN_STATE_T next, bool restart)
{
    if (next.seconds != s_oven.seconds || next.temp != s_oven.temp || next.recipe != s_oven.recipe) {
        /* Commit as a single record. Never persist power or elapsed time. */
        uint8_t config[] = {(uint8_t)next.temp, (uint8_t)next.seconds,
                            (uint8_t)(next.seconds >> 8), (uint8_t)(next.recipe + 1)};
        if (tal_kv_set(KV_OVEN, config, sizeof(config)) != OPRT_OK) {
            return "cannot_save";
        }
    }
    next.done = false;
    if (restart) {
        s_tick = lv_tick_get();
        next.on = true;
        next.remaining = next.total = next.seconds;
    }
    s_oven = next;
    return NULL;
}

const char *ces_oven_configure(int temp, int seconds, bool start)
{
    CES_OVEN_STATE_T next = ces_oven_query();
    if (temp != CES_OVEN_UNSET && (temp < CES_OVEN_MIN_C || temp > CES_OVEN_MAX_C))
        return "invalid_temperature";
    if (seconds != CES_OVEN_UNSET && (seconds < 0 || seconds > CES_OVEN_MAX_S))
        return "invalid_duration";
    if (temp == CES_OVEN_UNSET && seconds == CES_OVEN_UNSET && !start)
        return "missing_settings";

    /* A repeated start is safe even after time has passed. Use an explicit
     * set while running to change the current job. */
    if (start && next.on) {
        if ((temp != CES_OVEN_UNSET && temp != next.temp) ||
            (seconds != CES_OVEN_UNSET && seconds != next.seconds)) return "oven_running";
        return NULL;
    }
    if (temp != CES_OVEN_UNSET) next.temp = temp;
    if (seconds != CES_OVEN_UNSET) next.seconds = seconds;
    if (start && !next.seconds) return "set_timer_first";
    if (!next.seconds) {
        next.on = false;
        next.remaining = 0;
    }
    return commit(next, start || (next.on && seconds != CES_OVEN_UNSET));
}

const char *ces_oven_apply(CES_OVEN_ACTION_E action, int value)
{
    CES_OVEN_STATE_T next = ces_oven_query();
    bool restart = false;
    switch (action) {
    case CES_OVEN_START:
        return ces_oven_configure(CES_OVEN_UNSET, CES_OVEN_UNSET, true);
    case CES_OVEN_STOP:
        next.on = false;
        next.remaining = 0;
        break;
    case CES_OVEN_TEMP:
        if (value == CES_OVEN_UNSET) return "invalid_temperature";
        return ces_oven_configure(value, CES_OVEN_UNSET, false);
    case CES_OVEN_TIMER:
        if (value == CES_OVEN_UNSET) return "invalid_duration";
        return ces_oven_configure(CES_OVEN_UNSET, value, false);
    case CES_OVEN_ADD:
        if (value <= 0 || value > CES_OVEN_MAX_S - (next.on ? next.remaining : next.seconds)) {
            return "timer_limit";
        }
        if (next.on) {
            next.remaining += value;
            next.total += value;
        } else {
            next.seconds += value;
        }
        break;
    case CES_OVEN_PREVIEW:
    case CES_OVEN_RUN:
        if (value < 0 || value >= CES_RECIPE_COUNT) {
            return "unknown_recipe";
        }
        if (next.on) {
            /* A retried run must not reset or replace the current countdown. */
            return action == CES_OVEN_RUN && value == next.recipe ? NULL : "oven_running";
        }
        next.recipe = value;
        next.temp = ces_recipes[value].temp;
        next.seconds = ces_recipes[value].seconds;
        restart = action == CES_OVEN_RUN;
        break;
    default:
        return "unknown_action";
    }

    return commit(next, restart);
}

const char *ces_oven_command(CES_OVEN_ACTION_E action, int value)
{
    const char *error = ces_oven_apply(action, value);
    if (!error) ces_oven_ui_update();
    return error;
}

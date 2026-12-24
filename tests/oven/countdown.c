/* From the project root, run the command in tests/oven/run.sh. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "ces_oven.h"
#include "ces_ui.h"
#include "tal_api.h"

const lv_image_dsc_t ces_art_recipe_bake, ces_art_recipe_roast, ces_art_recipe_broil;
const lv_image_dsc_t ces_art_recipe_pizza, ces_art_recipe_grill, ces_art_recipe_reheat;
const lv_image_dsc_t ces_art_recipe_warm, ces_art_recipe_cookies;
const lv_image_dsc_t ces_art_recipe_salmon, ces_art_recipe_potato, ces_art_recipe_veggies;
const lv_image_dsc_t ces_art_recipe_croissant, ces_art_recipe_wings, ces_art_recipe_brownie;
const lv_image_dsc_t ces_art_recipe_mushroom, ces_art_recipe_apple;
static uint32_t tick;
static int notices;
static int writes;
static int fail;
static uint8_t record[4] = {170, 14};
static size_t size = 2;

uint32_t lv_tick_get(void) { return tick; }
void ces_oven_ui_update(void) {}
void ces_ui_toast(const char *text) { assert(text); ++notices; }
int tal_kv_get(const char *key, uint8_t **buf, size_t *len)
{
    assert(!strcmp(key, "ces_oven_v1"));
    *buf = malloc(size);
    memcpy(*buf, record, size);
    *len = size;
    return 0;
}
int tal_kv_set(const char *key, const void *buf, size_t len)
{
    assert(!strcmp(key, "ces_oven_v1") && len == sizeof(record));
    if (fail) return -1;
    memcpy(record, buf, len);
    size = len;
    ++writes;
    return 0;
}

int main(int argc, char **argv)
{
    if (argc == 2 && !strcmp(argv[1], "restore")) {
        uint8_t saved[] = {220, 0x93, 3, 4};
        memcpy(record, saved, sizeof(saved));
        size = 4;
        CES_OVEN_STATE_T state = ces_oven_query();
        assert(state.temp == 220 && state.seconds == 915 && state.recipe == 3);
        assert(!state.on && !state.remaining && !state.done);
        puts("OK restore, no automatic start");
        return 0;
    }
    assert(ces_oven_query().temp == 170 && ces_oven_query().seconds == 840);
    assert(!ces_oven_query().on && !writes);
    for (int i = 0; i < CES_RECIPE_COUNT; i++) {
        assert(ces_recipe_find(ces_recipes[i].id) == i);
        assert(!ces_oven_command(CES_OVEN_PREVIEW, i));
        assert(!ces_oven_query().on && ces_oven_query().seconds == ces_recipes[i].seconds);
    }
    assert(ces_oven_command(CES_OVEN_RUN, ces_recipe_find("invalid")));
    assert(ces_oven_command(CES_OVEN_TEMP, 251));
    fail = 1;
    assert(ces_oven_command(CES_OVEN_RUN, 3));
    assert(!ces_oven_query().on && ces_oven_query().recipe == CES_RECIPE_COUNT - 1);
    fail = 0;
    tick = UINT32_MAX - 550;
    int pizza = ces_recipe_find("PIZZA");
    assert(!ces_oven_command(CES_OVEN_RUN, pizza));
    assert(ces_oven_query().temp == 220 && ces_oven_query().remaining == 900);
    tick += 11990;
    assert(!ces_oven_command(CES_OVEN_TEMP, 205));
    assert(ces_oven_query().remaining == 889);
    int before = writes;
    assert(!ces_oven_command(CES_OVEN_ADD, 30));
    assert(!ces_oven_command(CES_OVEN_RUN, pizza));
    assert(!ces_oven_command(CES_OVEN_START, 0));
    assert(ces_oven_command(CES_OVEN_PREVIEW, 1));
    assert(ces_oven_command(CES_OVEN_RUN, 1));
    tick += 10;
    assert(ces_oven_query().remaining == 918 && ces_oven_query().total == 930);
    assert(ces_oven_query().seconds == 900 && before == writes);
    assert(ces_oven_command(CES_OVEN_ADD, CES_OVEN_MAX_S));
    assert(!ces_oven_command(CES_OVEN_TIMER, 3));
    tick += 3000;
    assert(ces_oven_query().done && !ces_oven_query().on && notices == 1);
    assert(!ces_oven_command(CES_OVEN_ADD, 300));
    assert(!ces_oven_query().on && ces_oven_query().seconds == 303);
    assert(!ces_oven_command(CES_OVEN_START, 0));
    assert(!ces_oven_command(CES_OVEN_TIMER, 0));
    assert(!ces_oven_query().on && ces_oven_command(CES_OVEN_START, 0));
    assert(!ces_oven_command(CES_OVEN_TIMER, CES_OVEN_MAX_S));
    assert(ces_oven_command(CES_OVEN_ADD, 1));
    assert(!ces_oven_command(CES_OVEN_START, 0));
    tick += 11 * 3600 * 1000;
    assert(ces_oven_query().remaining == 3600);
    assert(!ces_oven_configure(CES_OVEN_UNSET, CES_OVEN_MAX_S, true));
    assert(ces_oven_query().remaining == 3600);  /* Retried start */
    tick += 3600 * 1000;
    assert(ces_oven_query().done && !ces_oven_query().on && notices == 2);

    before = writes;
    assert(ces_oven_configure(195, 0, true));
    assert(ces_oven_configure(195, CES_OVEN_MAX_S + 1, true));
    assert(ces_oven_configure(251, 7200, true));
    assert(!ces_oven_query().on && ces_oven_query().seconds == CES_OVEN_MAX_S && before == writes);
    fail = 1;
    assert(ces_oven_configure(195, 7200, true));
    assert(ces_oven_query().temp == 205 && !ces_oven_query().on && before == writes);
    fail = 0;
    assert(!ces_oven_configure(195, 7200, true));
    assert(ces_oven_query().remaining == 7200 && ces_oven_query().temp == 195 && writes == before + 1);
    tick += 45000;
    assert(!ces_oven_configure(195, 7200, true));
    assert(ces_oven_configure(200, 600, true));
    assert(ces_oven_query().remaining == 7155 && ces_oven_query().temp == 195);
    fail = 1;
    assert(!ces_oven_command(CES_OVEN_STOP, 0));
    assert(!ces_oven_query().on && !ces_oven_query().remaining);
    puts("OK migration, presets, storage errors, tick wrap, add, stop, expiry, 12h limit, atomic settings, retries");
    return 0;
}

/** Local simulated oven. All operations run on the LVGL thread or under its lock. */
#ifndef CES_OVEN_H
#define CES_OVEN_H

#include <stdbool.h>
#include "lvgl.h"
#include "ces_i18n.h"

#define CES_OVEN_MIN_C 50
#define CES_OVEN_MAX_C 250
#define CES_OVEN_MAX_S (12 * 3600)
#define CES_OVEN_UNSET (-1)
#define CES_RECIPE_COUNT 16

typedef struct {
    const char *id;
    CES_STR_ID_E title;
    int temp;
    int seconds;
    const char *description;
    const lv_image_dsc_t *photo;
} CES_RECIPE_T;

extern const CES_RECIPE_T ces_recipes[CES_RECIPE_COUNT];
int ces_recipe_find(const char *id);

typedef struct {
    int temp;
    int seconds;       /* Configured duration for the next start */
    int remaining;
    int total;         /* Includes extensions to this run only */
    int recipe;        /* -1 for manual */
    bool on;
    bool done;
} CES_OVEN_STATE_T;

typedef enum {
    CES_OVEN_START,
    CES_OVEN_STOP,
    CES_OVEN_TEMP,
    CES_OVEN_TIMER,
    CES_OVEN_ADD,
    CES_OVEN_PREVIEW,
    CES_OVEN_RUN
} CES_OVEN_ACTION_E;

CES_OVEN_STATE_T ces_oven_query(void);
/* Value is degrees C, seconds or a recipe index. NULL means success. */
const char *ces_oven_command(CES_OVEN_ACTION_E action, int value);

/* Compound manual settings are validated and saved together. Pass
 * CES_OVEN_UNSET for either field to preserve its current value. */
const char *ces_oven_configure(int temp, int seconds, bool start);
const char *ces_oven_agent_configure(int temp, int seconds, bool start);

/* Apply immediately for MCP replies, present the accepted change on the cursor timeline. */
const char *ces_oven_apply(CES_OVEN_ACTION_E action, int value);
const char *ces_oven_agent_command(CES_OVEN_ACTION_E action, int value);
bool ces_oven_agent_gallery(bool show);
void ces_oven_agent_enter(void);
void ces_oven_agent_cancel(void);

void ces_oven_ui_create(lv_obj_t *parent);
void ces_oven_ui_refresh(void);
void ces_oven_ui_update(void);
void ces_oven_ui_reset(void);
bool ces_oven_editing(void);
bool ces_oven_gallery(bool show);
bool ces_oven_show_camera(unsigned clip);
int ces_oven_inspect(void);

#endif

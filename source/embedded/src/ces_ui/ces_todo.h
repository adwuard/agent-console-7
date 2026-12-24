/**
 * @file ces_todo.h
 * @brief AI TODOs page: local task list with add/edit/toggle/remove.
 *
 * UI and MCP share the list. Callers outside LVGL must hold the display lock.
 */
#ifndef __CES_TODO_H__
#define __CES_TODO_H__

#include <stdbool.h>

#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

int ces_todo_add(const char *text); /* new index, -1 when full or empty */

bool ces_todo_set_text(int idx, const char *text);

bool ces_todo_toggle(int idx);

bool ces_todo_remove(int idx);

bool ces_todo_editing(void);

int ces_todo_count(void);

/* Session IDs stay attached to a task when other rows move or disappear. */
int ces_todo_id(int idx);

const char *ces_todo_text(int idx, bool *done);

const char *ces_todo_agent_action(const char *action, int id, const char *text);
void ces_todo_agent_cancel(void);

void ces_todo_ui_create(lv_obj_t *parent);

void ces_todo_ui_refresh(void);

#ifdef __cplusplus
}
#endif

#endif /* __CES_TODO_H__ */

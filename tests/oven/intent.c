#include "ces_intent.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>

int main(void)
{
    static const struct {
        const char *text;
        CES_INTENT expected;
    } cases[] = {
        {"帮我看看食谱", CES_INTENT_RECIPES},
        {"给我瞅瞅菜 譜！", CES_INTENT_RECIPES},
        {"烤箱都能烤些什么", CES_INTENT_RECIPES},
        {"show   me the RecipeS", CES_INTENT_RECIPES},
        {"不要看天气，帮我打开菜谱", CES_INTENT_RECIPES},
        {"看看有什么备忘录", CES_INTENT_TASKS},
        {"我的ＴＯ－ＤＯ呢？", CES_INTENT_TASKS},
        {"看一下 To Do", CES_INTENT_TASKS},
        {"待 辦 清 單", CES_INTENT_TASKS},
        {"今天还有啥要做", CES_INTENT_TASKS},
        {"What’s left to do?", CES_INTENT_TASKS},
        {"烤箱里头放了啥？", CES_INTENT_INSPECT},
        {"帮我看“烤箱里面有什么”", CES_INTENT_INSPECT},
        {"看看烤箱里的食物", CES_INTENT_INSPECT},
        {"现在烤箱在烤什么", CES_INTENT_INSPECT},
        {"WHAT’S IN MY OVEN?", CES_INTENT_INSPECT},
        {"¿Qué hay dentro del horno?", CES_INTENT_INSPECT},
        {"オーブンの中を見せて", CES_INTENT_INSPECT},
        {"烤箱里面还有多少度", CES_INTENT_OVEN},
        {"烤箱里面有什么功能", CES_INTENT_OVEN},
        {"切换到烤箱", CES_INTENT_OVEN},
        {"回到主助手", CES_INTENT_AGENT},
        {"打开烤箱控制页", CES_INTENT_CONTROLS},
        {"打开天气", CES_INTENT_HOURLY},
        {"帮我打开天 气页面。", CES_INTENT_HOURLY},
        {"打开设置", CES_INTENT_SETTINGS},
        {"open device settings", CES_INTENT_SETTINGS},
        {"不要打开设置，打开天气", CES_INTENT_HOURLY},
        {"不要打开天气，打开设置", CES_INTENT_SETTINGS},
        {"提醒我打开设置", CES_INTENT_NONE},
        {"不要打开设置", CES_INTENT_NONE},
        {"明天要带伞吗", CES_INTENT_FORECAST},
        {"昨天的气温", CES_INTENT_HISTORY},
        {"what is the weather today", CES_INTENT_HOURLY},
        {"提醒我明天打开食谱", CES_INTENT_NONE},
        {"帮我加一条备忘录，看看烤箱里面有什么", CES_INTENT_NONE},
        {"在待办中添加明天查看天气", CES_INTENT_NONE},
        {"别打开烤箱摄像头", CES_INTENT_NONE},
        {"不用看食谱了", CES_INTENT_NONE},
        {"不要查天气", CES_INTENT_NONE},
        {"don’t open recipes", CES_INTENT_NONE},
        {"don't start the oven", CES_INTENT_NONE},
        {"天气还是备忘录", CES_INTENT_NONE},
        {"show recipes or tasks", CES_INTENT_NONE},
        {"woven cloth", CES_INTENT_NONE},
        {"tomorrow", CES_INTENT_NONE},
        {"里面有什么", CES_INTENT_NONE},
        {"明天呢", CES_INTENT_NONE},
        {NULL, CES_INTENT_NONE}
    };
    for (size_t i = 0; i < sizeof(cases)/sizeof(cases[0]); ++i) {
        CES_INTENT got = ces_intent_match(cases[i].text, CES_PAGE_CHAT, CES_LANG_ZH);
        if (got != cases[i].expected) fprintf(stderr, "%zu: expected %d got %d\n", i, cases[i].expected, got);
        assert(got == cases[i].expected);
    }
    assert(ces_intent_match("里面有什么", CES_PAGE_OVEN, CES_LANG_ZH) == CES_INTENT_INSPECT);
    assert(ces_intent_match("那明天呢", CES_PAGE_WEATHER, CES_LANG_ZH) == CES_INTENT_FORECAST);
    assert(ces_intent_match("todo bien", CES_PAGE_CHAT, CES_LANG_ES) == CES_INTENT_NONE);
    assert(ces_intent_match("todo", CES_PAGE_CHAT, CES_LANG_ES) == CES_INTENT_NONE);
    char long_input[1024];
    memset(long_input, 'X', sizeof(long_input));
    memcpy(long_input, "recipes ", 8);
    long_input[1023] = 0;
    assert(ces_intent_match(long_input, CES_PAGE_CHAT, CES_LANG_EN) == CES_INTENT_NONE);
    assert(!ces_intent_task_action(long_input));
    assert(!ces_intent_task_action("remove all"));
    assert(!ces_intent_task_action("don't delete"));
    assert(!strcmp(ces_intent_task_action("  Mark_DONE "), "complete"));
    assert(!strcmp(ces_intent_task_action("查看"), "list"));
    assert(!strcmp(ces_intent_task_action("删除"), "remove"));
    assert(!strcmp(ces_intent_task_action(" UPDATE "), "edit"));
    CES_WEATHER_VIEW view;
    assert(ces_intent_period(" tomorrow ", &view) && view == CES_FORECAST);
    assert(ces_intent_period("昨天", &view) && view == CES_HISTORY);
    assert(!ces_intent_period("unknown", &view) && view == CES_HISTORY);
    puts("OK navigation, corrections, multilingual aliases, negative and ambiguous requests");
}

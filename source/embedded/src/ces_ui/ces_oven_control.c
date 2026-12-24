#include "ces_oven_control.h"
#include "ces_intent.h"
#include "ces_oven.h"
#include <string.h>

/* Accept a total in any one unit or an unambiguous split duration. Never
 * interpret a duplicated 5 minutes + 300 seconds as a ten minute command. */
static int duration(int h, int m, int s)
{
    if (h == CES_OVEN_UNSET && m == CES_OVEN_UNSET && s == CES_OVEN_UNSET) return CES_OVEN_UNSET;
    if (h < -1 || m < -1 || s < -1 || h > CES_OVEN_MAX_S / 3600 ||
        m > CES_OVEN_MAX_S / 60 || s > CES_OVEN_MAX_S) return -2;
    if ((h > 0 && m >= 60) || ((h > 0 || m > 0) && s >= 60)) return -2;
    return (h > 0 ? h * 3600 : 0) + (m > 0 ? m * 60 : 0) + (s > 0 ? s : 0);
}

static bool is_action(const char *key, const char *const *names)
{
    for (; *names; ++names) {
        if (!strcmp(key, *names)) return true;
    }
    return false;
}

#define ACTION(...) is_action(key, (const char *const[]){__VA_ARGS__, NULL})

const char *ces_oven_control(const char *action, int temperature, int hours, int minutes, int seconds)
{
    char key[64];
    if (!ces_intent_key(action, key, sizeof(key))) return "unknown_action";
    int time = duration(hours, minutes, seconds);
    bool has_temp = temperature != CES_OVEN_UNSET;
    if (ACTION("stop", "off", "turn off", "power off", "停止", "停止烹饪", "关机", "关闭", "关掉")) {
        /* Stopping always takes priority. It never rewrites the stored timer. */
        return ces_oven_agent_command(CES_OVEN_STOP, 0);
    }
    if (time < CES_OVEN_UNSET || time > CES_OVEN_MAX_S) return "invalid_duration";
    if (ACTION("query", "get state", "status", "state", "get", "查询", "状态")) {
        if (has_temp || time != CES_OVEN_UNSET) return "unexpected_settings";
        ces_pages_focus(CES_PAGE_OVEN);
        return NULL;
    }
    if (ACTION("clear", "clear timer", "清除定时", "取消定时")) {
        if (has_temp || time > 0) return "unexpected_settings";
        return ces_oven_agent_command(CES_OVEN_TIMER, 0);
    }
    if (ACTION("add", "add time", "extend", "加时", "延长")) {
        if (has_temp) return "unexpected_settings";
        if (time <= 0) return "invalid_duration";
        return ces_oven_agent_command(CES_OVEN_ADD, time);
    }
    bool start = ACTION("start", "on", "turn on", "power on", "cook", "start cooking", "开始", "启动", "开始烤", "开始烹饪", "开机");
    if (!start && !ACTION("set", "configure", "adjust", "update", "set timer", "set time", "set minutes",
                          "set temperature", "timer", "temperature", "设置", "调节", "调温", "定时", "设定"))
        return "unknown_action";
    if (time == 0) return "invalid_duration";
    return ces_oven_agent_configure(temperature, time, start);
}

/* Narrow fallback for explicit commands to the simulated oven. Parse a whole
 * utterance before accepting any change. Relative requests (add time), recipes
 * and free-form conversation stay with MCP, so they cannot run twice. */
#include "ces_oven_control.h"
#include "ces_oven.h"
#include <string.h>

/* The same utterance may arrive once as text, then as one or more tools.
 * Only absorb matching fields from this utterance, never relative additions. */
static struct {
    uint32_t at;
    int temp, seconds;
    bool active, start;
} echo;

bool ces_oven_voice_echo(int temp, int seconds, bool start)
{
    if (!echo.active || lv_tick_elaps(echo.at) > 10000) return false;
    if ((start && !echo.start) || (temp != -1 && temp != echo.temp) ||
        (seconds != -1 && seconds != echo.seconds)) return false;
    if (!start && temp == -1 && seconds == -1) return false;
    CES_OVEN_STATE_T state = ces_oven_query();
    return (!start || state.on) && (temp == -1 || state.temp == temp) &&
           (seconds == -1 || state.seconds == seconds);
}

static bool take(const char **p, const char *token)
{
    size_t size = strlen(token);
    if (strncmp(*p, token, size)) return false;
    *p += size;
    return true;
}

static void spaces(const char **p)
{
    while (**p == ' ' || **p == '\t') ++*p;
}

static int cn_digit(const char **p)
{
    static const char *const digits[] = {"零","一","二","三","四","五","六","七","八","九"};
    if (take(p, "两")) return 2;
    for (int i = 0; i < 10; ++i) {
        if (take(p, digits[i])) return i;
    }
    return -1;
}

static int amount(const char **p)
{
    if (**p >= '0' && **p <= '9') {
        int n = 0;
        do {
            n = n * 10 + *(*p)++ - '0';
            if (n > CES_OVEN_MAX_S) return -1;
        } while (**p >= '0' && **p <= '9');
        return n;
    }
    int d = cn_digit(p);
    int n = 0;
    if (d > 0 && take(p, "百")) {
        n = d * 100;
        bool zero = take(p, "零");
        d = cn_digit(p);
        if (zero) return d > 0 ? n + d : -1;
        if (d < 0) return n;
        if (d == 0 || !take(p, "十")) return -1;
    } else if (d == 0 || !take(p, "十")) {
        return d;
    }
    n += (d < 0 ? 1 : d) * 10;
    d = cn_digit(p);
    return d < 0 ? n : n + d;
}

static bool ending(const char *p)
{
    spaces(&p);
    take(&p, "吧");
    if (!take(&p, "。") && !take(&p, "！") && !take(&p, "!")) take(&p, ".");
    spaces(&p);
    return !*p;
}

bool ces_oven_voice(const char *p, bool oven_page)
{
    echo.active = false;
    if (!p || (!oven_page && !strstr(p, "烤箱"))) return false;
    int temp = -1, h = -1, m = -1, s = -1;
    bool start = false, stop = false, named = false, set = false;
    bool explicit_oven = strstr(p, "烤箱") != NULL;
    spaces(&p);
    take(&p, "请");
    take(&p, "帮我");
    take(&p, "把");
    for (int tokens = 0; tokens < 16 && !ending(p); ++tokens) {
        spaces(&p);
        if (take(&p, "烤箱")) {
            if (named) return false;
            named = true;
            take(&p, "的");
            continue;
        }
        if (take(&p, "停止烹饪") || take(&p, "停止加热") || take(&p, "停止烘烤") ||
            take(&p, "停止") || (explicit_oven && (take(&p, "关掉") || take(&p, "关闭") || take(&p, "关机")))) {
            stop = true;
            take(&p, "烤箱");
            break;
        }
        if (take(&p, "开始烹饪") || take(&p, "开始加热") || take(&p, "开始烘烤") ||
            take(&p, "开始烤箱") || take(&p, "开始烤") || take(&p, "开始") ||
            take(&p, "启动") || take(&p, "开烤")) {
            start = true;
            take(&p, "烤箱");
            break;
        }
        if (take(&p, "，") || take(&p, ",") || take(&p, "然后") || take(&p, "并")) continue;
        if (take(&p, "设置") || take(&p, "设定") || take(&p, "调到") || take(&p, "调成") ||
            take(&p, "改成") || take(&p, "设为") || take(&p, "设成") || take(&p, "设到")) {
            set = true;
            if (!take(&p, "为") && !take(&p, "成")) take(&p, "到");
            continue;
        }
        bool degrees = take(&p, "温度");
        bool timer = !degrees && (take(&p, "定时") || take(&p, "时间"));
        if (degrees || timer) {
            set = true;
            if (!take(&p, "设置为") && !take(&p, "设置成") && !take(&p, "设置到") && !take(&p, "设置") && !take(&p, "设为") &&
                !take(&p, "设成") && !take(&p, "调到") && !take(&p, "调成")) take(&p, "改成");
        }
        spaces(&p);
        if (!degrees && m < 0 && take(&p, "半小时")) {
            m = 30;
            continue;
        }
        int n = amount(&p);
        if (n < 0) return false;
        spaces(&p);
        if (!timer && temp < 0 && (take(&p, "摄氏度") || take(&p, "度") || take(&p, "°C") || take(&p, "℃") || take(&p, "°"))) {
            temp = n;
        } else if (!degrees && h < 0 && (take(&p, "小时") || take(&p, "个小时"))) {
            h = n;
        } else if (!degrees && m < 0 && (take(&p, "分钟") || take(&p, "分"))) {
            m = n;
        } else if (!degrees && s < 0 && (take(&p, "秒钟") || take(&p, "秒"))) {
            s = n;
        } else return false;
    }
    if (!ending(p) || (!set && !start && !stop)) return false;
    if (stop && (set || temp >= 0 || h >= 0 || m >= 0 || s >= 0)) return false;
    if (set && temp < 0 && h < 0 && m < 0 && s < 0) return false;
    /* A failed local interpretation can still be clarified by the agent. */
    if (ces_oven_control(stop ? "stop" : start ? "start" : "set", temp, h, m, s)) return false;
    if (!stop) {
        echo.active = true;
        echo.at = lv_tick_get();
        echo.temp = temp;
        echo.start = start;
        echo.seconds = h >= 0 || m >= 0 || s >= 0 ? ces_oven_query().seconds : -1;
    }
    return true;
}

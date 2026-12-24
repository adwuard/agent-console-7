#include "ces_intent.h"
#include <string.h>

static bool word_byte(unsigned char c)
{
    return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9');
}

/* Keep word boundaries in Latin text, join CJK syllables split by ASR.
 * Never match a truncated command. Only speech discards quotes/punctuation. */
static bool normalize(const char *input, char *out, size_t size, bool speech)
{
    if (!input || size < 2) return false;
    const unsigned char *p = (const unsigned char *)input;
    size_t n = 0;
    bool space = false;
    while (*p) {
        unsigned char c = *p++;
        if (c == 0xef && ((p[0] == 0xbc && p[1] >= 0x81 && p[1] <= 0xbf) ||
                          (p[0] == 0xbd && p[1] >= 0x80 && p[1] <= 0x9e))) {
            c = (p[0] == 0xbc ? 0x21 + p[1] - 0x81 : 0x60 + p[1] - 0x80);
            p += 2;
        } else if (c == 0xe3 && p[0] == 0x80 && (p[1] == 0x80 || p[1] == 0x82)) {
            c = p[1] == 0x80 ? ' ' : '.';
            p += 2;
        } else if (c == 0xe2 && p[0] == 0x80 && p[1] >= 0x90 && p[1] <= 0x9d) {
            c = p[1] < 0x96 ? '-' : p[1] == 0x99 ? '\'' : '"';
            p += 2;
        }
        if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
        if (c == ' ' || (c >= '\t' && c <= '\r') || c == '_' || c == '-') {
            if (!speech && (c == '_' || c == '-') && (!n || !*p)) return false;
            space = true;
            continue;
        }
        if (speech && c == '"') continue;
        if (speech && c < 128 && strchr(",.!?;:", c)) {
            if (n && out[n - 1] != '|') c = '|';
            else continue;
        }
        if (space && n && (c < 128 || (unsigned char)out[n - 1] < 128) &&
            c != '|' && out[n - 1] != '|') {
            if (n + 1 >= size) return false;
            out[n++] = ' ';
        }
        space = false;
        if (n + 1 >= size) return false;
        out[n++] = (char)c;
    }
    if (speech && n && out[n - 1] == '|') --n;
    out[n] = 0;
    return n > 0;
}

bool ces_intent_key(const char *input, char *out, size_t size)
{
    return normalize(input, out, size, false);
}

#define ANY(s, ...) matches(s, (const char *const[]){__VA_ARGS__, NULL}, false)
#define IS(s, ...)  matches(s, (const char *const[]){__VA_ARGS__, NULL}, true)

static bool matches(const char *s, const char *const *terms, bool exact)
{
    for (; *terms; ++terms) {
        const char *term = *terms;
        if (exact) {
            if (!strcmp(s, term)) return true;
            continue;
        }
        size_t len = strlen(term);
        for (const char *p = s; (p = strstr(p, term)); ++p) {
            if (p != s && word_byte(term[0]) && word_byte(p[-1])) continue;
            if (word_byte(term[len - 1]) && word_byte(p[len])) continue;
            return true;
        }
    }
    return false;
}

const char *ces_intent_task_action(const char *input)
{
    char key[64];
    if (!ces_intent_key(input, key, sizeof(key))) return NULL;
    if (IS(key, "list", "list tasks", "get", "show", "view", "query", "read", "查看", "查询", "列出", "打开")) return "list";
    if (IS(key, "add", "create", "new", "新增", "添加", "新建")) return "add";
    if (IS(key, "edit", "update", "rename", "修改", "编辑", "更新")) return "edit";
    if (IS(key, "complete", "done", "mark done", "mark complete", "完成", "标记完成")) return "complete";
    if (IS(key, "reopen", "undo complete", "mark incomplete", "uncomplete", "取消完成", "标记未完成")) return "reopen";
    if (IS(key, "remove", "delete", "删除", "移除")) return "remove";
    return NULL;
}

bool ces_intent_period(const char *input, CES_WEATHER_VIEW *view)
{
    char key[64];
    if (!view || !ces_intent_key(input, key, sizeof(key))) return false;
    if (IS(key, "hourly", "current", "now", "today", "今天", "现在", "实时", "逐小时", "hoy", "今日"))
        *view = CES_HOURLY;
    else if (IS(key, "forecast", "daily", "tomorrow", "next 7 days", "week", "明天", "后天", "未来七天", "预报", "mañana", "明日"))
        *view = CES_FORECAST;
    else if (IS(key, "history", "historical", "past", "yesterday", "last 7 days", "昨天", "前天", "过去七天", "历史", "ayer", "昨日"))
        *view = CES_HISTORY;
    else return false;
    return true;
}

/* A reminder can contain a complete command as its text. Let the task tool
 * handle it once, without navigating to the embedded request first. */
static bool task_write(const char *s)
{
    if (ANY(s, "提醒我", "提醒一下我", "记一下", "记下来", "记下", "記下", "帮我记", "记一条", "记个",
            "remind me", "make a note", "take a note", "recuérdame", "リマインドして")) return true;
    return ANY(s, "待办", "待辦", "备忘", "備忘", "任务", "提醒", "便签", "todo", "to do", "task", "memo", "note") &&
           ANY(s, "添加", "增加", "加个", "加一", "加到", "加入", "新增", "新建", "创建", "写入", "保存",
               "删除", "删掉", "清空", "移除", "修改", "改成", "标记", "标为", "打勾",
               "add", "create", "edit", "delete", "remove", "mark", "update");
}

static bool negated(const char *s)
{
    return ANY(s, "不要", "先别", "不用", "无需", "不需要", "别看", "别查", "别帮", "别打", "别给",
               "别再", "别切", "别拍", "别进", "不想", "不看", "不查", "不是", "别开", "别跳", "取消",
               "don't", "dont", "do not", "not", "never", "no abras", "no me", "開かない", "見せない");
}

static CES_INTENT match_request(const char *s, CES_PAGE_E page, CES_LANG_E language)
{
    bool browse = ANY(s, "看", "打开", "打開", "查", "瞅", "瞧", "浏览", "展示", "显示", "列出", "列一下",
                      "列下", "调出", "切换", "切到", "进入", "跳到", "转到", "换到", "带我去", "有哪些",
                      "有什么", "有什麼", "有啥", "还有", "多少", "读一下", "念一下",
                      "show", "open", "list", "display", "browse", "read", "what", "go to", "switch to",
                      "ver", "muestra", "abre", "見せ", "開いて");
    bool tasks = ANY(s, "待办", "待辦", "备忘", "備忘", "任务清单", "任務清單", "任务列表", "任務列表",
                     "提醒事项", "提醒事項", "便签", "便签本", "代办事项", "代办清单", "代办列表",
                     "task list", "tasks", "memos", "memo", "reminders", "to do list", "todo list",
                     "tareas", "recordatorios", "タスク", "メモ") ||
                 (ANY(s, "todo", "todos") && (language != CES_LANG_ES || ANY(s, "看", "打开", "有啥", "有什么", "查看", "我的"))) ||
                 (ANY(s, "to do") && (browse || IS(s, "to do") || ANY(s, "我的", "呢", "清单"))) ||
                 (browse && ANY(s, "任务", "任務", "代办", "提醒", "没做完", "没完成", "要做的事", "事要做")) ||
                 ANY(s, "还有啥要做", "还有什么要做", "还有哪些没做", "有什么要做", "还要做什么", "还有啥没做",
                     "what's left to do", "what do i need to do");
    bool recipes = ANY(s, "食谱", "食譜", "菜谱", "菜譜", "烤箱菜单", "烘焙菜单", "烘焙菜單", "烤箱菜單",
                       "能烤什么", "能烤些", "能烤啥", "可以烤什么", "可以烤些", "可以烤啥", "能做哪些菜",
                       "recipe", "recipes", "receta", "recetas", "レシピ", "what can i bake", "what can you bake") ||
                   (page == CES_PAGE_OVEN && ANY(s, "菜单", "菜單", "menu"));
    bool oven = ANY(s, "烤箱", "烤厢", "考箱", "烤炉", "烤爐", "炉内", "爐內", "oven", "horno", "オーブン");
    bool weather = ANY(s, "天气", "天氣", "气温", "氣溫", "外面几度", "会降温", "降雨", "下雨", "下雪",
                       "带伞", "带把伞", "天気", "気温", "weather", "rain", "raining", "forecast", "clima", "llover");
    bool agent = ANY(s, "主助手", "主页面", "主页", "首页", "主界面", "对话页", "聊天页", "agent tab", "home screen") ||
                 (ANY(s, "返回", "回到", "切回", "回去", "back", "go to") && ANY(s, "助手", "agent", "chat", "home"));
    bool close = ANY(s, "关闭", "关掉", "退出", "收起", "close", "exit");
    if (agent && (browse || ANY(s, "回", "去", "back") || IS(s, "主助手", "主页", "首页", "agent tab")))
        return CES_INTENT_AGENT;
    if (close) {
        if (page == CES_PAGE_OVEN && ANY(s, "食谱", "菜谱", "预览", "摄像头", "recipes", "camera"))
            return CES_INTENT_CONTROLS;
        return CES_INTENT_NONE;
    }
    /* Do not guess which of two independent destinations should win. */
    if ((tasks && (recipes || weather || oven)) || (weather && (recipes || oven))) return CES_INTENT_NONE;
    if (!weather && !oven && !tasks && !recipes &&
        ANY(s, "打开设置", "打开设备设置", "进入设置", "打開設定", "打開設置", "open settings",
            "open device settings", "show settings", "abre ajustes", "設定を開いて")) return CES_INTENT_SETTINGS;
    if (tasks) return CES_INTENT_TASKS;
    if (recipes) return CES_INTENT_RECIPES;
    if (ANY(s, "烤箱控制", "烤箱面板", "oven controls") ||
        (page == CES_PAGE_OVEN && ANY(s, "控制页", "控制面板", "控制界面", "回到烤箱", "返回烤箱")))
        return CES_INTENT_CONTROLS;

    if (oven || (page == CES_PAGE_OVEN && !weather)) {
        bool inside = ANY(s, "里面", "裡面", "裏面", "里边", "里头", "箱里", "箱裡", "箱内", "箱內",
                          "箱中", "炉内", "爐內", "里放", "里有", "里是", "在烤", "烤的", "烤着", "食物",
                          "inside", "in the oven", "in my oven", "in this oven", "dentro", "qué hay", "中に何", "中を見");
        bool picture = ANY(s, "摄像头", "攝像頭", "拍照", "拍张", "画面", "监控", "实况", "镜头", "camera", "photo");
        bool identify = ANY(s, "什么", "什麼", "啥", "识别", "辨认", "有没有", "放了", "熟了", "烤得",
                            "look", "check", "identify", "qué hay", "中に何", "中を見");
        bool controls = ANY(s, "温度", "几度", "多少度", "定时", "时间", "剩余", "多久", "还有多长", "功率",
                            "功能", "模式", "设置", "状态", "参数", "temperature", "degrees", "time", "timer",
                            "settings", "features", "status");
        if (!controls && (picture || (inside && (identify || browse)))) return CES_INTENT_INSPECT;
        if (oven) return CES_INTENT_OVEN;
    }
    if (weather || (page == CES_PAGE_WEATHER &&
        IS(s, "明天", "明天呢", "那明天呢", "后天呢", "昨天呢", "那昨天呢", "前天呢", "上周呢", "下周呢",
           "今天呢", "现在呢", "tomorrow", "how about tomorrow", "and tomorrow", "yesterday", "mañana", "明日は"))) {
        if (ANY(s, "昨天", "前天", "过去", "历史", "上周", "昨日", "yesterday", "past", "last week", "ayer"))
            return CES_INTENT_HISTORY;
        if (ANY(s, "明天", "后天", "未来", "这周", "本周", "下周", "趋势", "明日", "tomorrow", "week", "mañana"))
            return CES_INTENT_FORECAST;
        return CES_INTENT_HOURLY;
    }
    return CES_INTENT_NONE;
}

CES_INTENT ces_intent_match(const char *text, CES_PAGE_E page, CES_LANG_E language)
{
    char sentence[512];
    if (!normalize(text, sentence, sizeof(sentence), true) || task_write(sentence))
        return CES_INTENT_NONE;

    /* Handle a spoken correction ("不要看天气，帮我看菜谱"). An isolated
     * negation, competing destinations or a trailing cancellation wins. */
    CES_INTENT result = CES_INTENT_NONE;
    char *part = sentence;
    while (part) {
        char *next = strchr(part, '|');
        if (next) *next++ = 0;
        CES_INTENT match = match_request(part, page, language);
        if (negated(part)) {
            if (match == CES_INTENT_NONE || !next) return CES_INTENT_NONE;
            result = CES_INTENT_NONE;
        } else if (match != CES_INTENT_NONE) {
            if (result != CES_INTENT_NONE && match != result) return CES_INTENT_NONE;
            result = match;
        }
        part = next;
    }
    return result;
}

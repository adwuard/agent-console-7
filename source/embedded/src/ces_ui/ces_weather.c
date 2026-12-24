/** Weather page for the 1024x600 touch display. All object changes run on LVGL. */
#include "ces_weather.h"
#include "ces_cursor.h"
#include "ces_i18n.h"
#include "ces_theme.h"
#include "ces_settings.h"
#include "ces_attract.h"
#include "ces_ui.h"
#include "weather/sky.h"
#include "weather/store.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

LV_FONT_DECLARE(lv_font_weather_132);

typedef const char *words[CES_LANG_MAX];
static const words tabs[] = {
    {"Hourly", "逐小时", "Por hora", "時間別"},
    {"Next 7 days", "未来 7 天", "Próx. 7 días", "今後7日間"},
    {"Past 7 days", "过去 7 天", "Últ. 7 días", "過去7日間"}
};
static const words metrics[] = {
    {"Humidity", "相对湿度", "Humedad", "湿度"},
    {"Wind", "风速", "Viento", "風速"},
    {"Precip · 1h", "一小时降水", "Precip · 1h", "1時間降水量"},
    {"Pressure", "海平面气压", "Presión", "海面気圧"}
};
static const words conditions[] = {
    {"", "", "", ""},
    {"Clear", "晴", "Despejado", "快晴"},
    {"Mostly clear", "少云", "Poco nuboso", "晴れ"},
    {"Partly cloudy", "多云", "Algo nublado", "晴れ時々曇り"},
    {"Overcast", "阴", "Nublado", "曇り"},
    {"Fog", "雾", "Niebla", "霧"},
    {"Rain", "雨", "Lluvia", "雨"},
    {"Sleet", "雨夹雪", "Aguanieve", "みぞれ"},
    {"Snow", "雪", "Nieve", "雪"},
    {"Thunderstorm", "雷雨", "Tormenta", "雷雨"}
};
static const words automatic = {"Auto (IP)", "自动定位 (IP)", "Auto (IP)", "自動 (IP)"};
static const words loading = {"Updating…", "正在更新…", "Actualizando…", "更新中…"};
static const words cached = {"Cached", "缓存", "Guardado", "保存済み"};
static const words offline = {"Weather unavailable", "暂时无法获取天气", "Sin datos del tiempo", "天気を取得できません"};
static const words locate = {"Select a city", "请选择城市", "Elige una ciudad", "都市を選択"};
static const words retry = {"Tap to refresh", "点击重试", "Toca para actualizar", "タップで再試行"};
static const words missing = {"No nearby records", "暂无附近气象站记录", "Sin registros cercanos", "周辺の記録がありません"};
static const words now = {"Now", "现在", "Ahora", "現在"};
static const char *const cn_names[WEATHER_PLACES] = {
    "", "拉斯维加斯", "洛杉矶", "纽约", "旧金山", "杭州", "深圳", "上海", "北京", "广州", "东京", "伦敦"
};

#define N 7
#define X(i) (110 + 128 * (i))
#define GET cJSON_GetObjectItemCaseSensitive

static struct {
    lv_obj_t *sky, *city, *degree, *summary, *info, *status, *chart, *notice;
    lv_obj_t *metric[4], *value[4], *tab[3], *date[N], *high[N], *low[N];
    lv_obj_t *picker, *option[WEATHER_PLACES], *pick_title;
    lv_timer_t *clock;
    cJSON *data;
    unsigned revision;
    CES_WEATHER_VIEW view, requested;
    bool picking, visible, night, valid[N], dark[N];
    int y[2][N];
    SKY main, icons[N];
    float phase;
} ui;

static const char *str(const cJSON *node, const char *key)
{
    const char *value = cJSON_GetStringValue(GET(node, key));
    return value ? value : "";
}

static SKY sky_code(const cJSON *obj)
{
    const char *code = str(obj, "condition");
    static const char *const names[] = {
        "unknown", "clear", "fair", "partly_cloudy", "cloudy", "fog", "rain", "sleet", "snow", "storm"
    };
    for (int i = 1; i <= WX_STORM; ++i) if (!strcmp(code, names[i])) return (SKY)i;
    return WX_UNKNOWN;
}

static const char *city_name(const char *city)
{
    if (ces_lang_get() == CES_LANG_ZH) {
        for (int i = 1; i < WEATHER_PLACES; ++i)
            if (!strcmp(city, ces_places[i])) return cn_names[i];
    }
    return city;
}

static lv_obj_t *box(lv_obj_t *parent, int x, int y, int w, int h)
{
    lv_obj_t *obj = lv_obj_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_pos(obj, x, y);
    lv_obj_set_size(obj, w, h);
    return obj;
}

static lv_obj_t *label(lv_obj_t *parent, int x, int y, const lv_font_t *font, CES_COLOR_E color)
{
    lv_obj_t *obj = lv_label_create(parent);
    lv_label_set_text(obj, "");
    lv_obj_set_style_text_font(obj, font, 0);
    ces_bind_text(obj, color, 0);
    lv_obj_set_pos(obj, x, y);
    return obj;
}

static void align_text(lv_obj_t *obj, int width, lv_text_align_t align)
{
    lv_obj_set_width(obj, width);
    lv_obj_set_height(obj, lv_obj_get_style_text_font(obj, 0)->line_height + 2);
    lv_label_set_long_mode(obj, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_align(obj, align, 0);
}

static void stroke(lv_layer_t *l, int x, int y, int xx, int yy, int width, lv_color_t c, int opacity)
{
    lv_draw_line_dsc_t d;
    lv_draw_line_dsc_init(&d);
    d.p1 = (lv_point_precise_t){x,y};
    d.p2 = (lv_point_precise_t){xx,yy};
    d.width = width;
    d.round_start = d.round_end = 1;
    d.color = c;
    d.opa = opacity;
    lv_draw_line(l, &d);
}

static void circle(lv_layer_t *l, int x, int y, int r, lv_color_t c)
{
    lv_draw_rect_dsc_t d;
    lv_draw_rect_dsc_init(&d);
    d.radius = LV_RADIUS_CIRCLE;
    d.bg_color = c;
    d.bg_opa = LV_OPA_COVER;
    lv_area_t rect = {x-r,y-r,x+r,y+r};
    lv_draw_rect(l, &d, &rect);
}

static void sky_draw(lv_event_t *e)
{
    lv_area_t a;
    lv_obj_get_coords(ui.sky, &a);
    weather_draw_sky(lv_event_get_layer(e), a.x1+178, a.y1+130, ui.main, ui.night, false, ui.phase);
}

/* Markers and monotone eased segments. Never bridge a day with missing data. */
static void chart_draw(lv_event_t *e)
{
    lv_layer_t *layer = lv_event_get_layer(e);
    lv_area_t a;
    lv_obj_get_coords(ui.chart, &a);
    for (int i = 0; i < N; ++i) {
        int x = a.x1+X(i);
        if (!ui.valid[i]) continue;
        weather_draw_sky(layer, x, a.y1+53, ui.icons[i], ui.dark[i], true, 0);
        for (int row = 0; row <= (ui.view != CES_HOURLY); ++row) {
            lv_color_t color = row ? lv_color_hex(ces_theme_get() == CES_THEME_IVORY ?
                                     0x3976bd : 0x72adff) : CES_C(CES_COLOR_ACCENT);
            int y = a.y1 + ui.y[row][i];
            if (i && ui.valid[i-1]) {
                int start = a.y1 + ui.y[row][i-1];
                int prev = start;
                for (int j = 1; j <= 16; ++j) {
                    float t = j / 16.f;
                    int next = start + (int)roundf((y-start) * t*t*(3-2*t));
                    stroke(layer, x-128+(j-1)*8, prev, x-128+j*8, next, 3, color, 255);
                    prev = next;
                }
            }
        }
    }
    for (int i = 0; i < N; ++i) {
        if (!ui.valid[i]) continue;
        int x = a.x1+X(i);
        for (int row = 0; row <= (ui.view != CES_HOURLY); ++row) {
            int y = a.y1 + ui.y[row][i];
            lv_color_t color = row ? lv_color_hex(ces_theme_get() == CES_THEME_IVORY ?
                                     0x3976bd : 0x72adff) : CES_C(CES_COLOR_ACCENT);
            circle(layer, x, y, 6, color);
            circle(layer, x, y, 3, CES_C(CES_COLOR_BG));
        }
    }
}

static void draw_controls(lv_event_t *e)
{
    lv_layer_t *l = lv_event_get_layer(e);
    lv_area_t a;
    lv_obj_get_coords(lv_event_get_target(e), &a);
    lv_color_t c = CES_C(CES_COLOR_ACCENT);
    int x = a.x1+15, y = a.y1+23;
    if (lv_event_get_user_data(e)) {
        lv_draw_arc_dsc_t arc;
        lv_draw_arc_dsc_init(&arc);
        arc.color = c;
        arc.center = (lv_point_t){x,y};
        arc.width = 3;
        arc.radius = 11;
        arc.rounded = true;
        arc.start_angle = 18;
        arc.end_angle = 317;
        lv_draw_arc(l, &arc);
        stroke(l,x+8,y-15,x+8,y-6,3,c,255);
        stroke(l,x+8,y-6,x,y-6,3,c,255);
    } else {
        circle(l, x, y-3, 9, c);
        circle(l, x, y-3, 5, CES_C(CES_COLOR_BG));
        stroke(l,x-7,y+2,x,y+11,3,c,255);
        stroke(l,x+7,y+2,x,y+11,3,c,255);
        circle(l,x,y-3,2,c);
        x += 27+lv_obj_get_width(ui.city);
        stroke(l,x-5,y-2,x,y+3,2,c,255);
        stroke(l,x+5,y-2,x,y+3,2,c,255);
    }
}

static void render_chart(void)
{
    int lang = ces_lang_get();
    bool hourly = ui.view == CES_HOURLY;
    const char *key = hourly ? "hourly" : ui.view == CES_HISTORY ? "history" : "forecast";
    const cJSON *series = GET(ui.data, key);
    int min = 999, max = -999;
    int values[2][N] = {0};
    for (int i = 0; i < 3; ++i) {
        lv_label_set_text(ui.tab[i], tabs[i][lang]);
        lv_obj_set_style_text_color(ui.tab[i], CES_C(i == (int)ui.view ?
                                    CES_COLOR_ACCENT_DEEP : CES_COLOR_INK_FAINT), 0);
        lv_obj_set_style_border_opa(lv_obj_get_parent(ui.tab[i]), i == (int)ui.view ? 255 : 0, 0);
    }
    for (int i = 0; i < N; ++i) {
        const cJSON *p = cJSON_GetArrayItem(series, i);
        const char *stamp = str(p, hourly ? "time" : "date");
        const cJSON *hi = GET(p, hourly ? "temp_c" : "high_c");
        const cJSON *lo = hourly ? hi : GET(p, "low_c");
        ui.valid[i] = cJSON_IsNumber(hi) && cJSON_IsNumber(lo);
        ui.icons[i] = sky_code(p);
        ui.dark[i] = cJSON_IsTrue(GET(p, "night"));
        if (hourly && strlen(stamp) >= 16) {
            if (i == 0) lv_label_set_text(ui.date[i], now[lang]);
            else lv_label_set_text_fmt(ui.date[i], "%.5s", stamp+11);
        } else if (!hourly && strlen(stamp) >= 10) {
            lv_label_set_text_fmt(ui.date[i], "%.2s/%.2s", stamp+5, stamp+8);
        } else lv_label_set_text(ui.date[i], "");
        if (!ui.valid[i]) {
            lv_label_set_text(ui.high[i], p ? "–" : "");
            lv_obj_set_y(ui.high[i], 76);
            lv_label_set_text(ui.low[i], "");
            continue;
        }
        values[0][i] = hi->valueint;
        values[1][i] = lo->valueint;
        max = LV_MAX(max, hi->valueint);
        min = LV_MIN(min, lo->valueint);
    }
    for (int i = 0; i < N; ++i) {
        if (!ui.valid[i]) continue;
        int top = hourly ? 115 : ui.view == CES_HISTORY ? 70 : 108;
        int range = hourly ? 50 : ui.view == CES_HISTORY ? 72 : 34;
        for (int r = 0; r < 2; ++r) {
            ui.y[r][i] = top + (max == min ? range/2 : (max-values[r][i])*range/(max-min));
        }
        lv_label_set_text_fmt(ui.high[i], "%d°", values[0][i]);
        lv_obj_set_y(ui.high[i], ui.y[0][i]-35);
        if (hourly) lv_label_set_text(ui.low[i], "");
        else {
            ui.y[1][i] = LV_MAX(ui.y[1][i], ui.y[0][i]+14);
            lv_label_set_text_fmt(ui.low[i], "%d°", values[1][i]);
            lv_obj_set_y(ui.low[i], ui.y[1][i]+6);
        }
    }
    lv_label_set_text(ui.notice, series ? "" : cJSON_IsTrue(GET(ui.data,"loading")) ?
                      loading[lang] : ui.view == CES_HISTORY ? missing[lang] : retry[lang]);
    if (series) lv_obj_add_flag(lv_obj_get_parent(ui.notice), LV_OBJ_FLAG_HIDDEN);
    else lv_obj_remove_flag(lv_obj_get_parent(ui.notice), LV_OBJ_FLAG_HIDDEN);
    lv_obj_invalidate(ui.chart);
}

static void render(void)
{
    if (!ui.sky) return;
    int lang = ces_lang_get();
    const cJSON *current = GET(ui.data, "current");
    bool busy = cJSON_IsTrue(GET(ui.data,"loading"));
    bool stale = cJSON_IsTrue(GET(ui.data, "stale"));
    ui.main = sky_code(current);
    ui.night = cJSON_IsTrue(GET(current, "night"));
    const char *name = str(ui.data, "city");
    int id = weather_place();
    if (!*name && id) name = ces_places[id];
    const char *city = *name ? city_name(name) : automatic[lang];
    int width = lv_text_get_width(city, strlen(city), ces_fonts->sans_24, 0);
    lv_obj_set_width(ui.city, LV_MIN(width + 5, 209));
    lv_label_set_text(ui.city, city);
    const cJSON *temp = GET(current, "temp_c");
    if (cJSON_IsNumber(temp)) {
        lv_label_set_text_fmt(ui.degree, "%d°", temp->valueint);
        lv_label_set_text(ui.summary, conditions[ui.main][lang]);
    } else {
        lv_label_set_text(ui.degree, "--");
        lv_label_set_text(ui.summary, busy ? loading[lang] :
                          !strcmp(str(ui.data,"error"),"location") ? locate[lang] : offline[lang]);
    }
    const char *keys[] = {"humidity_pct","wind_m_s","precip_next_hour_mm","pressure_hpa"};
    for (int i = 0; i < 4; ++i) {
        lv_label_set_text(ui.metric[i], metrics[i][lang]);
        const cJSON *v = GET(current, keys[i]);
        char buf[40] = "–";
        if (cJSON_IsNumber(v)) {
            const char *formats[] = {"%.0f %%","%.1f m/s","%.1f mm","%.0f hPa"};
            snprintf(buf, sizeof(buf), formats[i], v->valuedouble);
        }
        lv_label_set_text(ui.value[i], buf);
    }
    const char *local = str(ui.data, "last_sync");
    if (strlen(local) >= 16) {
        if (stale) lv_label_set_text_fmt(ui.status, "%s · %.5s", cached[lang], local+11);
        else lv_label_set_text_fmt(ui.status, "%s%.5s", id ? "" : "IP · ", local+11);
    } else lv_label_set_text(ui.status, busy ? "" : retry[lang]);
    lv_obj_set_style_text_color(ui.status, CES_C(stale ? CES_COLOR_ACCENT_DEEP : CES_COLOR_INK_FAINT), 0);
    const cJSON *km = GET(ui.data, "distance_km");
    if (ui.view == CES_HISTORY && cJSON_IsNumber(km))
        lv_label_set_text_fmt(ui.info, "Meteostat  ·  %s  ·  %d km", str(ui.data,"station"), km->valueint);
    else lv_label_set_text(ui.info, ui.view == CES_HISTORY ? "Meteostat" : "°C   ·   MET Norway");
    lv_label_set_text(ui.pick_title, locate[lang]);
    for (int i = 0; i < WEATHER_PLACES; ++i) {
        lv_label_set_text(ui.option[i], i ? city_name(ces_places[i]) : automatic[lang]);
        lv_obj_set_style_text_color(ui.option[i], CES_C(i == id ? CES_COLOR_ACCENT_DEEP : CES_COLOR_INK), 0);
    }
    lv_obj_invalidate(lv_obj_get_parent(ui.city));
    lv_obj_invalidate(ui.sky);
    render_chart();
}

static void update(void)
{
    cJSON *next = weather_snapshot(&ui.revision);
    if (next) {
        cJSON_Delete(ui.data);
        ui.data = next;
        render();
    }
}

static void tick(lv_timer_t *timer)
{
    (void)timer;
    if (!ui.visible || ui.picking || ces_settings_is_open() || ces_attract_visible()) return;
    update();
    if (!ces_settings_reduce_motion() && ui.main) {
        ui.phase = (lv_tick_get() % 3600000) / 1000.f;
        lv_obj_invalidate(ui.sky);
    }
}

/* Warm the voice tool on reconnect. The store applies the refresh interval.
 * The 25 FPS drawing timer stays paused while another page is active. */
void ces_weather_connected(void)
{
    weather_request(-1, true);
}

static void check_cache(lv_timer_t *timer)
{
    (void)timer;
    if (ui.visible || ces_ui_is_online()) weather_request(-1, false);
}

bool ces_weather_precipitating(void)
{
    return ui.main == WX_RAIN || ui.main == WX_STORM || ui.main == WX_SLEET || ui.main == WX_SNOW;
}

void ces_weather_visible(bool visible)
{
    if (!ui.clock) return;
    ui.visible = visible;
    ui.picking = false;
    lv_obj_add_flag(ui.picker, LV_OBJ_FLAG_HIDDEN);
    if (visible) {
        weather_request(-1, false);
        update();
        lv_timer_resume(ui.clock);
    } else lv_timer_pause(ui.clock);
}

static void select_tab(int view)
{
    ui.view = (CES_WEATHER_VIEW)view;
    render();
}

void ces_weather_select(CES_WEATHER_VIEW view)
{
    if (!ui.chart || (unsigned)view > CES_HISTORY) return;
    if (view == (ces_cursor_busy() ? ui.requested : ui.view)) return;
    ui.requested = view;
    ces_cursor_tap(lv_obj_get_parent(ui.tab[view]), select_tab, view);
}

void ces_weather_agent_cancel(void) { ui.requested = ui.view; }
void ces_weather_refresh(void) { render(); }
bool ces_weather_picking(void) { return ui.picking; }

static void action(lv_event_t *e)
{
    int id = (intptr_t)lv_event_get_user_data(e);
    if (id == -1) {
        ui.picking = true;
        lv_obj_remove_flag(ui.picker, LV_OBJ_FLAG_HIDDEN);
    } else if (id == -2) {
        weather_request(-1, true);
        update();
    } else if (id >= 100) {
        ui.picking = false;
        lv_obj_add_flag(ui.picker, LV_OBJ_FLAG_HIDDEN);
        if (id < 100+WEATHER_PLACES) {
            weather_request(id-100, true);
            update();
        }
    } else {
        ui.requested = (CES_WEATHER_VIEW)id;
        select_tab(id);
    }
}

static lv_obj_t *button(lv_obj_t *parent, int x, int y, int w, int h, int id)
{
    lv_obj_t *b = box(parent, x, y, w, h);
    lv_obj_add_flag(b, LV_OBJ_FLAG_CLICKABLE);
    ces_bind_bg(b, CES_COLOR_SURFACE, LV_STATE_PRESSED);
    lv_obj_set_style_bg_opa(b, LV_OPA_70, LV_STATE_PRESSED);
    lv_obj_add_event_cb(b, action, LV_EVENT_CLICKED, (void *)(intptr_t)id);
    return b;
}

void ces_weather_create(lv_obj_t *parent)
{
    const lv_font_t *small = ces_fonts->sans_16, *body = ces_fonts->sans_20;
    lv_obj_t *b = button(parent, 54, 16, 278, 48, -1);
    lv_obj_add_event_cb(b, draw_controls, LV_EVENT_DRAW_MAIN, NULL);
    ui.city = label(b, 34, 7, ces_fonts->sans_24, CES_COLOR_INK);
    lv_obj_set_height(ui.city, 39);
    lv_label_set_long_mode(ui.city, LV_LABEL_LONG_DOT);
    ui.degree = label(parent, 54, 82, &lv_font_weather_132, CES_COLOR_INK);
    lv_obj_set_style_text_letter_space(ui.degree, -6, 0);
    ui.summary = label(parent, 63, 204, ces_fonts->sans_24, CES_COLOR_INK_SOFT);
    ui.sky = box(parent, 323, 2, 356, 260);
    lv_obj_add_event_cb(ui.sky, sky_draw, LV_EVENT_DRAW_MAIN, NULL);
    for (int i = 0; i < 4; ++i) {
        int y = 32 + i*54;
        ui.metric[i] = label(parent, 704, y+2, body, CES_COLOR_INK_FAINT);
        ui.value[i] = label(parent, 823, y, ces_fonts->sans_24, CES_COLOR_INK);
        align_text(ui.value[i], 140, LV_TEXT_ALIGN_RIGHT);
        if (i == 3) break;
        lv_obj_t *rule = box(parent, 704, y+42, 259, 1);
        ces_bind_bg(rule, CES_COLOR_LINE, 0);
        lv_obj_set_style_bg_opa(rule, LV_OPA_50, 0);
    }
    lv_obj_t *line = box(parent, 56, 309, 907, 1);
    ces_bind_bg(line, CES_COLOR_LINE, 0);
    lv_obj_set_style_bg_opa(line, LV_OPA_80, 0);
    for (int i = 0; i < 3; ++i) {
        b = button(parent, 54 + 142*i, 259, 138, 52, i);
        lv_obj_set_style_border_side(b, LV_BORDER_SIDE_BOTTOM, 0);
        lv_obj_set_style_border_width(b, 3, 0);
        ces_bind_border(b, CES_COLOR_ACCENT, 0);
        ui.tab[i] = label(b, 0, 0, body, CES_COLOR_INK);
        lv_obj_center(ui.tab[i]);
    }
    ui.info = label(parent, 477, 273, small, CES_COLOR_INK_FAINT);
    align_text(ui.info, 293, LV_TEXT_ALIGN_RIGHT);
    b = button(parent, 785, 261, 182, 48, -2);
    ui.status = label(b, 30, 10, body, CES_COLOR_INK_FAINT);
    align_text(ui.status, 148, LV_TEXT_ALIGN_RIGHT);
    lv_obj_add_event_cb(b, draw_controls, LV_EVENT_DRAW_MAIN, (void *)1);

    ui.chart = box(parent, 0, 319, 928, 194);
    lv_obj_add_event_cb(ui.chart, chart_draw, LV_EVENT_DRAW_MAIN, NULL);
    for (int i = 0; i < N; ++i) {
        ui.date[i] = label(ui.chart, X(i)-57, 0, body, CES_COLOR_INK_SOFT);
        ui.high[i] = label(ui.chart, X(i)-57, 0, body, CES_COLOR_INK);
        ui.low[i] = label(ui.chart, X(i)-57, 0, body, CES_COLOR_INK_SOFT);
        align_text(ui.date[i], 114, LV_TEXT_ALIGN_CENTER);
        align_text(ui.high[i], 114, LV_TEXT_ALIGN_CENTER);
        align_text(ui.low[i], 114, LV_TEXT_ALIGN_CENTER);
    }
    b = button(ui.chart, 240, 60, 500, 70, -2);
    ui.notice = label(b, 0, 0, body, CES_COLOR_INK_FAINT);
    lv_obj_center(ui.notice);

    ui.picker = box(parent, 0, 0, 1024, 515);
    lv_obj_add_flag(ui.picker, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_HIDDEN);
    ces_bind_bg(ui.picker, CES_COLOR_BG, 0);
    lv_obj_set_style_bg_opa(ui.picker, LV_OPA_COVER, 0);
    ui.pick_title = label(ui.picker, 64, 36, ces_fonts->serif_30, CES_COLOR_INK);
    b = button(ui.picker, 880, 23, 72, 60, 199);
    lv_obj_center(label(b, 0, 0, ces_fonts->serif_42, CES_COLOR_INK));
    lv_label_set_text(lv_obj_get_child(b,0), "×");
    for (int i = 0; i < WEATHER_PLACES; ++i) {
        b = button(ui.picker, 65 + 300*(i%3), 103 + 84*(i/3), 276, 69, 100+i);
        ces_bind_bg(b, CES_COLOR_CARD, 0);
        lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
        lv_obj_set_style_radius(b, 16, 0);
        ui.option[i] = label(b, 0, 0, ces_fonts->sans_24, CES_COLOR_INK);
        lv_obj_center(ui.option[i]);
    }
    ui.clock = lv_timer_create(tick, 40, NULL);
    lv_timer_pause(ui.clock);
    lv_timer_create(check_cache, 60000, NULL);
}

/* Original LVGL weather illustration. Shade the soft silhouettes once, then
 * move the layers independently. The very small forecast glyphs share them. */
#include "weather/sky.h"
#include "ces_theme.h"
#include <math.h>
#include <stdlib.h>

#define SPRITE(name, width, height) \
    static uint32_t name##_pixels[(width) * (height)]; \
    static const lv_image_dsc_t name = { \
        .header = {.magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_ARGB8888, \
                   .w = width, .h = height, .stride = (width) * 4}, \
        .data_size = sizeof(name##_pixels), .data = (const uint8_t *)name##_pixels \
    }

SPRITE(sun, 216, 216);
SPRITE(moon, 216, 216);
SPRITE(cloud, 286, 170);

static float clamp(float x)
{
    return x < 0 ? 0 : x > 1 ? 1 : x;
}

static uint32_t wash(unsigned a, unsigned b, float t, float opacity)
{
    unsigned u = (unsigned)(clamp(t) * 256), v = 256 - u;
    unsigned rb = ((a & 0xff00ff) * v + (b & 0xff00ff) * u) >> 8;
    unsigned g = ((a & 0xff00) * v + (b & 0xff00) * u) >> 8;
    return ((unsigned)(255 * clamp(opacity)) << 24) | (rb & 0xff00ff) | (g & 0xff00);
}

static float length2(float x, float y)
{
    return sqrtf(x*x + y*y);
}

static float merge(float a, float b, float radius)
{
    float h = clamp(0.5f + 0.5f * (b - a) / radius);
    return b + (a - b) * h - radius * h * (1 - h);
}

static void prepare(void)
{
    static bool done;
    if (done) return;
    done = true;
    for (int j = 0; j < 216; ++j) {
        for (int i = 0; i < 216; ++i) {
            float x = i - 107.5f, y = j - 107.5f;
            float d = length2(x, y) - 78;
            float glow = clamp(1 - d / 30);
            float t = length2(x + 30, y + 46) / 139;
            float alpha = fmaxf(0.22f * glow * glow, clamp(0.5f - d));
            uint32_t gold = wash(0xfff9a5, 0xffac18, t * 1.4f, 1);
            gold = wash(gold, 0xff6218, (t - .50f) * 1.9f, 1);
            sun_pixels[j*216+i] = wash(gold, 0xffdf72, 0.62f * clamp(1 + d/6), alpha);
            float cut = length2(x-36, y+34) - 70;
            float m = -merge(-d, cut, 11);
            moon_pixels[j*216+i] = wash(0xfff8cc, 0xffad3f, t*t, fmaxf(clamp(.5f-m),
                                          .115f * clamp(1 - m/28) * clamp(1 - m/28)));
        }
    }
    for (int j = 0; j < 170; ++j) {
        for (int i = 0; i < 286; ++i) {
            float x = i - 143, y = j - 84;
            float d = length2(x+11,y+4) - 71;
            d = merge(d, length2(x-59,y-11) - 49, 16);
            d = merge(d, length2(x+82,y-20) - 48, 12);
            d = merge(d, length2(x-99,y-28) - 40, 11);
            d = merge(d, length2(fmaxf(0, fabsf(x)-92), y-32) - 39, 10);
            d = fmaxf(d, y-71);
            float shade = .78f * clamp((y + 36)/109) + .20f * x/140;
            float rim = clamp(1 + d/9);
            float lobe = clamp(1 - length2(x+42,y+48)/118);
            float edge = clamp(1 + d/27) * clamp((y+15)/55);
            float t = clamp(shade + .34f * edge - .28f * lobe);
            uint32_t rgb = wash(0xfffeff, 0xb0cff5, t, 1);
            rgb = wash(rgb, 0x668ec9, t*t*t*.83f, 1);
            cloud_pixels[j*286+i] = wash(rgb, 0xe1f4ff, rim*rim*.75f, .5f-d);
        }
    }
}

static void stamp(lv_layer_t *layer, const lv_image_dsc_t *image, int x, int y,
                  float scale, bool shade)
{
    lv_draw_image_dsc_t d;
    lv_draw_image_dsc_init(&d);
    d.src = image;
    d.scale_x = d.scale_y = (int)(256*scale);
    d.pivot.x = image->header.w/2;
    d.pivot.y = image->header.h/2;
    d.antialias = true;
    if (shade) {
        d.recolor = lv_color_hex(0x4679ba);
        d.recolor_opa = 108;
    }
    lv_area_t area = {x-d.pivot.x, y-d.pivot.y, x+d.pivot.x-1, y+d.pivot.y-1};
    lv_draw_image(layer, &d, &area);
}

static void dash(lv_layer_t *layer, int x, int y, int x2, int y2, int width, uint32_t rgb, int opacity)
{
    lv_draw_line_dsc_t d;
    lv_draw_line_dsc_init(&d);
    d.p1 = (lv_point_precise_t){x,y};
    d.p2 = (lv_point_precise_t){x2,y2};
    d.width = width;
    d.color = lv_color_hex(rgb);
    d.opa = opacity;
    d.round_start = d.round_end = 1;
    lv_draw_line(layer, &d);
}

static void star(lv_layer_t *l, int x, int y, int r, unsigned color)
{
    int w = 1 + r/3;
    dash(l, x, y-r, x, y+r, w, color, 245);
    dash(l, x-r*3/4, y, x+r*3/4, y, w, color, 245);
}

static void celestial(lv_layer_t *l, int x, int y, float s, float t, bool night, bool small)
{
    if (night) {
        uint32_t c = ces_theme_get() == CES_THEME_IVORY ? 0x648bc8 : 0xd6edff;
        star(l, x+42*s, y-36*s, small ? 2 : 10+3*sinf(t*2.1f), c);
        if (!small) {
            star(l, x+95*s, y+4*s, 7+3*sinf(t*1.2f+2), c);
            star(l, x-45*s, y-94*s, 6+2*sinf(t*1.9f), c);
            star(l, x-104*s, y+22*s, 5+2*cosf(t*2), c);
        }
    } else {
        for (int i = 0; i < (small ? 8 : 12); ++i) {
            float a = i * (small ? .785398f : .523599f) + .095f*t;
            float u = s*cosf(a), v = s*sinf(a);
            float r = 108 + 3*sinf(1.7f*t + i);
            dash(l, x+92*u, y+92*v, x+r*u, y+r*v, small ? 2 : (int)(9*s), 0xffb425, 255);
        }
    }
    stamp(l, night ? &moon : &sun, x, y, s, false);
}

void weather_draw_sky(lv_layer_t *l, int x, int y, SKY sky, bool night, bool small, float t)
{
    if (sky == WX_UNKNOWN) return;
    prepare();
    float s = small ? .155f : 1.f;
    float drift = small ? 0 : 8*sinf(.87f*t);
    float bob = small ? 0 : 4*cosf(1.3f*t);
    if (sky == WX_CLEAR || sky == WX_FAIR) {
        celestial(l, x, y+bob, s, t, night, small);
        if (sky == WX_FAIR)
            stamp(l, &cloud, x+68*s+drift, y+52*s-bob, s*.56f, false);
    } else if (sky == WX_PARTLY) {
        celestial(l, x-50*s, y-32*s+bob, .78f*s, t, night, small);
        stamp(l, &cloud, x+23*s+drift, y+41*s-bob, .96f*s, false);
    } else {
        bool wet = sky >= WX_RAIN;
        stamp(l, &cloud, x+45*s-drift, y-(wet ? 58 : 38)*s+bob, s*.77f, true);
        stamp(l, &cloud, x-16*s+drift, y+(wet ? -14 : sky == WX_FOG ? -6 : 27)*s-bob,
              s, sky == WX_STORM);
        if (sky == WX_FOG) {
            for (int i = 0; i < 3; ++i) {
                int xx = x+((i-1)*24 + 15*cosf(t+i))*s;
                int yy = y+(67+i*20)*s;
                dash(l, xx-86*s, yy, xx+62*s, yy, small ? 2 : 9, 0x84acce, 220);
            }
        }
        if (!wet) return;
        for (int i = 0; i < (small ? 3 : 9); ++i) {
            bool snow = sky == WX_SNOW || (sky == WX_SLEET && i%2);
            float f = small ? .23f : fmodf(t*(snow ? .52f : 1.27f + .06f*(i%4)) + i*.381f, 1);
            float fall = f * (snow ? 54 : 46);
            int xx = x + (small ? (i-1)*9 : (i-4)*23 - fall*.42f + 8);
            int yy = y+(60+fall)*s;
            int opacity = 255 * clamp(f*6) * clamp((1-f)*5);
            if (sky == WX_STORM && abs(xx-x) < 28*s) continue;
            if (snow) {
                xx += (int)(6*s*sinf(t+i));
                if (small) {
                    star(l, xx, yy, 1, 0x86c7ff);
                    continue;
                }
                for (int k = 0; k < 3; ++k) {
                    float angle = k*1.0472f + i + .6f*t;
                    int dx = (int)(6*cosf(angle)), dy = (int)(6*sinf(angle));
                    dash(l, xx-dx, yy-dy, xx+dx, yy+dy, 2, 0x86c7ff, opacity);
                }
            } else {
                dash(l, xx, yy, xx-8*s, yy+16*s, small ? 2 : 7, i%2 ? 0x329dff : 0x65d9ff, opacity);
            }
        }
        if (sky == WX_STORM) {
            int alpha = 205+50*cosf(t*3.5f);
            int w = small ? 3 : 13;
            dash(l,x+9*s,y+31*s,x-13*s,y+70*s,w,0xffc735,alpha);
            dash(l,x-13*s,y+70*s,x+10*s,y+70*s,w,0xffc735,alpha);
            dash(l,x+10*s,y+70*s,x-10*s,y+109*s,w,0xffa82c,alpha);
        }
    }
}

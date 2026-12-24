/**
 * @file ces_attract_stage.c
 * @brief TuyaOpen hardware cutouts and the screensaver animation clock.
 */
#include "ces_attract_stage.h"
#include "ces_theme.h"

#include <math.h>

extern const lv_image_dsc_t ces_art_display;
extern const lv_image_dsc_t ces_art_robot;
extern const lv_image_dsc_t ces_art_board;
extern const lv_image_dsc_t ces_art_dog;

#define STAGE_W 600
#define POP_MS 720U
#define EXIT_MS 600U
#define VISIBLE_MS 16000U
#define PAUSE_MS 2000U
#define TAU 6.2831853f

typedef struct {
    const lv_image_dsc_t *art;
    int16_t x, y;
    uint16_t delay_ms, period_ms;
    int8_t drift, lift;
    lv_obj_t *image;
} STAGE_LAYER_T;

/* Back to front. Signed travel keeps neighbouring layers out of phase. */
static STAGE_LAYER_T s_layers[] = {
    {&ces_art_display, 504,  65,   0, 7600,  3,  5, NULL},
    {&ces_art_robot,   794, 177, 230, 5400, -4, 10, NULL},
    {&ces_art_board,   583, 175, 430, 4100,  7, 14, NULL},
    {&ces_art_dog,     446, 339, 600, 4800, -6, -9, NULL},
};

#define LAYER_COUNT (sizeof(s_layers) / sizeof(s_layers[0]))

static lv_timer_t *s_timer;
static uint32_t    s_start;

/* Bake the soft light once. Dither the low end to avoid stripes on RGB565. */
static float glow(float dx, float dy)
{
    float f = 1.0f - dx * dx - dy * dy;
    return f > 0 ? f * f * f : 0;
}

static void stage_light(lv_obj_t *parent)
{
    static uint16_t pixels[CES_SCREEN_H][STAGE_W];
    static const lv_image_dsc_t light = {
        .header = {.magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_RGB565,
                   .w = STAGE_W, .h = CES_SCREEN_H, .stride = STAGE_W * 2},
        .data_size = sizeof(pixels),
        .data = (const uint8_t *)pixels,
    };
    uint32_t seed = 1;
    for (int y = 0; y < CES_SCREEN_H; ++y) {
        for (int x = 0; x < STAGE_W; ++x) {
            float blue = glow((x - 395) / 390.f, (y - 220) / 345.f);
            float warm = glow((x - 182) / 182.f, (y - 440) / 193.f);
            float violet = glow((x - 397) / 340.f, (y - 465) / 196.f);
            seed = seed * 1664525U + 1013904223U;
            float noise = (seed >> 24) / 256.f;
            int r = (int)(1 + 3 * blue + 9 * warm + 5 * violet + noise);
            int g = (int)(1 + 14 * blue + 3 * warm + 7 * violet + noise);
            int b = (int)(14 * blue + 2 * warm + 10 * violet + noise);
            pixels[y][x] = (uint16_t)((r << 11) | (g << 5) | b);
        }
    }
    lv_obj_t *img = lv_image_create(parent);
    lv_image_set_src(img, &light);
    lv_obj_set_pos(img, CES_SCREEN_W - STAGE_W, 0);
}

/* Mirror each entrance delay at the end so the front layers leave first.
 * The pause starts only after the last layer has disappeared. */
static void stage_frame(uint32_t elapsed)
{
    uint32_t cycle = elapsed % (VISIBLE_MS + PAUSE_MS);
    for (size_t i = 0; i < LAYER_COUNT; ++i) {
        STAGE_LAYER_T *l = &s_layers[i];
        uint32_t end = VISIBLE_MS - l->delay_ms;
        if (cycle < l->delay_ms || cycle >= end) {
            if (!lv_obj_has_flag(l->image, LV_OBJ_FLAG_HIDDEN)) {
                lv_obj_add_flag(l->image, LV_OBJ_FLAG_HIDDEN);
            }
            continue;
        }
        if (lv_obj_has_flag(l->image, LV_OBJ_FLAG_HIDDEN)) {
            lv_obj_remove_flag(l->image, LV_OBJ_FLAG_HIDDEN);
        }
        uint32_t age = cycle - l->delay_ms;
        uint32_t remaining = end - cycle;
        lv_opa_t opa = age < 180 ? (lv_opa_t)(age * 255 / 180) : LV_OPA_COVER;
        float phase = TAU * (age % l->period_ms) / l->period_ms;
        float x = l->x + l->drift * sinf(phase);
        float y = l->y - l->lift * cosf(phase);
        float scale = LV_SCALE_NONE;
        if (age < POP_MS || remaining < EXIT_MS) {
            float travel;
            if (age < POP_MS) {
                float u = 1.f - age / (float)POP_MS;
                travel = u * u * (2.7f * u - 1.7f);
            } else {
                /* Ease into the retreat, then fade as the layer shrinks. */
                float u = 1.f - remaining / (float)EXIT_MS;
                travel = u * u;
                float fade = travel * travel * (3.f - 2.f * travel);
                opa = (lv_opa_t)lroundf(LV_OPA_COVER * (1.f - fade));
            }
            scale -= (i == 0 ? 62 : 136) * travel;
            y += 55 * travel;
            x += (730 - l->x - l->art->header.w / 2) * 0.36f * travel;
        } else if (i > 0 && cycle >= 4000U * i) {
            /* Each foreground item pops forward once per cycle. */
            uint32_t beat = cycle - 4000U * i;
            if (beat < 1600) {
                float pulse = sinf(TAU * beat / 3200.f);
                scale += 22 * pulse * pulse;
                y -= 8 * pulse * pulse;
            }
        }
        if (lv_obj_get_style_image_opa(l->image, 0) != opa) {
            lv_obj_set_style_image_opa(l->image, opa, 0);
        }
        lv_image_set_scale(l->image, (uint32_t)lroundf(scale));
        lv_obj_set_pos(l->image, (int32_t)lroundf(x), (int32_t)lroundf(y));
    }
}

static void stage_tick(lv_timer_t *timer)
{
    (void)timer;
    stage_frame(lv_tick_elaps(s_start));
}

void ces_attract_stage_create(lv_obj_t *parent)
{
    stage_light(parent);
    for (size_t i = 0; i < LAYER_COUNT; ++i) {
        STAGE_LAYER_T *l = &s_layers[i];
        l->image = lv_image_create(parent);
        lv_image_set_src(l->image, l->art);
    }
    s_timer = lv_timer_create(stage_tick, 33, NULL);
    lv_timer_pause(s_timer);
}

void ces_attract_stage_start(bool reduced_motion)
{
    if (reduced_motion) {
        for (size_t i = 0; i < LAYER_COUNT; ++i) {
            STAGE_LAYER_T *l = &s_layers[i];
            lv_obj_remove_flag(l->image, LV_OBJ_FLAG_HIDDEN);
            lv_obj_set_style_image_opa(l->image, LV_OPA_COVER, 0);
            lv_image_set_scale(l->image, LV_SCALE_NONE);
            lv_obj_set_pos(l->image, l->x, l->y);
        }
        return;
    }
    s_start = lv_tick_get();
    stage_frame(0);
    lv_timer_reset(s_timer);
    lv_timer_resume(s_timer);
}

void ces_attract_stage_stop(void)
{
    lv_timer_pause(s_timer);
}

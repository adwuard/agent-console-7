/** Local simulated camera. Only one RGB565 frame is resident at a time. */
#include "ces_camera.h"
#include "ces_i18n.h"
#include "ces_settings.h"
#include "ces_ui.h"
#include "tal_image_jpeg_codec.h"

#define VIDEO_FRAMES 39
#define VIDEO_FPS 12

extern const uint8_t ces_clip_pizza[], ces_clip_cookies[];
extern const uint32_t ces_clip_pizza_len, ces_clip_cookies_len;

static CES_JPEG_T frames[CES_CAMERA_CLIPS][VIDEO_FRAMES + 1];
static lv_obj_t *view;
static lv_timer_t *timer;
static unsigned active_clip;
static uint32_t started;
static unsigned current;
static bool playing;
static uint16_t pixels[CES_CAMERA_W * CES_CAMERA_H];
static const lv_image_dsc_t picture = {
    .header = {.magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_RGB565,
               .w = CES_CAMERA_W, .h = CES_CAMERA_H, .stride = CES_CAMERA_W * 2},
    .data = (const uint8_t *)pixels, .data_size = sizeof(pixels),
};

static bool index_clip(unsigned clip, const uint8_t *p, uint32_t left)
{
    for (unsigned i = 0; i <= VIDEO_FRAMES; ++i) {
        if (left < 4) {
            return false;
        }
        uint32_t n = p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
        p += 4;
        left -= 4;
        if (n > left || n < 4 || p[0] != 0xff || p[1] != 0xd8 || p[n-2] != 0xff || p[n-1] != 0xd9) {
            return false;
        }
        frames[clip][i] = (CES_JPEG_T){p, n};
        p += n;
        left -= n;
    }
    return left == 0;
}

CES_JPEG_T ces_camera_snapshot(unsigned clip)
{
    return clip < CES_CAMERA_CLIPS ? frames[clip][0] : (CES_JPEG_T){0};
}

static bool present(unsigned n)
{
    CES_JPEG_T frame = frames[active_clip][n];
    TAL_IMAGE_JPEG_OUTPUT_T out = {
        .out_buf = (uint8_t *)pixels, .out_buf_size = sizeof(pixels),
        .out_width = CES_CAMERA_W, .out_height = CES_CAMERA_H,
    };
    if (tal_image_jpeg_decode_rgb565(frame.data, frame.size, &out) != OPRT_OK) {
        ces_camera_stop();
        ces_ui_toast(ces_str(CES_STR_OVEN_CAMERA_ERR));
        return false;
    }
    current = n;
    lv_obj_invalidate(view);
    return true;
}

void ces_camera_stop(void)
{
    if (timer) {
        lv_timer_pause(timer);
    }
    playing = false;
}

bool ces_camera_playing(void)
{
    return playing;
}

static void advance_frame(lv_timer_t *t)
{
    (void)t;
    uint32_t elapsed = lv_tick_get() - started;
    unsigned n = 1 + elapsed * VIDEO_FPS / 1000;
    if (n > VIDEO_FRAMES) {
        n = VIDEO_FRAMES;
    }
    if (n != current) {
        present(n);
    }
    if (n == VIDEO_FRAMES) {
        ces_camera_stop();
    }
}

void ces_camera_init(lv_obj_t *image)
{
    if (!index_clip(0, ces_clip_pizza, ces_clip_pizza_len) ||
        !index_clip(1, ces_clip_cookies, ces_clip_cookies_len)) {
        return;
    }
    view = image;
    lv_image_set_src(view, &picture);
    timer = lv_timer_create(advance_frame, 40, NULL);
    ces_camera_stop();
}

bool ces_camera_play(unsigned clip)
{
    if (!timer || clip >= CES_CAMERA_CLIPS) {
        return false;
    }
    ces_camera_stop();
    active_clip = clip;
    if (ces_settings_reduce_motion()) {
        return present(VIDEO_FRAMES);
    }
    if (!present(1)) {
        return false;
    }
    started = lv_tick_get();
    playing = true;
    lv_timer_reset(timer);
    lv_timer_resume(timer);
    return true;
}

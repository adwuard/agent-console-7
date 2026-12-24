/* Each read-only album is demand-paged with the executable on Linux.
 * A little-endian offset table locates each JPEG + RLE alpha pair directly.
 * Keep the resting body resident alongside four recently used action poses. */
#include "ces_pet_frames.h"
#include "tal_image_jpeg_codec.h"
#include <string.h>

#define W 256
#define H 264
extern const uint8_t ces_pet_classic[], ces_pet_lobster[], ces_pet_panda[], ces_pet_bashful[];
extern const uint32_t ces_pet_classic_len, ces_pet_lobster_len, ces_pet_panda_len, ces_pet_bashful_len;
typedef struct {
    _Alignas(4) uint16_t pixels[W * H];
    uint8_t alpha[W * H];
} RASTER;

enum { REST_SLOTS = 1, ACTION_SLOTS = 4 };
static uint32_t access_id;
static struct {
    unsigned key;
    uint32_t last_use;
    lv_image_dsc_t image;
    RASTER raster;
} cache[REST_SLOTS + ACTION_SLOTS];

static uint32_t size32(const uint8_t *p)
{
    return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

static bool decode(RASTER *r, unsigned suit, unsigned pose, bool left)
{
    const uint8_t *sheets[] = {ces_pet_classic, ces_pet_lobster, ces_pet_panda, ces_pet_bashful};
    const uint32_t lengths[] = {ces_pet_classic_len, ces_pet_lobster_len, ces_pet_panda_len, ces_pet_bashful_len};
    const uint8_t *album = sheets[suit];
    uint32_t count = suit == PET_SUITS ? PET_FRAMES - PET_SURPRISE : PET_SURPRISE;
    uint32_t index_size = (count + 1) * 4;
    if (pose >= count || lengths[suit] < index_size || size32(album) != index_size) return false;
    uint32_t start = size32(album + 4 * pose), end = size32(album + 4 * (pose + 1));
    if (start < index_size || start > end || end > lengths[suit] || end - start < 8) return false;
    const uint8_t *p = album + start;
    uint32_t jpg = size32(p), alpha = size32(p + 4), available = end - start - 8;
    if (jpg > available || alpha != available - jpg || (alpha & 1)) return false;
    p += 8;
    TAL_IMAGE_JPEG_OUTPUT_T out = {
        .out_buf = (uint8_t *)r->pixels,
        .out_buf_size = sizeof(r->pixels),
        .out_width = W,
        .out_height = H,
    };
    if (tal_image_jpeg_decode_rgb565(p, jpg, &out) != OPRT_OK) return false;
    unsigned n = 0;
    p += jpg;
    for (unsigned j = 0; j < alpha; j += 2) {
        if (p[j] > W * H - n) return false;
        memset(r->alpha + n, p[j + 1], p[j]);
        n += p[j];
    }
    if (n != W * H) return false;
    if (left) {
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W / 2; ++x) {
                int a = W * y + x, b = W * y + W - 1 - x;
                uint16_t color = r->pixels[a];
                uint8_t opacity = r->alpha[a];
                r->pixels[a] = r->pixels[b];
                r->alpha[a] = r->alpha[b];
                r->pixels[b] = color;
                r->alpha[b] = opacity;
            }
    }
    return true;
}

const lv_image_dsc_t *ces_pet_frame(unsigned suit, CES_PET_POSE pose, bool left)
{
    if (suit >= PET_SUITS || (unsigned)pose >= PET_FRAMES) return NULL;
    unsigned slot = pose, index = pose;
    if (pose >= PET_SURPRISE) {
        suit = PET_SUITS;
        index -= PET_SURPRISE;
    }
    unsigned key = 1 + (suit * PET_FRAMES + index) * 2 + left;
    if (pose >= REST_SLOTS) {
        slot = REST_SLOTS;
        for (unsigned i = REST_SLOTS; i < REST_SLOTS + ACTION_SLOTS; i++) {
            if (!cache[i].key || cache[i].key == key) {
                slot = i;
                break;
            }
            if (access_id - cache[i].last_use > access_id - cache[slot].last_use) slot = i;
        }
    }
    cache[slot].last_use = ++access_id;
    if (cache[slot].key != key) {
        cache[slot].key = 0;
        if (!decode(&cache[slot].raster, suit, index, left)) return NULL;
        cache[slot].image = (lv_image_dsc_t){.header = {.magic = LV_IMAGE_HEADER_MAGIC,
                                                        .cf = LV_COLOR_FORMAT_RGB565A8,
                                                        .w = W,
                                                        .h = H,
                                                        .stride = W * 2},
                                             .data = (const uint8_t *)&cache[slot].raster,
                                             .data_size = sizeof(RASTER)};
        cache[slot].key = key;
    }
    return &cache[slot].image;
}

/* Small immutable RGB565 + alpha planes. No decode or cache eviction when the
 * jaw moves. Keep a stable image descriptor per frame for the LVGL renderer. */
extern const uint8_t ces_pet_bill[];
extern const uint32_t ces_pet_bill_len;
const lv_image_dsc_t *ces_pet_bill_frame(unsigned aperture)
{
    enum { BYTES = PET_BILL_SIZE * PET_BILL_SIZE * 3 };
    static lv_image_dsc_t frames[PET_BILL_FRAMES];
    if (aperture >= PET_BILL_FRAMES || ces_pet_bill_len != PET_BILL_FRAMES * BYTES) return NULL;
    lv_image_dsc_t *img = &frames[aperture];
    if (!img->data) {
        img->header.magic = LV_IMAGE_HEADER_MAGIC;
        img->header.cf = LV_COLOR_FORMAT_RGB565A8;
        img->header.w = img->header.h = PET_BILL_SIZE;
        img->header.stride = PET_BILL_SIZE * 2;
        img->data = ces_pet_bill + aperture * BYTES;
        img->data_size = BYTES;
    }
    return img;
}

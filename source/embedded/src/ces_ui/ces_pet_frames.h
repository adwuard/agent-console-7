#pragma once
#include "lvgl.h"

typedef enum {
    PET_REST,
    PET_TALK,
    PET_WIDE,
    PET_BLINK,
    PET_LISTEN,
    PET_THINK,
    PET_LEAP,
    PET_HUG,
    PET_SLEEP,
    PET_STEP_A,
    PET_PASS,
    PET_STEP_B,
    /* Per-costume expression and story sheets, in row order. */
    PET_WINK,
    PET_LAUGH,
    PET_HEART,
    PET_FROWN,
    PET_STOMP,
    PET_TEARS,
    PET_SOB,
    PET_GASP,
    PET_SHRUG,
    PET_COOL,
    PET_SILLY,
    PET_YAWN,
    PET_PARASOL,
    PET_UMBRELLA,
    PET_PINWHEEL,
    PET_WHISK,
    PET_TRAY,
    PET_BITE,
    PET_WRITE,
    PET_CHECK,
    PET_READ,
    PET_BUBBLE,
    PET_DETECTIVE,
    PET_STAR,
    /* Shared changing-room strip must remain last. */
    PET_SURPRISE,
    PET_HIDE,
    PET_PEEK,
    PET_FRAMES
} CES_PET_POSE;

#define PET_SUITS 3
#define PET_BILL_FRAMES 32
#define PET_BILL_SIZE 64
const lv_image_dsc_t *ces_pet_bill_frame(unsigned aperture);
const lv_image_dsc_t *ces_pet_frame(unsigned suit, CES_PET_POSE pose, bool left);
extern const lv_image_dsc_t ces_art_pet_classic, ces_art_pet_lobster, ces_art_pet_panda;
extern const lv_image_dsc_t ces_art_pet_cookie, ces_art_pet_heart, ces_art_pet_pool, ces_art_pet_shadow;
extern const lv_image_dsc_t ces_art_pet_spark, ces_art_pet_temper;

#pragma once

#include "ces_pet_frames.h"

/* The first group corresponds to the SDK's named emotions. Local stories
 * use the same timeline player, without going through the voice agent. */
typedef enum {
    CUE_NONE,
    CUE_HAPPY,
    CUE_LAUGH,
    CUE_FUNNY,
    CUE_SAD,
    CUE_ANGRY,
    CUE_SCARED,
    CUE_LOVE,
    CUE_SHY,
    CUE_SURPRISE,
    CUE_SHOCK,
    CUE_THINK,
    CUE_WINK,
    CUE_COOL,
    CUE_RELAX,
    CUE_TASTY,
    CUE_KISS,
    CUE_PROUD,
    CUE_SLEEP,
    CUE_SILLY,
    CUE_PUZZLE,
    CUE_RAIN,
    CUE_BREEZE,
    CUE_BAKE,
    CUE_NOTES,
    CUE_BOOK,
    CUE_BUBBLES,
    CUE_STAR,
    CUE_SEARCH,
    CUE_COUNT
} CES_PET_CUE;

typedef enum {
    FX_NONE,
    FX_SPARKS,
    FX_HEARTS,
    FX_PUFF,
    FX_DRIZZLE,
    FX_ALERT,
    FX_QUESTION,
    FX_BUBBLES,
    FX_DOZE,
    FX_DOTS
} CES_PET_EFFECT;

typedef struct {
    CES_PET_POSE pose;
    CES_PET_EFFECT effect;
    int rise, sway;
} CES_PET_SAMPLE;

CES_PET_CUE ces_pet_cue(const char *name);
CES_PET_EFFECT ces_pet_accent(CES_PET_CUE cue);
bool ces_pet_sample(CES_PET_CUE cue, uint32_t ms, bool reduced, CES_PET_SAMPLE *sample);

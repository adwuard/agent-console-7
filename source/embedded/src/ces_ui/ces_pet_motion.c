/* Authored pose timing. Each beat specifies its duration and a small physical
 * movement. Sampling an absolute time also works when a display frame is late. */
#include "ces_pet_motion.h"
#include <math.h>
#include <strings.h>

typedef enum { STILL, NOD, HOP, HUFF, BOUNCE, SWAY, SHIVER, SINK } MOVE;
typedef struct {
    uint16_t ms;
    uint8_t pose, move;
} BEAT;

typedef struct {
    const char *name;
    CES_PET_EFFECT accent;
    CES_PET_POSE still;
    BEAT beats[6];
} STORY;

#define B(p, t, m) {t, PET_##p, m}
static const STORY stories[CUE_COUNT] = {
    [CUE_HAPPY] = {"HAPPY",
                   FX_SPARKS,
                   PET_WINK,
                   {B(BLINK, 160, NOD), B(WINK, 460, SWAY), B(LEAP, 520, HOP), B(HUG, 580, BOUNCE)}},
    [CUE_LAUGH] = {"LAUGHING",
                   FX_SPARKS,
                   PET_LAUGH,
                   {B(TALK, 220, STILL), B(LAUGH, 700, BOUNCE), B(BLINK, 180, NOD), B(LAUGH, 740, BOUNCE),
                    B(WINK, 440, SWAY)}},
    [CUE_FUNNY] = {"FUNNY",
                   FX_SPARKS,
                   PET_SILLY,
                   {B(GASP, 300, NOD), B(SILLY, 560, SWAY), B(LAUGH, 840, BOUNCE), B(WINK, 480, SWAY)}},
    [CUE_SAD] = {"SAD",
                 FX_DRIZZLE,
                 PET_TEARS,
                 {B(BLINK, 200, SINK), B(TEARS, 760, NOD), B(SOB, 700, SHIVER), B(TEARS, 620, SINK),
                  B(BLINK, 320, NOD)}},
    [CUE_ANGRY] = {"ANGRY",
                   FX_PUFF,
                   PET_FROWN,
                   {B(FROWN, 540, HUFF), B(STOMP, 330, HOP), B(FROWN, 230, NOD), B(STOMP, 340, HOP),
                    B(FROWN, 760, HUFF)}},
    [CUE_SCARED] = {"FEARFUL",
                    FX_ALERT,
                    PET_GASP,
                    {B(GASP, 340, HOP), B(TEARS, 680, SHIVER), B(SOB, 540, SHIVER), B(LISTEN, 500, SWAY)}},
    [CUE_LOVE] = {"LOVING", FX_HEARTS, PET_HEART, {B(HUG, 400, NOD), B(HEART, 1240, SWAY), B(WINK, 460, BOUNCE)}},
    [CUE_SHY] = {"EMBARRASSED",
                 FX_HEARTS,
                 PET_HUG,
                 {B(GASP, 260, NOD), B(HUG, 760, SHIVER), B(BLINK, 260, SINK), B(WINK, 520, SWAY)}},
    [CUE_SURPRISE] = {"SURPRISE",
                      FX_ALERT,
                      PET_GASP,
                      {B(BLINK, 120, NOD), B(GASP, 420, HOP), B(GASP, 450, STILL), B(LISTEN, 540, SWAY)}},
    [CUE_SHOCK] = {"SHOCKED",
                   FX_ALERT,
                   PET_GASP,
                   {B(GASP, 420, HOP), B(BLINK, 160, SINK), B(GASP, 840, SHIVER), B(SHRUG, 600, NOD)}},
    [CUE_THINK] = {"THINKING",
                   FX_DOTS,
                   PET_THINK,
                   {B(LISTEN, 420, SWAY), B(THINK, 800, NOD), B(DETECTIVE, 640, SWAY), B(WINK, 400, BOUNCE)}},
    [CUE_WINK] = {"WINK",
                  FX_SPARKS,
                  PET_WINK,
                  {B(LISTEN, 300, NOD), B(WINK, 780, SWAY), B(BLINK, 180, NOD), B(WINK, 500, BOUNCE)}},
    [CUE_COOL] = {"COOL",
                  FX_SPARKS,
                  PET_COOL,
                  {B(THINK, 420, NOD), B(BLINK, 160, SINK), B(COOL, 1280, SWAY), B(WINK, 420, NOD)}},
    [CUE_RELAX] = {"RELAXED", FX_BUBBLES, PET_BLINK, {B(BLINK, 740, SWAY), B(HUG, 740, NOD), B(BLINK, 520, SINK)}},
    [CUE_TASTY] = {"DELICIOUS", FX_HEARTS, PET_BITE, {B(TRAY, 560, NOD), B(BITE, 820, BOUNCE), B(HUG, 660, SWAY)}},
    [CUE_KISS] = {"KISSY", FX_HEARTS, PET_WINK, {B(WINK, 460, NOD), B(HEART, 680, BOUNCE), B(HUG, 520, SWAY)}},
    [CUE_PROUD] = {"CONFIDENT",
                   FX_SPARKS,
                   PET_COOL,
                   {B(THINK, 340, NOD), B(CHECK, 720, BOUNCE), B(COOL, 920, SWAY)}},
    [CUE_SLEEP] = {"SLEEP",
                   FX_DOZE,
                   PET_SLEEP,
                   {B(BLINK, 320, SINK), B(YAWN, 800, NOD), B(BLINK, 220, SINK), B(SLEEP, 1300, STILL)}},
    [CUE_SILLY] = {"SILLY",
                   FX_BUBBLES,
                   PET_SILLY,
                   {B(SHRUG, 340, NOD), B(SILLY, 940, SWAY), B(LAUGH, 680, BOUNCE)}},
    [CUE_PUZZLE] = {"CONFUSED",
                    FX_QUESTION,
                    PET_SHRUG,
                    {B(LISTEN, 420, SWAY), B(THINK, 520, NOD), B(SHRUG, 900, SWAY), B(BLINK, 160, NOD)}},
    [CUE_RAIN] = {NULL,
                  FX_DRIZZLE,
                  PET_UMBRELLA,
                  {B(PARASOL, 780, SWAY), B(GASP, 240, NOD), B(UMBRELLA, 1540, SWAY), B(PARASOL, 480, NOD)}},
    [CUE_BREEZE] = {NULL,
                    FX_SPARKS,
                    PET_PINWHEEL,
                    {B(LISTEN, 380, SWAY), B(PINWHEEL, 1220, SWAY), B(WINK, 400, BOUNCE), B(COOL, 780, NOD)}},
    [CUE_BAKE] = {NULL,
                  FX_SPARKS,
                  PET_TRAY,
                  {B(WHISK, 1000, BOUNCE), B(BLINK, 180, NOD), B(TRAY, 900, SWAY), B(BITE, 920, BOUNCE),
                   B(HUG, 520, SWAY)}},
    [CUE_NOTES] = {NULL,
                   FX_SPARKS,
                   PET_CHECK,
                   {B(THINK, 420, NOD), B(WRITE, 1080, HUFF), B(CHECK, 1080, BOUNCE), B(WINK, 420, NOD)}},
    [CUE_BOOK] = {NULL,
                  FX_DOTS,
                  PET_READ,
                  {B(READ, 1260, SWAY), B(THINK, 520, NOD), B(READ, 720, NOD), B(YAWN, 640, SINK)}},
    [CUE_BUBBLES] = {NULL,
                     FX_BUBBLES,
                     PET_BUBBLE,
                     {B(BUBBLE, 1320, SWAY), B(GASP, 440, NOD), B(LEAP, 480, HOP), B(LAUGH, 640, BOUNCE)}},
    [CUE_STAR] = {NULL,
                  FX_SPARKS,
                  PET_STAR,
                  {B(THINK, 520, SWAY), B(GASP, 340, HOP), B(STAR, 1440, SWAY), B(HEART, 760, NOD)}},
    [CUE_SEARCH] = {NULL,
                    FX_QUESTION,
                    PET_DETECTIVE,
                    {B(THINK, 420, NOD), B(DETECTIVE, 1120, SWAY), B(SHRUG, 580, SWAY), B(SILLY, 560, BOUNCE)}},
};
#undef B

CES_PET_CUE ces_pet_cue(const char *name)
{
    if (!name || !*name) return CUE_NONE;
    for (unsigned i = 1; i < CUE_COUNT; i++)
        if (stories[i].name && !strcasecmp(stories[i].name, name)) return (CES_PET_CUE)i;
    if (!strcasecmp(name, "ANNOYED")) return CUE_ANGRY;
    if (!strcasecmp(name, "DISAPPOINTED")) return CUE_SAD;
    if (!strcasecmp(name, "WAKEUP")) return CUE_WINK;
    if (!strcasecmp(name, "TOUCH")) return CUE_LOVE;
    return CUE_NONE;
}

CES_PET_EFFECT ces_pet_accent(CES_PET_CUE cue)
{
    return (unsigned)cue < CUE_COUNT ? stories[cue].accent : FX_NONE;
}

bool ces_pet_sample(CES_PET_CUE cue, uint32_t ms, bool reduced, CES_PET_SAMPLE *out)
{
    if (!out || cue == CUE_NONE || (unsigned)cue >= CUE_COUNT) return false;
    const STORY *s = &stories[cue];
    if (reduced) {
        *out = (CES_PET_SAMPLE){.pose = s->still};
        return ms < 1450;
    }
    for (unsigned i = 0; i < sizeof(s->beats) / sizeof(s->beats[0]); ++i) {
        const BEAT *b = &s->beats[i];
        if (ms >= b->ms) {
            ms -= b->ms;
            continue;
        }
        *out = (CES_PET_SAMPLE){.pose = b->pose, .effect = s->accent};
        float t = (float)ms / b->ms;
        float phase = t * 6.2831853f;
        switch (b->move) {
        case NOD:
            out->rise = -roundf(5 * sinf(phase / 2));
            break;
        case HOP:
            out->rise = roundf((b->pose == PET_LEAP ? 34 : 15) * 4 * t * (1 - t));
            break;
        case HUFF:
            out->rise = roundf(3 * sinf(phase * 2));
            break;
        case BOUNCE:
            out->rise = roundf(8 * fabsf(sinf(phase * 1.5f)));
            break;
        case SWAY:
            out->sway = roundf(7 * sinf(phase));
            break;
        case SHIVER:
            out->sway = roundf(3 * sinf(phase * 5));
            break;
        case SINK:
            out->rise = -roundf(6 * t);
            break;
        case STILL:
            break;
        }
        return true;
    }
    return false;
}

#include "ces_duck.h"

extern const lv_image_dsc_t ces_art_duck_fly, ces_art_duck_ready, ces_art_duck_bonk;
extern const lv_image_dsc_t ces_art_duck_drag, ces_art_duck_grin, ces_art_duck_wink;
extern const lv_image_dsc_t ces_art_duck_mallet;

/* Tenths of a degree. The mallet graphic has a 36 px handle and 19 px half-height. */
#define CARRY 260
#define RAISED 670

static void sprite(lv_layer_t *layer, const lv_image_dsc_t *art, int x, int y,
                   int angle, int width, int height, int opacity)
{
    lv_draw_image_dsc_t d;
    lv_draw_image_dsc_init(&d);
    d.src = art;
    d.pivot.x = art == &ces_art_duck_mallet ? 52 : art->header.w / 2;
    d.pivot.y = art->header.h / 2;
    d.rotation = (angle + 3600) % 3600;
    d.scale_x = width;
    d.scale_y = height;
    d.opa = opacity;
    d.antialias = true;
    x -= d.pivot.x;
    y -= d.pivot.y;
    lv_area_t a = {x, y, x + art->header.w - 1, y + art->header.h - 1};
    lv_draw_image(layer, &d, &a);
}

/* Short comic rays and a gold contact ring. Leave the button text visible. */
static void burst(lv_layer_t *layer, lv_point_t at, int t)
{
    lv_draw_rect_dsc_t ring;
    lv_draw_rect_dsc_init(&ring);
    ring.radius = LV_RADIUS_CIRCLE;
    ring.bg_opa = LV_OPA_TRANSP;
    ring.border_color = lv_color_hex(0xFFDB51);
    ring.border_width = 4 - t / 80;
    ring.border_opa = 255 - t;
    int r = 6 + 26*t/255;
    lv_area_t a = {at.x-r, at.y-r, at.x+r, at.y+r};
    lv_draw_rect(layer, &ring, &a);

    lv_draw_line_dsc_t ray;
    lv_draw_line_dsc_init(&ray);
    ray.round_start = ray.round_end = 1;
    ray.opa = 255 - t;
    for (int i = 0; i < 8; ++i) {
        int dx = lv_trigo_cos(22 + 45*i);
        int dy = lv_trigo_sin(22 + 45*i);
        int start = r + 4;
        int end = start + (i % 2 ? 13 : 8) * (255 - t) / 255;
        ray.color = lv_color_hex(i % 2 ? 0xFF762C : 0xFFF4B2);
        ray.width = i % 2 ? 5 : 3;
        ray.p1 = (lv_point_precise_t){at.x + dx*start/LV_TRIGO_SIN_MAX, at.y + dy*start/LV_TRIGO_SIN_MAX};
        ray.p2 = (lv_point_precise_t){at.x + dx*end/LV_TRIGO_SIN_MAX, at.y + dy*end/LV_TRIGO_SIN_MAX};
        lv_draw_line(layer, &ray);
    }
}

static int mix(int a, int b, int t)
{
    return a + (b-a)*t/255;
}

static int angle(CES_DUCK_SIDE side, int lift)
{
    return (side.side < 0 ? 1800 : 0) + side.side * side.above * lift;
}

void ces_duck_draw(lv_layer_t *layer, lv_point_t at, const CES_DUCK_POSE *pose)
{
    if (!pose->opacity) return;
    const lv_image_dsc_t *face = &ces_art_duck_fly;
    int t = pose->progress;
    int side = pose->to.side, up = pose->to.above;
    int lift = CARRY, tilt = 0, bounce = 0, squash = 0, size = 256;
    int fly = 255;

    switch (pose->phase) {
    case DUCK_FLY:
        fly = t;
        tilt = -85 * lv_trigo_sin(180*t/255) / LV_TRIGO_SIN_MAX;
        size = 176 + 80*pose->opacity/255;
        break;
    case DUCK_LIFT:
        face = &ces_art_duck_ready;
        lift = mix(CARRY, RAISED, t);
        tilt = 115*t/255;
        bounce = 7*t/255;
        break;
    case DUCK_SWING:
        face = &ces_art_duck_ready;
        lift = mix(RAISED, 0, t);
        tilt = mix(115, -100, t);
        bounce = mix(7, -4, t);
        break;
    case DUCK_IMPACT:
        face = &ces_art_duck_bonk;
        lift = 0;
        tilt = mix(-100, -55, t);
        squash = 34 * lv_trigo_sin(180*t/255) / LV_TRIGO_SIN_MAX;
        bounce = -4;
        burst(layer, at, t);
        break;
    case DUCK_DRAG:
        face = &ces_art_duck_drag;
        lift = 0;
        tilt = -55;
        bounce = -4;
        break;
    case DUCK_BOUNCE: {
        face = &ces_art_duck_grin;
        int spring = lv_trigo_sin(180*t/255);
        lift = CARRY*t/255 + 205*spring/LV_TRIGO_SIN_MAX;
        tilt = mix(-55, 0, t);
        bounce = mix(-4, 0, t) + 9*spring/LV_TRIGO_SIN_MAX;
        break;
    }
    case DUCK_WAIT:
    case DUCK_REST:
        face = t < 45 ? &ces_art_duck_wink : &ces_art_duck_fly;
        bounce = 3 * lv_trigo_sin(720*t/255) / LV_TRIGO_SIN_MAX;
        break;
    case DUCK_FADE:
        face = &ces_art_duck_grin;
        size = mix(256, 100, t);
        break;
    default:
        return;
    }

    /* Move around the contact point when crossing an edge, never flip the face.
     * At impact the rubber end, not the duck's centre, is on the control. */
    int sx = mix(pose->from.side*36, side*36, fly);
    int sy = mix(-pose->from.above*19, -up*19, fly);
    int hand_x = at.x + sx*size/256;
    int hand_y = at.y + sy*size/256 - up*LV_MAX(0, bounce)/2;
    int head_x = hand_x + sx*30*size/(36*256);
    int head_y = hand_y + sy*26*size/(19*256) - up*bounce;
    int start = angle(pose->from, CARRY), end = angle(pose->to, lift);
    if (fly < 255 && pose->from.side != side) {
        /* Carry the mallet around the chin or tuft when changing hands.
         * A straight interpolation would pass the fist across the eyes. */
        bool below = pose->from.above > 0 && up > 0;
        if (below) {
            if (side < 0) end -= 3600;
            else start -= 3600;
        }
        int clearance = pose->from.above == up ? 14 : 42;
        int arc = clearance * lv_trigo_sin(180*fly/255) / LV_TRIGO_SIN_MAX;
        hand_y += below ? arc : -arc;
    }
    int swing = mix(start, end, fly);
    sprite(layer, face, head_x, head_y, tilt*side*up, size+squash/2, size-squash, pose->opacity);
    sprite(layer, &ces_art_duck_mallet, hand_x, hand_y, swing, size, size, pose->opacity);
}

/** A single non-interactive pointer above the kiosk. All timing uses LVGL ticks. */
#include "ces_cursor.h"
#include "ces_duck.h"
#include "ces_settings.h"
#include "ces_theme.h"
#include "ces_ui.h"
#include <string.h>

#define HOLD_MS 3000
#define FADE_MS 320
#define LIFT_MS 340
#define SWING_MS 180
#define IMPACT_MS 180
#define REBOUND_MS 300
#define CAPACITY 48

typedef struct {
    lv_obj_t *target;
    CES_CURSOR_FIND find;
    bool (*busy)(void);
    CES_CURSOR_CB clicked, preview;
    int value;
    void (*render)(const void *);
    void *state;
} STEP;

static struct {
    lv_obj_t *mascot;
    lv_timer_t *timer;
    void (*interrupt)(void);
    STEP queue[CAPACITY];
    unsigned head, count;
    CES_DUCK_POSE duck;
    uint32_t since, duration;
    lv_point_t from, pos;
    int start_value, initial_opa;
    bool pressed;
} cursor;

static void draw(lv_event_t *e)
{
    lv_area_t a;
    lv_obj_get_coords(cursor.mascot, &a);
    lv_point_t at = {a.x1 + CES_DUCK_PAD, a.y1 + CES_DUCK_PAD};
    ces_duck_draw(lv_event_get_layer(e), at, &cursor.duck);
}

static void phase(CES_DUCK_PHASE next, uint32_t duration)
{
    cursor.duck.phase = next;
    cursor.duck.progress = 0;
    cursor.duration = duration;
    cursor.since = lv_tick_get();
}

static STEP *front(void)
{
    return &cursor.queue[cursor.head];
}

static void pop(void)
{
    lv_free(front()->state);
    cursor.head = (cursor.head + 1) % CAPACITY;
    --cursor.count;
}

static void unpress(void)
{
    if (cursor.pressed && lv_obj_is_valid(front()->target))
        lv_obj_remove_state(front()->target, LV_STATE_PRESSED);
    cursor.pressed = false;
}

static void hide(void)
{
    phase(DUCK_HIDDEN, 0);
    lv_obj_add_flag(cursor.mascot, LV_OBJ_FLAG_HIDDEN);
    lv_timer_pause(cursor.timer);
    cursor.duck.opacity = 0;
}

bool ces_cursor_busy(void)
{
    return cursor.count != 0;
}

void ces_cursor_cancel(void)
{
    if (!cursor.mascot || cursor.duck.phase == DUCK_HIDDEN) return;
    unpress();
    bool pending = cursor.count != 0;
    while (cursor.count) pop();
    hide();
    if (pending) cursor.interrupt();
}

static void touched(lv_event_t *e)
{
    (void)e;
    ces_cursor_cancel();
}

static void apply(const STEP *step)
{
    if (step->preview) step->preview(step->value);
    if (step->clicked) step->clicked(step->value);
    if (step->render) step->render(step->state);
}

static void finish_now(void)
{
    unpress();
    while (cursor.count) {
        apply(front());
        pop();
    }
    hide();
}

/* Read actual coordinates, including panel animations and scroll offsets. */
static lv_point_t aim(const STEP *step)
{
    lv_area_t a;
    lv_obj_get_coords(step->target, &a);
    lv_point_t point = {(a.x1 + a.x2 + 1) / 2, (a.y1 + a.y2 + 1) / 2};
    if (step->preview) {
        lv_obj_get_content_coords(step->target, &a);
        int min = lv_slider_get_min_value(step->target);
        int max = lv_slider_get_max_value(step->target);
        point.x = lv_map(lv_slider_get_value(step->target), min, max, a.x1, a.x2);
    }
    return point;
}

static void next_step(void)
{
    while (cursor.count) {
        STEP *step = front();
        if (step->busy && step->busy()) {
            phase(DUCK_WAIT, 1);
            lv_timer_set_period(cursor.timer, 40);
            lv_timer_resume(cursor.timer);
            return;
        }
        if (step->find) step->target = step->find(step->value);
        if (step->target) {
            lv_obj_update_layout(step->target);
            lv_point_t to = aim(step);
            /* Leave the right-aligned temperature and volume readouts clear
             * throughout a drag. Keep the whole face inside the display. */
            lv_area_t bounds;
            lv_obj_get_coords(step->target, &bounds);
            bool left = step->preview ? bounds.x1 >= CES_DUCK_PAD : to.x > CES_SCREEN_W - CES_DUCK_PAD;
            cursor.duck.from = cursor.duck.to;
            cursor.duck.to.side = left ? -1 : 1;
            cursor.duck.to.above = to.y < 106 ? -1 : 1;
            if (!cursor.duck.opacity) {
                cursor.duck.from = cursor.duck.to;
                cursor.pos = (lv_point_t){CES_ORB_CX, CES_ORB_CY};
                lv_obj_set_pos(cursor.mascot, cursor.pos.x - CES_DUCK_PAD, cursor.pos.y - CES_DUCK_PAD);
                lv_obj_remove_flag(cursor.mascot, LV_OBJ_FLAG_HIDDEN);
            }
            cursor.from = cursor.pos;
            cursor.initial_opa = cursor.duck.opacity;
            int distance = LV_ABS(to.x - cursor.pos.x) + LV_ABS(to.y - cursor.pos.y);
            phase(DUCK_FLY, LV_CLAMP(320, 280 + distance / 2, 720));
            lv_timer_set_period(cursor.timer, 16);
            lv_timer_resume(cursor.timer);
            lv_timer_ready(cursor.timer);
            return;
        }
        apply(step);
        pop();
    }
    if (cursor.duck.phase != DUCK_HIDDEN) {
        phase(DUCK_REST, HOLD_MS);
        lv_timer_set_period(cursor.timer, 40);
        lv_timer_reset(cursor.timer);
    }
}

static void release(STEP *step)
{
    unpress();
    if (step->clicked) step->clicked(step->value);
    step->clicked = NULL;
    step->preview = NULL;
    /* Show the result as the hammer lifts, not after its whole rebound. */
    if (cursor.count > 1 && cursor.queue[(cursor.head + 1) % CAPACITY].render) {
        pop();
        apply(front());
        front()->render = NULL;
    }
    phase(DUCK_BOUNCE, REBOUND_MS);
}

static void tick(lv_timer_t *timer)
{
    if (!ces_ui_can_navigate()) {
        ces_cursor_cancel();
        return;
    }
    if (ces_settings_reduce_motion()) {
        finish_now();
        return;
    }
    STEP *step = front();
    uint32_t elapsed = lv_tick_elaps(cursor.since);
    int t = elapsed >= cursor.duration ? 255 : (int)(255 * elapsed / cursor.duration);
    int ease = t * t * (765 - 2 * t) / (255 * 255);
    CES_DUCK_POSE *duck = &cursor.duck;
    if (duck->phase >= DUCK_FLY && duck->phase <= DUCK_DRAG) {
        if (!lv_obj_is_valid(step->target) || !lv_obj_is_visible(step->target)) {
            ces_cursor_cancel();
            return;
        }
        if (duck->phase != DUCK_FLY) cursor.pos = aim(step);
    }
    duck->progress = ease;
    switch (duck->phase) {
    case DUCK_FLY: {
        lv_point_t to = aim(step);
        duck->opacity = cursor.initial_opa + (255 - cursor.initial_opa) * LV_MIN(260, elapsed) / 260;
        int dx = to.x - cursor.from.x, dy = to.y - cursor.from.y;
        int bend = ease * (255 - ease);
        cursor.pos.x = cursor.from.x + dx * ease / 255 + dy * bend / 400000;
        cursor.pos.y = cursor.from.y + dy * ease / 255 - LV_ABS(dx) * bend / 400000;
        if (t == 255) phase(DUCK_LIFT, LIFT_MS);
        break;
    }
    case DUCK_LIFT:
        if (t == 255) phase(DUCK_SWING, SWING_MS);
        break;
    case DUCK_SWING:
        duck->progress = t*t/255; /* Accelerate into the hit. */
        if (t == 255) {
            cursor.pressed = !lv_obj_has_state(step->target, LV_STATE_PRESSED);
            if (cursor.pressed) lv_obj_add_state(step->target, LV_STATE_PRESSED);
            phase(DUCK_IMPACT, IMPACT_MS);
        }
        break;
    case DUCK_IMPACT:
        duck->progress = t;
        if (t == 255 && !step->preview) release(step);
        else if (t == 255) {
            cursor.start_value = lv_slider_get_value(step->target);
            phase(DUCK_DRAG, 540 + LV_MIN(620, 4 * LV_ABS(step->value - cursor.start_value)));
        }
        break;
    case DUCK_DRAG:
        step->preview(cursor.start_value + (step->value - cursor.start_value) * ease / 255);
        cursor.pos = aim(step);
        if (t == 255) release(step);
        break;
    case DUCK_BOUNCE:
        if (t == 255) {
            pop();
            next_step();
        }
        break;
    case DUCK_WAIT:
        if (!step->busy()) next_step();
        return;
    case DUCK_REST:
        duck->progress = t;
        if (t == 255) {
            phase(DUCK_FADE, FADE_MS);
            lv_timer_set_period(timer, 16);
        }
        break;
    case DUCK_FADE:
        duck->opacity = 255 - ease;
        if (t == 255) {
            hide();
            return;
        }
        break;
    case DUCK_HIDDEN:
        return;
    }
    lv_obj_set_pos(cursor.mascot, cursor.pos.x - CES_DUCK_PAD, cursor.pos.y - CES_DUCK_PAD);
    lv_obj_invalidate(cursor.mascot);
}

void ces_cursor_init(void (*on_interrupt)(void))
{
    cursor.interrupt = on_interrupt;
    cursor.mascot = lv_obj_create(lv_layer_sys());
    lv_obj_remove_style_all(cursor.mascot);
    lv_obj_remove_flag(cursor.mascot, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(cursor.mascot, LV_OBJ_FLAG_HIDDEN | LV_OBJ_FLAG_FLOATING);
    lv_obj_set_size(cursor.mascot, CES_DUCK_PAD * 2, CES_DUCK_PAD * 2);
    lv_obj_add_event_cb(cursor.mascot, draw, LV_EVENT_DRAW_MAIN, NULL);
    cursor.timer = lv_timer_create(tick, 16, NULL);
    lv_timer_pause(cursor.timer);
    for (lv_indev_t *dev = lv_indev_get_next(NULL); dev; dev = lv_indev_get_next(dev))
        if (lv_indev_get_type(dev) == LV_INDEV_TYPE_POINTER)
            lv_indev_add_event_cb(dev, touched, LV_EVENT_PRESSED, NULL);
}

static void enqueue(STEP step)
{
    if (cursor.count == CAPACITY) finish_now();
    if (!cursor.timer || ces_settings_reduce_motion()) {
        if (cursor.count) finish_now();
        apply(&step);
        lv_free(step.state);
        return;
    }
    cursor.queue[(cursor.head + cursor.count) % CAPACITY] = step;
    if (++cursor.count == 1) next_step();
}

void ces_cursor_tap(lv_obj_t *target, CES_CURSOR_CB clicked, int value)
{
    enqueue((STEP){.target = target, .clicked = clicked, .value = value});
}

void ces_cursor_find(CES_CURSOR_FIND find, CES_CURSOR_CB clicked, int value)
{
    enqueue((STEP){.find = find, .clicked = clicked, .value = value});
}

void ces_cursor_wait_while(bool (*busy)(void))
{
    enqueue((STEP){.busy = busy});
}

void ces_cursor_drag(lv_obj_t *slider, CES_CURSOR_CB preview, int value)
{
    enqueue((STEP){.target = slider, .preview = preview, .value = value});
}

void ces_cursor_render(void (*render)(const void *), const void *state, size_t size)
{
    void *copy = lv_malloc(size);
    if (!copy) {
        if (cursor.count) finish_now();
        render(state);
        return;
    }
    memcpy(copy, state, size);
    enqueue((STEP){.render = render, .state = copy});
}

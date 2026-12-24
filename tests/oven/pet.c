/* Exercise the production state machine and all packed images on real LVGL. */
#undef NDEBUG
#include <assert.h>
#include "ces_pages.h"
#include "ces_pet.c"
#include "ces_speech.h"

/* Numerical PCM fixtures only. There is no audio device in the LVGL test. */
static void check_energy(void)
{
    enum { WINDOW = 160 };
    int16_t block[24 * WINDOW] = {0};
    block[4] = INT16_MIN;
    ces_speech_reset();
    assert(ces_speech_pcm(block, WINDOW, 0) == 32768);
    assert(ces_speech_energy(0) == 0.f); /* An isolated click is not speech. */

    /* One large speaker write crosses the 32-bit clock wrap. Verify that
     * future emphatic syllables don't leak into earlier quiet windows. */
    uint32_t start = UINT32_MAX - 103;
    for (int i = 0; i < 24 * WINDOW; ++i) {
        int w = i / WINDOW;
        block[i] = w < 3 ? 35 : w < 7 ? 510 : w < 11 ? 2200 : w < 15 ? 9300 : 0;
    }
    ces_speech_reset();
    assert(ces_speech_pcm(block, 24 * WINDOW, start) == 9300);
    assert(ces_speech_energy(start - 1) == 0.f && ces_speech_energy(start + 10) == 0.f);
    float quiet = ces_speech_energy(start + 60);
    float mid = ces_speech_energy(start + 100);
    float strong = ces_speech_energy(start + 140);
    assert(quiet > .06f && quiet < .25f && mid > .4f && mid < .7f && strong > .92f && strong <= 1.f);
    assert(ces_speech_energy(start + 65) > quiet && ces_speech_energy(start + 65) < mid);
    assert(ces_speech_energy(start + 160) < strong && ces_speech_energy(start + 230) < .08f);
    assert(ces_speech_energy(start + 360) == 0.f);
    ces_speech_reset();
    assert(ces_speech_energy(start + 140) == 0.f);

    /* A fragmented window must be identical to a contiguous one. */
    start = 331;
    for (int i = 0; i < 24; ++i) {
        ces_speech_pcm(block + i * WINDOW, 53, start + i * 10);
        ces_speech_pcm(block + i * WINDOW + 53, WINDOW - 53, start + i * 10 + 3);
    }
    assert(ces_speech_energy(start + 60) == quiet);
    assert(ces_speech_energy(start + 100) == mid);
    assert(ces_speech_energy(start + 140) == strong);

    /* A second write arrives while the first is queued at the DAC. */
    ces_speech_reset();
    ces_speech_pcm(block, WINDOW * 8, start);
    ces_speech_pcm(block + 8 * WINDOW, WINDOW * 8, start + 16);
    assert(ces_speech_energy(start + 60) == quiet && ces_speech_energy(start + 140) == strong);
    assert(ces_speech_energy(start + 195) < .25f && ces_speech_energy(start + 280) == 0.f);
    for (int i = 0; i < WINDOW; ++i) block[i] = INT16_MIN;
    for (int i = 0; i < 200; ++i) {
        uint32_t now = start + 500 + i * 10;
        assert(ces_speech_pcm(block, WINDOW, now) == 32768);
        assert(ces_speech_energy(now) > .49f && ces_speech_energy(now) <= 1.f);
    }
    ces_speech_reset();
}

static void check_art(void)
{
    for (int suit = 0; suit < PET_SUITS; suit++) {
        for (int pose = 0; pose < PET_FRAMES; pose++) {
            const lv_image_dsc_t *frame = ces_pet_frame(suit, pose, false);
            assert(frame && frame->header.w == 256 && frame->header.h == 264);
            assert(frame->data_size == 256 * 264 * 3);
            const uint8_t *alpha = frame->data + 256 * 264 * 2;
            assert(alpha[0] == 0 && alpha[128 * 256 + 128] > 128);
        }
        const lv_image_dsc_t *right = ces_pet_frame(suit, PET_STEP_A, false);
        uint16_t row[256];
        memcpy(row, right->data + 100 * 512, sizeof(row));
        const lv_image_dsc_t *left = ces_pet_frame(suit, PET_STEP_A, true);
        const uint16_t *flipped = (const uint16_t *)(left->data + 100 * 512);
        for (int i = 0; i < 256; ++i)
            assert(flipped[i] == row[255 - i]);
    }
    for (unsigned i = 0; i < PET_BILL_FRAMES; ++i) {
        const lv_image_dsc_t *f = ces_pet_bill_frame(i);
        assert(f && f->header.w == PET_BILL_SIZE && f->header.h == PET_BILL_SIZE);
        assert(f->data_size == PET_BILL_SIZE * PET_BILL_SIZE * 3);
        if (i) assert(memcmp(f->data, ces_pet_bill_frame(i - 1)->data, f->data_size) != 0);
    }
    assert(!ces_pet_bill_frame(PET_BILL_FRAMES));
    assert(!ces_pet_frame(PET_SUITS, PET_HUG, false));
    assert(!ces_pet_frame(0, PET_FRAMES, false));
}

static void step(int ms)
{
    lv_tick_inc(ms);
    ces_pet_tick(true, CES_ORB_IDLE, 0);
    lv_timer_handler();
}

static void check_stories(void)
{
    CES_PET_SAMPLE sample;
    assert(!ces_pet_cue(NULL) && !ces_pet_cue("neutral") && !ces_pet_cue("unknown"));
    assert(ces_pet_cue("angry") == CUE_ANGRY && ces_pet_cue("CONFUSED") == CUE_PUZZLE);
    assert(!ces_pet_sample(CUE_NONE, 0, false, &sample));
    assert(!ces_pet_sample(CUE_COUNT, 0, false, &sample));
    for (int cue = 1; cue < CUE_COUNT; ++cue) {
        unsigned changes = 0;
        CES_PET_POSE last = PET_FRAMES;
        for (int t = 0; t <= 4000; t += 40) {
            if (!ces_pet_sample(cue, t, false, &sample)) break;
            assert(sample.pose < PET_SURPRISE && sample.rise <= 34 && abs(sample.sway) <= 7);
            if (last != sample.pose) ++changes;
            last = sample.pose;
        }
        assert(changes >= 3);
        assert(!ces_pet_sample(cue, 4000, false, &sample));
        assert(ces_pet_sample(cue, 1250, true, &sample));
        assert(!sample.sway && !sample.rise && !sample.effect);
    }
}

static void check_reactions(void)
{
    ces_pet_tick(true, CES_ORB_LISTEN, 0);
    ces_pet_tick(true, CES_ORB_THINK, 0);
    char emotion[] = "ANGRY";
    ces_pet_emotion(emotion);
    memset(emotion, 0, sizeof(emotion));
    ces_pet_tick(true, CES_ORB_SPEAK, .7f);
    assert(pet.pose == PET_REST && pet.bill > PET_BILL_FRAMES / 2 && pet.effect == FX_PUFF);
    ces_pet_tick(true, CES_ORB_SPEAK, 0);
    assert(pet.pose == PET_REST);
    /* The SDK returns to neutral on idle, including after an extended answer. */
    lv_tick_inc(9100);
    ces_pet_tick(true, CES_ORB_SPEAK, .2f);
    ces_pet_emotion("NEUTRAL");
    step(40);
    assert(pet.pose == PET_FROWN);
    ces_pet_emotion("ANGRY");
    step(670);
    assert(pet.pose == PET_STOMP && pet.rise > 0);
    step(1800);
    assert(pet.action == IDLE);
    ces_pet_emotion("sad");
    step(20);
    step(450);
    assert(pet.pose == PET_TEARS);
    step(640);
    assert(pet.pose == PET_SOB);
    ces_pet_tick(true, CES_ORB_LISTEN, 0);
    assert(pet.pose == PET_LISTEN && !pet.effect);
    step(40);
    ces_pages_show(CES_PAGE_OVEN);
    ces_pet_tick(false, CES_ORB_IDLE, 0);
    ces_pages_show(CES_PAGE_CHAT);
    step(40);
    assert(pet.pose == PET_WHISK);
    step(1350);
    assert(pet.pose == PET_TRAY);
    step(980);
    assert(pet.pose == PET_BITE);
    ces_pages_show(CES_PAGE_TODO);
    ces_pet_tick(false, CES_ORB_IDLE, 0);
    ces_pages_show(CES_PAGE_CHAT);
    step(40);
    step(720);
    assert(pet.pose == PET_WRITE);
    step(1100);
    assert(pet.pose == PET_CHECK);
    ces_pages_show(CES_PAGE_WEATHER);
    ces_pet_tick(false, CES_ORB_IDLE, 0);
    ces_pages_show(CES_PAGE_CHAT);
    step(40);
    step(800);
    assert(pet.pose == PET_PINWHEEL);
    step(2500);
    ces_pet_return(CUE_RAIN);
    step(40);
    step(1300);
    assert(pet.pose == PET_UMBRELLA && pet.effect == FX_DRIZZLE);
}

void check_pet(void (*touch)(int, int, bool), void (*advance)(int), bool *reduced, bool *kv_error)
{
    check_energy();
    check_art();
    check_stories();
    lv_obj_t *screen = lv_screen_active();
    lv_obj_t *orb = lv_obj_create(screen);
    ces_pet_create(screen, orb);
    advance(100);
    step(0);
    assert(ces_pet_enabled() && lv_obj_has_flag(orb, LV_OBJ_FLAG_HIDDEN));
    assert(lv_obj_get_y(pet.root) + lv_obj_get_height(pet.root) < CES_USER_Y);
    assert(lv_obj_get_style_bg_opa(pet.root, 0) == LV_OPA_TRANSP);
    touch(CENTER, 193, true);
    step(40);
    assert(pet.pressed && pet.pose == PET_HUG && pet.profile.xp == 1);
    touch(CENTER, 193, false);
    step(400);
    assert(pet.pose == PET_LEAP && pet.rise > 30);
    step(800);
    assert(pet.action == IDLE);

    touch(886, 255, true);
    touch(886, 255, false);
    step(0);
    assert(pet.action == DRESS && pet.pose == PET_BLINK && pet.shown_suit == 0);
    step(200);
    assert(pet.pose == PET_SURPRISE);
    step(300);
    assert(pet.pose == PET_HIDE);
    uint32_t start_ms = pet.start;
    touch(886, 337, true);
    touch(886, 337, false);
    step(360);
    assert(pet.pose == PET_PEEK && pet.start == start_ms);
    step(350);
    assert(pet.pose == PET_HIDE);
    step(300);
    assert(pet.pose == PET_LEAP && pet.shown_suit == 2 && pet.rise > 0);
    step(1000);
    assert(pet.action == IDLE && pet.rise == 0);

    touch(265, 300, true);
    touch(265, 300, false);
    step(350);
    assert(pet.action == WALK && pet.left && pet.x < CENTER);
    step(1100);
    assert(pet.x == MIN_X);
    touch(710, 320, true);
    touch(710, 320, false);
    step(500);
    assert(pet.action == WALK && !pet.left && pet.x > MIN_X);
    step(2000);
    assert(pet.x == MAX_X);
    step(SLEEP_AFTER);
    assert(pet.pose == PET_SLEEP);
    touch(MAX_X, 242, true);
    step(20);
    assert(pet.pose == PET_HUG);
    touch(MAX_X, 242, false);
    step(1200);
    for (int i = 0; i < 3; i++) {
        touch(138, 272, true);
        touch(138, 272, false);
        step(250);
        assert(pet.action == FEED);
        step(1400);
    }
    assert(level() == 2);
    touch(MAX_X, 242, true);
    touch(MAX_X, 242, false);
    step(1200);
    assert(pet.action == JUMP && pet.danced);
    step(1200);
    assert(pet.action == IDLE);
    step(SLEEP_AFTER);
    ces_pet_tick(true, CES_ORB_LISTEN, .5f);
    assert(pet.pose == PET_LISTEN);
    ces_pet_tick(true, CES_ORB_THINK, 0);
    assert(pet.pose == PET_THINK);
    ces_pet_tick(true, CES_ORB_SPEAK, 0.f);
    const lv_image_dsc_t *body = pet.frame;
    for (unsigned i = 0; i < PET_BILL_FRAMES; ++i) {
        ces_pet_tick(true, CES_ORB_SPEAK, (float)i / (PET_BILL_FRAMES - 1));
        assert(pet.pose == PET_REST && pet.frame == body && pet.bill == i);
        advance(20);
    }
    ces_pet_tick(true, CES_ORB_SPEAK, 0.f);
    assert(pet.bill == 0);
    ces_pet_tick(true, CES_ORB_LISTEN, .85f);
    assert(pet.bill == PET_BILL_FRAMES && pet.pose == PET_LISTEN);
    step(40);

    *reduced = true;
    ces_pet_tick(true, CES_ORB_SPEAK, 1.f);
    assert(pet.bill > 0 && pet.bill < PET_BILL_FRAMES / 2 && !pet.rise);
    step(40);
    touch(886, 255, true);
    touch(886, 255, false);
    step(550);
    assert(pet.shown_suit == 1 && pet.pose == PET_HUG && !pet.rise && !pet.fx);
    *kv_error = true;
    assert(!ces_pet_enable(false) && ces_pet_enabled());
    touch(886, 337, true);
    touch(886, 337, false);
    assert(pet.profile.suit == 1);
    *kv_error = false;
    assert(ces_pet_enable(false) && !ces_pet_enabled());
    assert(!lv_obj_has_flag(orb, LV_OBJ_FLAG_HIDDEN));
    assert(lv_obj_has_flag(pet.root, LV_OBJ_FLAG_HIDDEN));
    lv_obj_delete(pet.root);
    ces_pet_create(screen, orb);
    assert(!ces_pet_enabled() && pet.profile.suit == 1 && level() == 2);
    assert(ces_pet_enable(true));
    step(40);
    assert(pet.x == CENTER && pet.shown_suit == 1);
    ces_pet_emotion("HAPPY");
    step(40);
    assert(pet.pose == PET_WINK && !pet.rise && !pet.effect);
    *reduced = false;
    check_reactions();
    touch(CENTER, 205, true);
    step(40);
    assert(pet.pose == PET_HUG && !pet.effect);
    touch(CENTER, 205, false);
    touch(886, 255, true);
    touch(886, 255, false);
    step(40);
    assert(pet.pose == PET_BUBBLE && pet.effect == FX_BUBBLES);
}

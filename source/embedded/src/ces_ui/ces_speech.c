#include "ces_speech.h"
#include <math.h>
#include <stdatomic.h>

/* A single blocking write can contain 256 ms of speech. Keep that timeline,
 * including silences, even when the UI misses one or more display frames. */
enum { STEP_MS = 10, WINDOW = 16 * STEP_MS, SLOTS = 64 };
static _Atomic uint64_t levels[SLOTS]; /* ms : stream : energy (32 : 16 : 16) */
static _Atomic uint32_t published;
static _Atomic uint16_t stream = 1;

typedef struct {
    uint32_t next_ms, count, max_square;
    uint64_t squares;
    uint16_t stream;
    float envelope;
} ANALYZER;

void ces_speech_reset(void)
{
    /* Stop can be requested while the player is still in write(). */
    atomic_fetch_add(&stream, 1);
}

uint32_t ces_speech_pcm(const int16_t *pcm, uint32_t samples, uint32_t now_ms)
{
    static ANALYZER a; /* Only the single speaker writer accesses this state. */
    uint16_t id = atomic_load(&stream);
    int32_t lag = (int32_t)(now_ms - a.next_ms);
    if (a.stream != id || lag > 100 || lag < -90) {
        /* The ALSA buffer holds 64 ms. Re-anchor after an underrun or seek. */
        a = (ANALYZER){.stream = id, .next_ms = now_ms};
    } else if (lag > STEP_MS) {
        a.next_ms = now_ms;
        a.envelope *= expf(-lag / 30.f);
    }

    uint32_t head = atomic_load_explicit(&published, memory_order_relaxed);
    uint32_t peak = 0;
    for (uint32_t i = 0; i < samples; ++i) {
        int32_t v = pcm[i];
        uint32_t mag = v < 0 ? -v : v;
        if (mag > peak) peak = mag;
        uint32_t sq = mag * mag;
        a.squares += sq;
        if (sq > a.max_square) a.max_square = sq;
        if (++a.count != WINDOW) continue;

        /* Trim one outlier, gate the noise floor and compress loud vowels.
         * A quick attack (~14 ms) and softer release (~32 ms) track syllables. */
        float rms = sqrtf((float)(a.squares - a.max_square) / (WINDOW - 1));
        float drive = fmaxf(0.f, rms - 60.f) / 3100.f;
        float target = fminf(1.f, 1.12f * (1.f - expf(-drive)));
        a.envelope += (target - a.envelope) * (target > a.envelope ? .52f : .27f);
        if (a.envelope < .012f && !target) a.envelope = 0.f;
        uint64_t point =
            ((uint64_t)a.next_ms << 32) | ((uint64_t)id << 16) | (uint16_t)(a.envelope * 65535.f + .5f);
        atomic_store_explicit(&levels[head++ % SLOTS], point, memory_order_relaxed);
        a.next_ms += STEP_MS;
        a.count = a.max_square = a.squares = 0;
    }
    atomic_store_explicit(&published, head, memory_order_release);
    return peak;
}

float ces_speech_energy(uint32_t now_ms)
{
    uint16_t id = atomic_load(&stream);
    uint32_t head = atomic_load_explicit(&published, memory_order_acquire);
    float next = 0.f;
    int32_t ahead = 0;
    for (unsigned i = 0; i < SLOTS; i++) {
        uint64_t point = atomic_load_explicit(&levels[--head % SLOTS], memory_order_relaxed);
        if ((uint16_t)(point >> 16) != id) break;
        int32_t age = (int32_t)(now_ms - (uint32_t)(point >> 32));
        float value = (uint16_t)point / 65535.f;
        if (age < 0) {
            next = value;
            ahead = age;
            continue;
        }
        if (age >= 120) return 0.f;
        if (ahead && age - ahead == STEP_MS) return value + (next - value) * age / STEP_MS;
        return age <= STEP_MS ? value : value * expf(-(age - STEP_MS) / 28.f);
    }
    return 0.f;
}

#include "activity.h"

static void clear_history(activity_t *state) {
    state->next = state->count = 0;
    state->limit = LIMIT_UNKNOWN;
}

void activity_reset(activity_t *state) {
    clear_history(state);
    state->last = (gpu_sample_t){0};
    state->primed = false;
    state->gpu = ACTIVITY_UNAVAILABLE;
}

static void classify(activity_t *state) {
    unsigned cpu = 0, gpu = 0, elapsed = 0, capped = 0;
    unsigned used = 0, i = state->next;
    while (used < state->count && elapsed < 1500000) {
        i = i ? i - 1 : ACTIVITY_SAMPLES - 1;
        used++;
        elapsed += state->samples[i].elapsed;
        cpu += state->samples[i].cpu;
        gpu += state->samples[i].gpu;
        capped += state->samples[i].capped;
    }

    if (elapsed < 1000000 || (capped && capped != used)) {
        state->limit = LIMIT_UNKNOWN;
    } else if (capped) {
        state->limit = LIMIT_FPS;
    } else {
        bool was_cpu = state->limit == LIMIT_CPU || state->limit == LIMIT_BOTH;
        bool was_gpu = state->limit == LIMIT_GPU || state->limit == LIMIT_BOTH;
        bool c = cpu >= elapsed * (was_cpu ? ACTIVITY_EXIT : ACTIVITY_ENTER);
        bool g = gpu >= elapsed * (was_gpu ? ACTIVITY_EXIT : ACTIVITY_ENTER);
        state->limit = c ? (g ? LIMIT_BOTH : LIMIT_CPU) : (g ? LIMIT_GPU : LIMIT_NONE);
    }
}

void activity_update(activity_t *state, const gpu_sample_t *sample,
                     const int cpu[4], uint32_t elapsed_us) {
    if (!sample) {
        activity_reset(state);
        return;
    }

    gpu_sample_t prev = state->last;
    bool continuous = state->primed && sample->epoch == prev.epoch;
    state->last = *sample;
    state->primed = true;
    state->gpu = ACTIVITY_UNAVAILABLE;

    // Unsigned subtraction handles one wrap. Reject stale or missed polls.
    uint32_t dt = sample->time_us - prev.time_us;
    if (!continuous || dt < 40000 || dt > 100000 ||
        elapsed_us < dt - 2000 || elapsed_us > dt + 2000) {
        clear_history(state);
        return;
    }

    unsigned busy = 0;
    for (int i = 0; i < 4; ++i) {
        uint32_t delta = sample->busy_us[i] - prev.busy_us[i];
        if (delta > dt) {
            activity_reset(state);
            return;
        }
        busy += delta;
    }
    state->gpu = (busy * 25 + dt / 2) / dt;

    if (!cpu || sample->waiting) {
        clear_history(state);
        return;
    }
    int peak = 0;
    for (int i = 0; i < 4; ++i) {
        if (cpu[i] < 0 || cpu[i] > 100) {
            clear_history(state);
            return;
        }
        if (cpu[i] > peak)
            peak = cpu[i];
    }

    // Peak before averaging follows a thread moving between cores.
    // At most 30 * 100000 * 100 fits in 32 bits.
    unsigned i = state->next;
    state->samples[i].elapsed = dt;
    state->samples[i].cpu = peak * dt;
    state->samples[i].gpu = busy * 25;
    state->samples[i].capped = sample->capped;
    state->next = (i + 1) % ACTIVITY_SAMPLES;
    if (state->count < ACTIVITY_SAMPLES)
        state->count++;
    classify(state);
}

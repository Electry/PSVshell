#include "activity.h"

// Input coverage, units and loss detection are the producer's responsibility.
// Accumulate only after validating the entire batch.
bool gpu_accumulate(gpu_sample_t *s, const gpu_job_t *jobs, unsigned count,
                    uint32_t duration) {
    unsigned start[4] = {0}, end[4] = {0}, total[4] = {0};
    if (!s || (!jobs && count) || !duration || s->source != GPU_JOB_UNION)
        return false;
    for (unsigned i = 0; i < count; ++i) {
        unsigned c = jobs[i].core, a = jobs[i].begin, b = jobs[i].end;
        if (c >= 4 || a >= b || b > duration || a < start[c])
            return false;
        start[c] = a;
        if (b > end[c]) {
            total[c] += b - (a > end[c] ? a : end[c]);
            end[c] = b;
        }
    }
    for (int c = 0; c < 4; ++c)
        s->busy_us[c] += total[c];
    s->time_us += duration;
    return true;
}

static void clear_history(activity_t *s) {
    s->next = s->count = 0;
    s->limit = LIMIT_UNKNOWN;
}

static void unavailable(activity_t *s) {
    s->mask = 0;
    s->source = GPU_NONE;
    s->gpu = s->gpu_peak = ACTIVITY_UNAVAILABLE;
    for (int i = 0; i < 4; ++i)
        s->core[i] = ACTIVITY_UNAVAILABLE;
}

void activity_reset(activity_t *s) {
    clear_history(s);
    unavailable(s);
    s->last = (gpu_sample_t){0};
    s->stale_frames = false;
}

static void classify(activity_t *s, bool complete) {
    // Bounded by 30 * 100000 * 100, including weighted averages.
    unsigned cpu = 0, gpu = 0, avg_cpu = 0, avg_gpu = 0;
    unsigned elapsed = 0, capped = 0, used = 0, i = s->next;
    while (used < s->count && elapsed < 1500000) {
        i = i ? i - 1 : ACTIVITY_SAMPLES - 1;
        used++;
        const load_window_t *w = &s->samples[i];
        elapsed += w->elapsed;
        cpu += w->cpu;
        gpu += w->gpu;
        avg_cpu += w->cpu_avg;
        avg_gpu += w->gpu_avg;
        capped += w->capped;
    }
    if (elapsed < 1000000 || (capped && capped != used)) {
        s->limit = LIMIT_UNKNOWN;
        return;
    }
    bool was_cpu = s->limit == LIMIT_CPU || s->limit == LIMIT_BOTH || s->limit == LIMIT_CPU_ONLY;
    bool was_gpu = s->limit == LIMIT_GPU || s->limit == LIMIT_BOTH;
    // Allow sustained broad pressure two points below the single-core threshold.
    unsigned ct = was_cpu ? ACTIVITY_EXIT : ACTIVITY_ENTER;
    unsigned gt = was_gpu ? ACTIVITY_EXIT : ACTIVITY_ENTER;
    bool c = cpu >= elapsed * ct || avg_cpu + elapsed * 2 >= elapsed * ct;
    bool g = gpu >= elapsed * gt || avg_gpu + elapsed * 2 >= elapsed * gt;
    if (!complete)
        s->limit = c ? LIMIT_CPU_ONLY : LIMIT_UNKNOWN;
    else if (capped)
        s->limit = LIMIT_FPS;
    else
        s->limit = c ? (g ? LIMIT_BOTH : LIMIT_CPU) : (g ? LIMIT_GPU : LIMIT_NONE);
}

void activity_update(activity_t *s, const gpu_sample_t *p, const int cpu[4], uint32_t dt) {
    bool had_gpu = s->mask == ALL_CORES;
    unavailable(s);
    if (dt < 40000 || dt > 100000) {
        activity_reset(s);
        return;
    }
    unsigned sum = 0, peak = 0;
    if (p && (p->source == GPU_BUSY_US || p->source == GPU_JOB_UNION) &&
        p->mask && !(p->mask & ~ALL_CORES)) {
        gpu_sample_t prev = s->last;
        s->last = *p;
        uint32_t span = p->time_us - prev.time_us;
        if (prev.source != p->source || prev.epoch != p->epoch ||
            span < 40000 || span > 100000 || dt < span - 2000 || dt > span + 2000) {
            clear_history(s);
            return;
        }
        dt = span;
        for (int i = 0; i < 4; ++i) {
            unsigned bit = 1u << i;
            if (!(prev.mask & p->mask & bit))
                continue;
            uint32_t delta = p->busy_us[i] - prev.busy_us[i];
            if (delta > dt) {
                s->last.mask &= ~bit;
                continue;
            }
            s->core[i] = (delta * 100 + dt / 2) / dt;
            s->mask |= bit;
            sum += delta;
            if (delta > peak) peak = delta;
        }
        if (s->mask) s->source = p->source;
        if (s->mask == ALL_CORES) {
            s->gpu = (sum * 25 + dt / 2) / dt;
            s->gpu_peak = (peak * 100 + dt / 2) / dt;
        }
    } else {
        s->last = (gpu_sample_t){0};
    }

    bool complete = s->mask == ALL_CORES;
    if (had_gpu != complete)
        clear_history(s);
    if (!cpu || s->stale_frames || (p && p->waiting)) {
        clear_history(s);
        return;
    }
    int max_cpu = 0, total = 0;
    for (int i = 0; i < 4; ++i) {
        if (cpu[i] < 0 || cpu[i] > 100) {
            clear_history(s);
            return;
        }
        total += cpu[i];
        if (cpu[i] > max_cpu) max_cpu = cpu[i];
    }
    s->samples[s->next] = (load_window_t){
        .elapsed = dt, .cpu = max_cpu * dt, .cpu_avg = total * dt / 4,
        .gpu = peak * 100, .gpu_avg = sum * 25, .capped = complete && p->capped
    };
    s->next = (s->next + 1) % ACTIVITY_SAMPLES;
    if (s->count < ACTIVITY_SAMPLES) s->count++;
    classify(s, complete);
}

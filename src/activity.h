#ifndef PSVS_ACTIVITY_H
#define PSVS_ACTIVITY_H

#include <stdint.h>
#include <stdbool.h>

#define ACTIVITY_SAMPLES 30
#define ACTIVITY_UNAVAILABLE (-1)

#ifndef ACTIVITY_ENTER
#define ACTIVITY_ENTER 92
#endif
#ifndef ACTIVITY_EXIT
#define ACTIVITY_EXIT 86
#endif
#if ACTIVITY_ENTER > 100 || ACTIVITY_EXIT < 1 || ACTIVITY_EXIT >= ACTIVITY_ENTER
#error Invalid saturation thresholds
#endif

typedef enum {
    LIMIT_UNKNOWN, LIMIT_NONE, LIMIT_CPU, LIMIT_GPU, LIMIT_BOTH, LIMIT_FPS
} limit_t;

// Coherent cumulative microseconds. Each core counts the union of its
// execution intervals across all pipelines. Never sum overlapping jobs.
typedef struct {
    uint32_t time_us;
    uint32_t busy_us[4];
    uint32_t epoch; // changes on reset, power transition or discontinuity
    bool capped;    // independent proof of a frame limiter blocking progress
    bool waiting;   // known synchronization ambiguity
} gpu_sample_t;

typedef struct {
    gpu_sample_t last;
    bool primed;
    struct {
        uint32_t elapsed, cpu, gpu;
        bool capped;
    } samples[ACTIVITY_SAMPLES];
    unsigned next, count;
    int gpu;
    limit_t limit;
} activity_t;

void activity_reset(activity_t *state);
void activity_update(activity_t *state, const gpu_sample_t *sample,
                     const int cpu[4], uint32_t elapsed_us);

#endif

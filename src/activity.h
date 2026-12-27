#ifndef PSVS_ACTIVITY_H
#define PSVS_ACTIVITY_H

#include <stdint.h>
#include <stdbool.h>

#define ACTIVITY_SAMPLES 30
#define ACTIVITY_UNAVAILABLE (-1)
#define ALL_CORES 15u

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
    LIMIT_UNKNOWN, LIMIT_NONE, LIMIT_CPU, LIMIT_GPU, LIMIT_BOTH, LIMIT_FPS,
    LIMIT_CPU_ONLY
} limit_t;

typedef enum { GPU_NONE, GPU_BUSY_US, GPU_JOB_UNION } gpu_source_t;

// Coherent cumulative wall microseconds. Only complete, validated coverage
// may set a bit. A provider must change epoch across power or clock resets.
typedef struct {
    uint32_t time_us, busy_us[4], epoch;
    unsigned mask;
    gpu_source_t source;
    bool capped, waiting;
} gpu_sample_t;

typedef struct {
    uint32_t elapsed;
    unsigned cpu, cpu_avg, gpu, gpu_avg;
    bool capped;
} load_window_t;

typedef struct {
    gpu_sample_t last;
    load_window_t samples[ACTIVITY_SAMPLES];
    unsigned next, count, mask;
    int core[4], gpu, gpu_peak;
    gpu_source_t source;
    limit_t limit;
    bool stale_frames;
} activity_t;

// Sorted, clipped [begin,end) jobs in one interval, relative to its start.
typedef struct { unsigned core, begin, end; } gpu_job_t;
bool gpu_accumulate(gpu_sample_t *s, const gpu_job_t *jobs, unsigned count,
                    uint32_t duration);
void activity_reset(activity_t *state);
void activity_update(activity_t *state, const gpu_sample_t *sample,
                     const int cpu[4], uint32_t elapsed_us);

#endif

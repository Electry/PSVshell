#include <assert.h>
#include <stdio.h>
#include "../src/activity.h"

static activity_t a;
static gpu_sample_t s;
static int cores[4];

static void start(void) {
    activity_reset(&a);
    s = (gpu_sample_t){0};
    activity_update(&a, &s, cores, 50000);
    assert(a.gpu == ACTIVITY_UNAVAILABLE && a.limit == LIMIT_UNKNOWN);
}

static void run(int n, int cpu, int gpu) {
    for (int i = 0; i < n; ++i) {
        s.time_us += 50000;
        for (int j = 0; j < 4; ++j) {
            cores[j] = j == i % 4 ? cpu : 0;
            s.busy_us[j] += gpu * 500;
        }
        activity_update(&a, &s, cores, 50000);
    }
}

int main(void) {
    start();
    run(19, 0, 0);
    assert(a.gpu == 0 && a.limit == LIMIT_UNKNOWN);
    run(1, 0, 0);
    assert(a.limit == LIMIT_NONE);
    run(30, 98, 54);
    assert(a.gpu == 54 && a.limit == LIMIT_CPU);
    run(30, 89, 89);
    assert(a.limit == LIMIT_CPU);
    run(30, 85, 100);
    assert(a.gpu == 100 && a.limit == LIMIT_GPU);
    run(30, 92, 92);
    assert(a.limit == LIMIT_BOTH);
    run(30, 0, 0);
    assert(a.limit == LIMIT_NONE);
    s.capped = true;
    run(1, 10, 10);
    assert(a.limit == LIMIT_UNKNOWN);
    run(29, 10, 10);
    assert(a.limit == LIMIT_FPS);
    s.waiting = true;
    run(1, 100, 100);
    assert(a.limit == LIMIT_UNKNOWN);

    // Two concurrently busy cores, including overlapped vertex and
    // fragment execution already unioned by the source.
    start();
    s.time_us = 50000;
    s.busy_us[0] = s.busy_us[1] = 50000;
    activity_update(&a, &s, cores, 50000);
    assert(a.gpu == 50);
    s.time_us += 50000;
    s.busy_us[2] += 50001;
    activity_update(&a, &s, cores, 50000);
    assert(a.gpu == ACTIVITY_UNAVAILABLE);

    activity_reset(&a);
    s.time_us = UINT32_MAX - 1000;
    for (int j = 0; j < 4; ++j)
        s.busy_us[j] = UINT32_MAX - 200;
    activity_update(&a, &s, cores, 50000);
    run(1, 0, 75);
    assert(a.gpu == 75);

    // A clock change needing reconfiguration breaks continuity.
    ++s.epoch;
    run(1, 99, 100);
    assert(a.gpu == ACTIVITY_UNAVAILABLE && a.limit == LIMIT_UNKNOWN);
    run(20, 99, 100);
    assert(a.limit == LIMIT_BOTH);
    s.busy_us[0] = 0;
    run(1, 0, 0);
    assert(a.gpu == ACTIVITY_UNAVAILABLE && a.limit == LIMIT_UNKNOWN);
    run(2, 0, 50);
    assert(a.gpu == 50);
    activity_update(&a, NULL, cores, 50000);
    assert(a.gpu == ACTIVITY_UNAVAILABLE && a.limit == LIMIT_UNKNOWN);
    run(1, 0, 0);
    assert(a.gpu == ACTIVITY_UNAVAILABLE);
    run(30, 99, 20);
    assert(a.limit == LIMIT_CPU);
    run(1, 101, 20);
    assert(a.limit == LIMIT_UNKNOWN && a.gpu == 20);

    // Suspend, resume, duplicate timestamp and inconsistent host clock.
    s.time_us += 2000000;
    activity_update(&a, &s, cores, 2000000);
    assert(a.gpu == ACTIVITY_UNAVAILABLE);
    activity_reset(&a);
    run(1, 10, 80);
    assert(a.gpu == ACTIVITY_UNAVAILABLE);
    run(1, 10, 80);
    assert(a.gpu == 80);
    activity_update(&a, &s, cores, 0);
    assert(a.gpu == ACTIVITY_UNAVAILABLE);
    s.time_us += 50000;
    activity_update(&a, &s, cores, 60000);
    assert(a.gpu == ACTIVITY_UNAVAILABLE);
    // Slower polling must not keep stale busy samples for three seconds.
    start();
    run(30, 98, 100);
    for (int i = 0; i < 15; ++i) {
        s.time_us += 100000;
        activity_update(&a, &s, (int[4]){0}, 100000);
    }
    assert(a.limit == LIMIT_NONE);
    // Exhaust all whole percentages across a wrap of the history ring.
    for (int i = 0; i <= 100; ++i) {
        run(1, 0, i);
        assert(a.gpu == i);
    }
    puts("activity tests passed");
}

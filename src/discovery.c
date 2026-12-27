#include <vitasdkkern.h>
#include <taihen.h>
#include <stdio.h>
#include <stdbool.h>
#include "main.h"

int module_get_export_func(SceUID pid, const char *module, uint32_t library,
                           uint32_t nid, uintptr_t *address);

// Only the worker writes this report. No file handles or module pointers persist.
static char report[4096];
static size_t used;
static unsigned captures;

#define LOG(...) do { \
    size_t room = sizeof(report) - used; \
    int n = snprintf(report + used, room, __VA_ARGS__); \
    if (n < 0 || (size_t)n >= room) return "REPORT FULL"; \
    used += n; \
} while (0)

const char *psvs_discover(void) {
    static const struct {
        const char *name;
        uint32_t library, nid;
    } probes[] = {
        {"SceGpuEs4", 0x54802381, 0x14ECCFCD}, // lockup dump
        {"SceGpuEs4", 0x54802381, 0x8FB57186}, // services misc
        {"SceGpuEs4", 0x54802381, 0x990338F6}, // trace clocks
        {"SceGpuEs4", 0x54802381, 0xC0C73C1B}, // trace directory
        {"SceGpuEs4", 0x6EC1443D, 0xCA19ABCD}, // user bridge
        {"ScePamgr", 0xA41B0AAF, 0x7F3814A4}, // TOOL sampled data
        {"ScePamgr", 0xAB606F3F, 0x39096D8F}, // user wrapper
        {"ScePamgr", 0xA41B0AAF, 0x49A43754}, // add GPU trace
        {"ScePower", 0x1590166F, 0x475BCC82}
    };
    if (captures >= 4)
        return "LIMIT";
    ++captures;
    used = 0;
    int mhz = -1, second = -1;
    int rc = _kscePowerGetGpuEs4ClockFrequency ?
        _kscePowerGetGpuEs4ClockFrequency(&mhz, &second) : -1;
    LOG("PSVshell discovery A v1 capture=%u fw=%08x tick_us=%u\n",
        captures, (unsigned)ksceKernelSysrootGetSystemSwVersion(),
        (unsigned)ksceKernelGetSystemTimeLow());
    LOG("clock_rc=%08x ES4_MHz=%d,%d backend=none reason=no_verified_retail_source\n",
        (unsigned)rc, mhz, second);
    LOG("activity=N/A,N/A,N/A,N/A raw=N/A power=N/A\n");
    for (unsigned i = 0; i < sizeof(probes) / sizeof(probes[0]); ++i) {
        tai_module_info_t m = { .size = sizeof(m) };
        int status = taiGetModuleInfoForKernel(KERNEL_PID, probes[i].name, &m);
        LOG("%s status=%08x module=%08x lib=%08x nid=%08x ",
            probes[i].name, (unsigned)status, (unsigned)m.module_nid,
            (unsigned)probes[i].library, (unsigned)probes[i].nid);
        if (status < 0) {
            LOG("skipped\n");
            continue;
        }
        uintptr_t address = 0;
        int result = module_get_export_func(KERNEL_PID, probes[i].name,
            probes[i].library, probes[i].nid, &address);
        LOG("lookup=%08x present=%d\n", (unsigned)result, result == 0 && address != 0);
    }
    char path[64];
    snprintf(path, sizeof(path), "ur0:data/PSVshell/gpu-%u.txt", captures);
    SceUID file = ksceIoOpen(path, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0600);
    if (file < 0)
        return "OPEN ERROR";
    int written = ksceIoWrite(file, report, used);
    int closed = ksceIoClose(file);
    return written == (int)used && closed >= 0 ? "SAVED" : "IO ERROR";
}

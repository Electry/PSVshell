# GPU monitoring • Stage A

**No passive retail execution source has been established.** Both builds pass missing GPU data to the classifier. The GPU fields are always N/A on hardware in this revision. Only the CPU input, display timestamps, ES4 clock and manual discovery are connected. Nothing here has been tested on a physical Vita. See [installation, rollback and the hardware protocol](HARDWARE.md).

## What changed since 47adb4c

- The full panel shows CPU and GPU columns with four numbered bars each, averages and peaks. The compact OSD includes GPU average and cores 0–3 from left to right. Square in FULL toggles the indicator for the session.
- Added a partial-data mask, independent core deltas, an interval merger, peak-aware classification, stale-display suppression and a CPU-only warning. GPU-related classifications require four valid cores.
- Added a separately compiled discovery plugin and standalone GPU Lab workload VPK. They collect different evidence. Neither configures a profiler.

## Retail investigation

These references are evidence for deciding what to test, not validation of a retail ABI. The reconstruction links are pinned to the revision inspected.

1. **Performance analyzer.** [VitaSDK](https://github.com/vitasdk/vita-headers/blob/master/db/360/ScePamgr.yml) names the user syscall 0x39096D8F. [The reconstructed wrapper](https://github.com/shoui520/psp2/blob/26e0d8a1607621dd5da8701354ad1ed102c67a97/sys/internal/kernel/src/pamgr/pamgr_wrapper.c#L514-L524) copies four words. [The driver](https://github.com/shoui520/psp2/blob/26e0d8a1607621dd5da8701354ad1ed102c67a97/sys/internal/kernel/src/pamgr/pamgr.c#L648-L685) reads four registers through an initialized mapping. Its [startup](https://github.com/shoui520/psp2/blob/26e0d8a1607621dd5da8701354ad1ed102c67a97/sys/internal/kernel/src/pamgr/pamgr.c#L1540-L1551) checks DIPSW_USER_PA_MAPPING. The [firmware directory](https://github.com/shoui520/psp2/tree/26e0d8a1607621dd5da8701354ad1ed102c67a97/sys/internal/kernel/src/pamgr/fw) contains TOOL and DEBUG evidence. No matching CEX implementation was established. Four words do not prove four core counters, and the configured event, units and reset behavior are unknown. Stage A checks module identity and export presence only. It never invokes these functions.
2. **Razor.** [Live jobs](https://github.com/vitasdk/vita-headers/blob/master/include/psp2/razor_hud.h) include core, type, start and end. [The decoder](https://github.com/shoui520/psp2/blob/26e0d8a1607621dd5da8701354ad1ed102c67a97/sys/internal/usermode/src/librazorhud_es4/hud_pa.c#L794-L874) adjusts boundaries with sample cycles and GPU frequency. Its global active-job count merges simultaneous work across cores, losing per-core occupancy. The [live manager](https://github.com/shoui520/psp2/blob/26e0d8a1607621dd5da8701354ad1ed102c67a97/sys/internal/usermode/src/librazorhud_es4/hud_live.c#L227-L263) configures a PA buffer, counters and tracing. This changes profiler state. [vitaGL](https://github.com/Rinnegatamante/vitaGL/blob/master/source/gxm.c) gates live collection behind HAVE_DEVKIT. GXM and [Razor Capture](https://github.com/shoui520/psp2/blob/26e0d8a1607621dd5da8701354ad1ed102c67a97/sys/internal/usermode/src/librazorcapture_es4/capture.c) capture scene/kick information in user space. They do not provide verified passive, system-wide execution boundaries.
3. **SGX bridge.** [PVR_PSP2](https://github.com/GrapheneCt/PVR_PSP2/blob/main/include/gpu_es4/eurasia/services4/include/sgx_bridge.h) declares READ_HWPERF_CB. The [reconstructed Vita dispatch table](https://github.com/shoui520/psp2/blob/26e0d8a1607621dd5da8701354ad1ed102c67a97/sys/internal/driver/src/gpu_es4/srvkm/bridged/sgx/bridged_sgx_bridge_sce.c#L1063-L1100) exposes kicks, transfer waits and trace queries but no corresponding HWPerf reader. [Comparable SGX code](https://github.com/allwinner-zh/linux-3.4-sunxi/blob/master/modules/eurasia_km/services4/srvkm/devices/sgx/sgxinit.c#L3556-L3592) consumes a shared cursor. A submission can queue behind dependencies. Waits, pending jobs and interrupts cannot reliably identify individual executing cores.
4. **Kernel services.** [SceGpuEs4](https://github.com/vitasdk/vita-headers/blob/master/db/360/SceGpuEs4.yml), [the wiki](https://wiki.henkaku.xyz/vita/SceGpuEs4) and [SceGpuEs4User](https://wiki.henkaku.xyz/vita/SceGpuEs4User) distinguish the driver and user bridge. [PVRSRVGetMiscInfoKM](https://github.com/shoui520/psp2/blob/26e0d8a1607621dd5da8701354ad1ed102c67a97/sys/internal/driver/src/gpu_es4/srvkm/common/pvrsrv.c#L378-L481) rejects generic timer/clock-gate bits. Trace info and trace counters appear to supply clocks and process identities behind permission checks. Even success can leave output untouched. No evidence supports polling a lockup dump for live counters.
5. **Clock and power.** [SGX543 definitions](https://github.com/GrapheneCt/PVR_PSP2/blob/main/include/gpu_es4/eurasia/hwdefs/sgx543defs.h) describe block clock flags. A clocked block need not execute useful work. [SGX misc requests](https://github.com/shoui520/psp2/blob/26e0d8a1607621dd5da8701354ad1ed102c67a97/sys/internal/driver/src/gpu_es4/srvkm/sgxinit_sce.c#L771-L829) program selectors on four cores, report timestamps or count active-power events. None establishes busy duration. [System configuration](https://github.com/shoui520/psp2/blob/26e0d8a1607621dd5da8701354ad1ed102c67a97/sys/internal/driver/src/gpu_es4/srvkm/sysconfig_sce.c#L81) even disables active power management in the reconstruction. [PSVshellPlus](https://github.com/GrapheneCt/PSVshellPlus) supplies clock and CPU context. There is no verified GPU execution metric in the paths examined.

## Measurement contract

The worker polls around every 50 ms. A source must provide a coherent monotonic time and cumulative per-core busy microseconds, a valid-core bit mask and a continuity epoch. Independent per-core execution includes the union of concurrent pipelines. Shared engines such as asynchronous transfers need separate attribution. Do not allocate them to all four cores.

For each valid pair use 100 × unsigned busy delta / elapsed time. The mean and maximum use unrounded deltas before integer rounding. A single continuously occupied core yields 25% average and 100% peak. Missing either endpoint or impossible deltas invalidate that core. Only mask 15 allows an aggregate. A real zero needs two valid readings. Source and epoch changes require fresh baselines. Reject gaps outside 40–100 ms or clock disagreement above 2 ms. Unsigned subtraction handles one wrap. A reset near wrap is indistinguishable without a producer epoch. Break the epoch on power transitions, loss or any clock conversion discontinuity.

For job streams, gpu_accumulate accepts batches clipped to the window and sorted by start within each core. It merges nested and overlapping work. It cannot detect omitted jobs. The caller must validate coverage, carry unfinished intervals across windows, convert units and discard incomplete data. GPU_JOB_UNION identifies reconstructed occupancy and GPU_BUSY_US denotes direct time. These are input contracts exercised by synthetic tests. No confidence rating is justified for unavailable data.

## Interpretation

The indicator is a heuristic, never a diagnosis. Use the most recent 30 polls up to about 1.5 seconds and require at least one second. Average the per-poll maximum to follow migration between cores. This can still miss mid-interval migration and pick up system work. The separate CPU PK display retains upstream's shorter peak history. Enter at 92% peak or 90% average, exit below 86% peak and 84% average. ACTIVITY_ENTER and ACTIVITY_EXIT are compile-time settings. Both pressure signals can coexist.

A display gap over 250 ms or known synchronization ambiguity suppresses classification. FPS LIMITED requires independent cap evidence throughout the window. Mixed evidence yields UNKNOWN. No cap or wait detector is connected. A steady 30 or 60 FPS proves neither. In this build only UNKNOWN and HIGH CPU LOAD - GPU UNKNOWN are reachable. Clock, FPS and memory never contribute GPU busy time.

## Reproduce

Use VitaSDK on PATH with VITASDK set, taiHEN stubs and libvita2d for the optional benchmark. With CMake 4 set CMAKE_POLICY_VERSION_MINIMUM=3.5 in the environment. Use MinGW Makefiles on Windows. Each plugin build produces PSVshell.skprx in its own directory. Rename the diagnostic output before copying.

```sh
cmake -S . -B normal
cmake --build normal
cmake -S . -B diagnostic -DPSVS_DISCOVERY=ON
cmake --build diagnostic
make -C benchmark
cc -std=c99 -O2 -Wall -Wextra -Werror -pedantic -fanalyzer tests/activity.c src/activity.c -o activity-test
./activity-test
clang -std=c99 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all tests/activity.c src/activity.c -o checked
./checked
```

The host suite exercises synthetic data only. The device protocol covers real workload and stability checks. The diagnostic build adds no GPU import, register access, interrupt, GPU wait or trace configuration. Triangle triggers synchronous metadata lookup and one bounded file write on the existing worker, so avoid measuring timing across that press.

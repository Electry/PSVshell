# GPU activity and bottleneck indicator (draft)

**No retail GPU data source is enabled.** The full menu and OSD show `GPU: N/A` and `UNKNOWN` on every firmware. Square in the full menu toggles the indicator for this session. GPU visibility and saved profiles are unaffected. No hardware tests have been run. The draft does not extend PSVshell's firmware support.

## Why the reader returns unavailable

* The [3.60 export list](https://github.com/vitasdk/vita-headers/blob/master/db/360/SceGpuEs4.yml) and [Vita Development Wiki](https://wiki.henkaku.xyz/vita/SceGpuEs4) identify a kernel register dump and a user bridge. Neither documents a coherent, passive activity sample. [SceGpuEs4User](https://wiki.henkaku.xyz/vita/SceGpuEs4User) and GXM operate in user space. No verified kernel export was found for paired execution start and completion events.
* In the public [driver reconstruction](https://github.com/shoui520/psp2/tree/26e0d8a1607621dd5da8701354ad1ed102c67a97/sys/internal/driver/src/gpu_es4/srvkm), see common/pvrsrv.c and sgxinit_sce.c. Treat this as secondary evidence. PVRSRVGetMiscInfoKM rejects the generic timer and clock-gate request bits. The separate SGX timer query returns timestamps without established busy semantics. Active-power transitions have no duration. The trace counters query appears to identify processes and the trace info query supplies clocks. Both are gated and can return success without filling the output. HWPerf configuration writes selector registers on four cores.
* [PVR_PSP2](https://github.com/GrapheneCt/PVR_PSP2/blob/main/include/gpu_es4/eurasia/include4/sgxapiperf.h) declares a performance buffer API. The [comparable SGX kernel implementation](https://github.com/allwinner-zh/linux-3.4-sunxi/blob/master/modules/eurasia_km/services4/srvkm/devices/sgx/sgxinit.c#L3556-L3592) advances a shared read cursor. Neither establishes an independent reader on Vita. No offset, event selector or kernel pointer was imported.
* [VitaSDK Razor](https://github.com/vitasdk/vita-headers/blob/master/include/psp2/razor_hud.h) describes per-core vertex and fragment jobs and overflow reporting. [vitaGL](https://github.com/Rinnegatamante/vitaGL/blob/master/source/gxm.c) uses live metrics under HAVE_DEVKIT. The [reconstructed live manager](https://github.com/shoui520/psp2/blob/26e0d8a1607621dd5da8701354ad1ed102c67a97/sys/internal/usermode/src/librazorhud_es4/hud_live.c) checks session and mode. Retail availability of some Razor functions does not establish global profiling. [PSVshellPlus](https://github.com/GrapheneCt/PSVshellPlus) provides CPU and clock telemetry but no verified global busy stream was found.
* Counting from submission to completion includes queuing and fence waits. Display calls miss offscreen work. Interrupts can coalesce. None provides per-core execution time. The draft adds no GPU hooks, waits, mappings, interrupt handlers or initialization dependency.

## Input and calculation

The existing overlay worker polls about every 50 ms. A future reader must supply coherent cumulative wall-time microseconds for each of four SGX cores. Merge simultaneous pipelines **on each core before accumulation**. Parallel work on different cores contributes independently. Reject missing events, unknown core masks, overflow, incomplete coverage and ambiguous power states. Return failure if these guarantees cannot be made.

The percentage is rounded from 100 times the sum of busy deltas divided by four times elapsed time. This measures average occupied core time. A single fully occupied core contributes 25%. It cannot identify a saturated shared unit. Units must remain time-based across clock changes. Any frequency conversion discontinuity, reset or power transition requires a new epoch. Unsigned subtraction handles a single wrap. A reset near wrap cannot be inferred from values alone. The first snapshot establishes a baseline. Intervals outside 40–100 ms, clock disagreement over 2 ms and impossible deltas invalidate results.

## Heuristic

The latest 30 intervals normally cover 1.5 seconds. Require at least one second. Weight GPU and the busiest CPU core in each interval by duration. This tolerates migration between samples but can miss migration within one sample and can attribute unrelated system work to a game. Build-time ACTIVITY_ENTER and ACTIVITY_EXIT default to 92 and 86 percent. CPU and GPU have independent hysteresis. Neither saturated gives NO CLEAR BOTTLENECK. Known ambiguous waits reset classification. FPS LIMITED requires independent evidence of blocking throughout the window. Mixed evidence gives UNKNOWN. No cap or wait detector is connected. A regular frame rate alone cannot establish a cap.

## Validation

Run `cc -std=c99 -Wall -Wextra -Werror tests/activity.c src/activity.c -o activity-test` and then `./activity-test`. Inputs are synthetic. No case demonstrates actual driver support.

### Physical testing checklist

- [ ] On recoverable 3.60 and 3.65 retail systems, verify boot, unload, existing clocks, profiles, controls, FPS-only and hidden modes. Compare overlay cost with upstream.
- [ ] Check readability and stale glyphs at 960×544, 720×408 and 640×368. Toggle Square repeatedly. Confirm N/A and UNKNOWN even during load.
- [ ] Cycle sleep, resume, LiveArea, game changes, Adrenaline and resolution changes. Check logs, memory and responsiveness over repeated cycles.
- [ ] Before enabling any source, independently verify firmware identity, ABI, timer units, counter ownership, power behavior, reset detection and absence of profiling interference.
- [ ] Compare synchronized traces against idle, single-core, parallel, overlapping vertex/fragment, transfer and offscreen workloads. Vary clocks, cross wraps, drop records and force a failed read. Require fresh baselines after discontinuities.
- [ ] Check CPU migration, GPU-heavy scenes, known caps, fence stalls and mixed workloads against independent timings. Tune thresholds only with physical evidence.

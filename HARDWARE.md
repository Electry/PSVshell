# Retail hardware test • PSVshell draft 29

**Stage A only.** Neither plugin reports real GPU load yet. The normal plugin has no discovery code. The diagnostic one adds a manual export inventory. No GPU functions are hooked or called by that inventory. It uses the same ScePower clock getter as the full menu. No build has been run on a Vita by the author.

## Before installing

1. Use a recoverable retail Vita on the original project's supported 3.60 or 3.65 firmware with a working taiHEN setup and VitaShell. Record your exact firmware, device model, plugin list and current clock profile. Do not test on a device with no recovery route. These builds still contain upstream's firmware-specific OC and memory inspection paths.
2. Back up your **active** taiHEN config, previous PSVshell binary and `ur0:data/PSVshell/profiles/` off-device. Check whether `ux0:tai/config.txt` takes precedence over `ur0:tai/config.txt`. Edit only the active file. Ensure you can access VitaShell even with storage plugins skipped.
3. With VitaShell, copy `PSVshell-diagnostic.skprx` to `ur0:tai/PSVshell-diagnostic.skprx`. Under the existing `*KERNEL` heading replace the previous PSVshell line with the following single line. Disable conflicting overclocking plugins. Do not load two builds together.

```
ur0:tai/PSVshell-diagnostic.skprx
```

4. Reboot fully. For the normal build use `ur0:tai/PSVshell.skprx` instead, then reboot. Switch only by editing the config and rebooting.
5. Copy `GPU-Lab.vpk` to `ux0:data/`, select it in VitaShell, install, and launch **PSVshell GPU Lab** from LiveArea. Title ID is `PSVSLOAD1`. Avoid replacing an existing title with that ID. The app also runs independently of PSVshell.

## First run • collect evidence

- From hidden mode press Select + Up once to open FULL. Release Select. In the diagnostic build only, tap Triangle once. The header should change from TRI: PROBE to SAVED. Wait for SAVED before changing modes. On an error, record the exact label. No background logging continues.
- Take capture 1 in LiveArea, 2 inside GPU Lab during overdraw, 3 in a native game and 4 after suspend and resume. Each press attempts one report of less than 4 KiB. The fifth shows LIMIT. Files are numbered by attempt. Copy all `ur0:data/PSVshell/gpu-1.txt` through `gpu-4.txt` before another boot's captures overwrite those slots.
- Square in FULL toggles the heuristic. Select + Up advances to FPS only, then OSD. Select + Down reverses. Close FULL before using app controls. GPU rows, average and peak should show N/A. Expect UNKNOWN or HIGH CPU LOAD - GPU UNKNOWN. Any numeric GPU value in this revision is a bug.
- **Return** the reports, `ux0:data/psvs-load.txt`, model, actual firmware, run order, clock settings, screenshot of both overlays and any errors. Include whether firmware spoofing was active. No kernel dumps, identifiers or game files are needed. A missing module or negative return is useful evidence. A successful lookup alone never authorizes calling the export.

## Controlled runs

GPU Lab uses Left/Right for modes, Cross to toggle a 30 Hz target and Start to flush the log and quit. No app cap disables vita2d's vblank wait. The display queue can still limit throughput. Loops/s counts application iterations. It is neither GPU time nor a guarantee of displayed frames. The file is replaced each launch. It records already loaded module versions where available, Razor load status, then at most 300 roughly one-second windows of process time, mode, pacing request, loop count, duration and reported clock. Copy it between runs. Avoid sleep during a measured window.

1. Leave clocks at game defaults. Wait five seconds after each switch and observe for 15 seconds. Repeat with the 30 Hz target. Keep overlay mode fixed during comparisons.
2. Use modes 0 through 6 in order. Mode 0 draws the UI twice per second and approximates low duty. Mode 1 draws light UI. Mode 2 submits eight batches of 4,000 tiny triangles. Mode 3 blends 48 fullscreen layers. Modes 4 and 5 perform the same overdraw offscreen at 480×272 and 960×544. Mode 6 adds about 32 ms of CPU spinning. A missing resource is reported as unavailable and mode -1. These workloads also incur driver, CPU and UI costs. None proves saturation in isolation.
3. Repeat selected modes with ES4 manually set to 111, 166 and 222 MHz where supported, keeping CPU/BUS/XBR fixed. In FULL select ES4, use Cross for Manual and Left/Right to choose. Record actual reported MHz. Use Cross to restore Default and avoid saving a profile. Stop on instability or unusual heating. Compare equal scenes and pacing. A higher clock may shorten busy intervals under a cap. Frequency alone must never change the units or create a reading.
4. In DOOM 3 BFG Edition use the same save, camera, settings and resolution. Compare a static corridor, a repeatable combat route and the pause menu. Record FPS, per-core CPU, clocks, temperature and stability. Repeat at the same clocks with the old plugin and the overlay hidden. Check 960×544, 720×408 and 640×368 where available. Exercise game changes, LiveArea, sleep, resume, Adrenaline, profile load/save and return to default.

## Recovery

If boot fails, power off and hold **L** during startup to skip taiHEN plugins where supported. See the [Vita Hacks Guide](https://vita.hacks.guide/troubleshooting.html). Storage mappings may change. In VitaShell restore the backed-up active config and matching old plugin, or disable the new line. Reboot and check normal operation before removing the unused binary. Restore saved profiles only if changed. Remove GPU Lab via LiveArea and delete test logs after copying them. If skipping plugins does not work, use the recovery procedure for your specific setup before further testing.

## What happens after Stage A

- **B** Compare the firmware and module NIDs against matching retail evidence. Investigate a read-only path only with verified call ABI, initialized lifetime, counter semantics and ownership. If Pamgr is absent, do not attempt to load a TOOL module. A positive lookup still needs independent validation. No Stage B binary is included.
- **C** Require timestamped raw records with known units and loss detection. Compare against independent execution traces, including single-core, asynchronous transfer and overlapping vertex/fragment work. Run through timer wrap, clock changes and sleep. Check that stale or partial samples invalidate aggregates.
- **D** Enable only a verified provider for supported modules. Repeat comparisons and check overhead, rollback and heuristic accuracy before requesting review.

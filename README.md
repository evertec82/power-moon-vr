# Power Moon VR

OpenXR VR support for [Power Moon Recomp](https://gitlab.com/zzzarathustra-dev/power-moon-recomp), based on v0.2.1 (`cdbe05c9df0e2ff4bfbecece89ad3f0fd9806193`). Windows x64, Vulkan, SteamVR/OpenXR, with gamepad and experimental VR-controller buttons/sticks.

Supply your own Super Mario Odyssey 1.0.0 files. This repository and the release package contain no game dumps, keys, generated game code, compiled game libraries, saves, or caches.

## Download and play

Download the Windows runtime package from [Releases](https://github.com/evertec82/power-moon-vr/releases/latest).

1. Extract the complete runtime ZIP into a new folder. It includes SDL3, the LGPL FFmpeg DLLs, other runtime dependencies, Roboto, and the first-run generator/compiler tools. A separate base app installation is unnecessary.
2. Supply your own Super Mario Odyssey v1.0.0 ExeFS/RomFS using the setup screen. When updating, back up your installation and retain your own `extracted/` and `save/` folders; replace the app files and remove obsolete launchers.
3. Start SteamVR, select it as the active OpenXR runtime, and connect your headset and gamepad.
4. Choose **`Launch-VR-1x.cmd`** (960×540), **`Launch-VR-2x.cmd`** (1920×1080), **`Launch-VR-4x.cmd`** (3840×2160), **`Launch-VR-6x.bat`** (5760×3240), **`Launch-VR-8x.cmd`** (7680×4320), **`Launch-VR-9x.bat`** (8640×4860), or **`Launch-VR-10x.bat`** (9600×5400). All use the same controller, rendering and pacing settings.

The package contains the base app and setup tools, but no game content. A game-library build-ID mismatch requires rebuilding the library locally from your own files. Windows 10/11 x64 and a Vulkan-capable GPU driver are required; system/driver DLLs are not redistributed.

## Native refresh

All five VR launchers draw additional gameplay frames at the active headset refresh rate while Odyssey updates gameplay at 60 ticks per second. Each additional stage draw samples the headset camera, prepares the stage graphics and samples supported character animations. The renderer submits each eye pair with the head pose used to draw it. Other actors and effects can still animate at their original rate. The title screen, loading and unsupported scenes use the original cadence. If stereo delivery stays below 58 frames per second, the renderer falls back to a 60 Hz source cadence and retries when sustained render time allows it.

In headset testing at 4× and 90 Hz, the owner reported smooth head turns and 60–90 FPS depending on the scene. Performance at higher resolutions depends on scene cost and hardware. On upgrades from v0.2.10 or earlier, run setup when prompted so it can rebuild the local game library from your existing game files. F10 recenters the view. The SteamVR performance graph shows application FPS, and PowerMoonRecomp.log records gameplay ticks and stereo submissions.

The stage draw preparation and skeletal sampling adapt the MIT-licensed work in [Super Odyssey PC Recomp](https://github.com/Simon3Sarkis/super-odyssey-pc-recomp/blob/052d390f4e741aa7ae964bd8de3e4520f6c8ca9e/runtime/hle/odyssey_120.c).

Since v0.2.17, simulation catch-up frame skips are gated on actual per-frame render work excluding `xrWaitFrame` compositor sleep (`> 14.5 ms`), eliminating false skips and 72 Hz ↔ 60 Hz cadence thrashing on fast GPUs while preserving 60 Hz catch-up under genuine GPU overload.

Since v0.2.16, native-refresh present deadlines use the end of each draw slot (`step.deadline + slot_ns`) rather than its start, and consecutive stereo skips stop immediately when skipping does not reduce simulation debt — eliminating false 7–8 FPS slideshow collapses in CPU-heavy scenes while preserving 60 Hz catch-up under GPU overload.

Since v0.2.15, idle VR eye render targets and redundant carry snapshots are trimmed automatically during long sessions, excess 64 MB transient upload chunks are reclaimed after spikes, and lower-resolution `Launch-VR-1x.cmd` (960×540) and `Launch-VR-2x.cmd` (1920×1080) presets are included alongside `4x`–`10x`.

Since v0.2.14, native-pass culling remains active across single-frame skips (gating history checks strictly on `carry` targets), `ODYSSEY_VR_OVERLAP_GPU=1` waits right before stereo eye replay so GPU completion overlaps with OpenXR frame pacing without triggering false late-frame skips, and the desktop mirror pointer is cleared on texture destruction.

Since v0.2.13, all five presets use Vulkan descriptor update templates, reuse eye-independent descriptor sets and vertex/index buffer lookups between eyes, skip redundant mono GPU work for scalable scene and non-shared shadow passes once eye history is active (`ODYSSEY_VR_SKIP_NATIVE_SCENE=1`), and enable GPU overlap (`ODYSSEY_VR_OVERLAP_GPU=1`) by default. In the 4× Wooded Kingdom forest benchmark (3840×2160, 90 Hz target), this reduced stereo replay and handoff from 9.37 ms/pair to 4.04 ms/pair (~6.71 ms total per frame), holding 90 FPS (1,029 / 1,030 pairs delivered).

Since v0.2.12, all five presets share pipeline preparation and frame-owned uniform uploads between eyes and avoid redundant texture copies for eligible mip passes.

## Controls

| Control | Action |
| --- | --- |
| Both stick clicks together (L3 + R3) | Toggle first/third person during gameplay; release before pressing again. |
| F8 | Keyboard fallback for view switching. |
| F10 | Recenter the headset view and stationary title panel. |
| F9 | Capture the eye images locally. |
| F1 | Open desktop settings. |

The game starts in third person. VR reserves the stick-click buttons for view switching; analog movement and camera axes remain available. VR-controller buttons and sticks are supported alongside the gamepad; tracked hands and swing gestures are not included.

## VR controller defaults

| Control | Game input |
| --- | --- |
| Left/right sticks | Movement/camera |
| Right A / right B | Jump or confirm / cap |
| Left X / left Y | Back or jump / secondary |
| Triggers / grips | ZL/ZR / L/R |
| Left menu; both secondary face buttons | Pause; fallback Pause chord |
| Both grips | Map |
| Left grip + right stick | D-pad |
| Both stick clicks | First/third-person toggle |
| Shake / flick either VR controller | Controller shake (homing/spin cap throw, roll/climb/swim boost, etc.) |

Touch-style controllers, Index, Microsoft motion controllers and simple-controller fallback have suggested bindings. Index uses A/B on each hand; Microsoft motion controllers use trackpad click for primary and right menu for secondary. SteamVR can rebind actions. Buttons combine with gamepad input; the stronger stick vector wins. VR input clears on focus loss or stale data. Regular gamepads support both physical IMU shake (DualSense, DualShock 4, Switch Pro via SDL3) and a rebindable **Shake** button/key in **Controls** (defaults: Share/Capture on gamepad, Space on keyboard).

The gameplay HUD is anchored to the character camera. Isolated NoBloom is enabled by default in VR, including direct executable launches. `ODYSSEY_VR_BLOOM_DIAG=off` suppresses the identified HDR bloom input in native and stereo replay frames, including padded quarter-resolution variants. Set it to `on` to compare. The owner confirmed that the v0.2.10 native-projection path removes the misplaced shading.

Game vibration drives the gamepad motors and the corresponding left/right VR controllers. **Controls → Vibration** controls both; **Test vibration** sends a short pulse to connected devices. Switch HD-rumble amplitudes are approximated on ordinary motors/OpenXR pulses, with bounded duration and stale-input expiry. Physical controller testing of VR haptics is pending.

## Current behavior

- v0.2.10 renders lighting/postprocessing in the native enclosing camera projection, then applies each runtime eye's asymmetric FOV and display cant to the completed image. The owner confirmed the misplaced/ghost-like shadows are gone. Eye separation and recorded pose timing are retained.
- Native camera FOV/aspect/clip metadata now agrees with the VR render projection. Orange-platform visibility improved in owner testing; some platforms still disappear depending on head direction. This remains an open culling issue.
- Corrected headset colors, NoBloom, controller haptics and gamepad/VR-controller support are retained. GPU color checks remain pixel-exact for an sRGB destination and within one level for linear output.
- The renderer keeps the 2 ms render-debt allowance used during headset validation. Full-game and physical Pimax validation of the new projection path remain open.
- Stereo rendering with native camera head tracking, separate eye histories, and serial GPU retirement.
- Gameplay compositor handoff before the GPU wait. The stationary main-menu panel waits for its image to complete, preserving button labels.
- A fixed title panel and a character-camera-anchored gameplay HUD at 65% neutral scale.
- Fixed-60 simulation catch-up keeps game speed normal when visual FPS falls. Visual delivery can still judder below the headset refresh rate.
- Optional first-person camera at Mario's head position, levelled against gravity, using existing head tracking. His displayed model is hidden while that view is applied and restored on return to third person.
- Conservative shadow sharing, cached shader fingerprints, folded eligible eye clears, and nonblocking desktop mirroring reduce repeated work.
- Unsupported HTML help/manual pages close immediately in VR instead of blocking on a desktop-only notice.
- Native pose-query timestamps cannot move backward within the current recenter/reference-space epoch. Failed fresh queries retain the last applied pose and timestamp. This reduces a possible stale-pose transition without changing render threading; occasional below-refresh judder may remain.
- Frame-owned replay commands remove a live command-handle lifetime hazard, and optional native camera-time queries reduce pose age while preserving consistent geometry/lighting poses.
- Native camera blur is disabled by default in VR. The game triggers this effect from horizontal camera-angle changes, which produced distracting light smearing during fast head or stick turns. This uses the game's system control and preserves fog, lighting and lens flares; the separate NoBloom workaround suppresses the identified HDR bloom input. Set `ODYSSEY_VR_CAMERA_BLUR=on` to compare; the shipped launchers explicitly select `off`. The owner reported initial improvement; extended testing is pending.

4×, 6×, 8×, 9× and 10× launcher labels use twice the internal linear scale (2, 3, 4, 4.5, 5). These labels are preset names, not literal total-pixel multipliers; exact dimensions are listed above. Display interpolation, repeated-image scheduling and the asynchronous completion-worker experiment are disabled.

## Build

See [Windows toolchain setup](docs/BUILD-windows.md).

1. Clone with LF line endings and run `powershell -ExecutionPolicy Bypass -File tools\setup_windows.ps1`.
2. From an MSYS2 UCRT64 shell run `make -j16` for the runtime and `make dlls` for its dependencies. OpenXR headers are bundled; the loader is loaded dynamically.
3. Generate your game library locally using the bundled first-run setup, or place your own v1.0.0 ExeFS/RomFS in `extracted/exefs/` and `extracted/romfs/`, then run `make gen` and `make -j16`. Never upload `extracted/` or `generated/`.
4. Copy the desired scripts from `launchers/` beside the executable in your installation.

For a portable optimized runtime, use `make B=build-release PERF_FLAGS="-O3 -ffp-contract=off -flto=thin"`. Runtime optimization flags do not change game-library generation flags or ABI. The distributed runtime additionally uses a locally trained execution profile and does not use `-march=native`. The execution profile and generated game library are excluded from downloads. VR on other platforms is unverified.

## Validation and limitations

Standard and optimized Windows builds, camera math, simulation catch-up, frame metrics, shadow access ordering, shader fingerprinting, title-panel math, and the manual applet regression checks pass. Offline stereo captures were checked for ground, character, HUD, first-person occlusion and return to third person, with zero replay draw/uniform misses. The repository owner confirmed the gameplay handoff improvement and visible stationary-menu labels.

This remains an experimental VR port. First-person comfort, captures, cutscenes, unusual gravity and full-game coverage need further headset testing. Rendering artifacts, flicker, frame drops and shader-compilation stutter may remain; reaching headset refresh is not guaranteed. There is no OpenXR depth submission. The controller mapping/merge checks and SteamVR binding attachment pass, but physical controller validation is pending. The renamed 6×/10× presets and the new 9× preset need further headset validation.

One reported Vulkan device-loss crash occurred while the game waited in an unsupported HTML help applet. The blocking VR path has been removed and tested; the exact GPU-loss cause was not proven and longer-session stability is unverified.

## Credits and license

Runtime source: [MIT](LICENSE), retaining the upstream Power Moon Recomp / LAS Recomp notices. VR changes were developed with Codex and tested by the repository owner. See [THIRD_PARTY.md](THIRD_PARTY.md). This project is unaffiliated with Nintendo, Valve, or the upstream project. Super Mario Odyssey belongs to its respective owners.

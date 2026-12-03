# iPhone 12 performance candidate — 2026-12-03

## Evidence and rollback

- Baseline source: `0cf07624190442aae93c069e616e934e630bd4d8` (`main`).
- Successful iOS Actions run: https://github.com/Vlad1ewt4/BUCAZU-NATIVE/actions/runs/46813978212
- Its checkout log resolves the same full SHA. All iOS build/package steps succeeded.
- Baseline IPA: `Theft4-0.3.2-144-ios-arm64.ipa`.
- Downloaded IPA SHA-256: `53f4e615fe07df756555f6033e70ea31a4a552d412e0cd3d57a6b377265a9e05`.
- Rollback tag: `rollback/iphone12-2026-12-03-0cf0762`. An active, tag-specific GitHub ruleset blocks updates and deletion, with no bypass actors. Other branches/tags are unaffected. Repository administrators can still change repository rules.
- Candidate branch: `codex/iphone12-performance`; candidate app build: **145**.

The baseline is verified as built, not proven to be the exact binary currently
installed on the user's phone. Confirm the installed version/build in the log.
The downloaded baseline IPA is retained outside the source checkout. Actions
artifacts expire; the tag preserves source identity, not a permanent IPA download.

The user reports that both AUTO OPTIMIZE and FRAME SPEED have already been
tried with little improvement and dips to approximately **4 FPS**. These are
user observations, not a captured frame-time distribution. Do not repeat that
preset-selection experiment or re-prepare textures as a diagnostic step.

## Source findings

`theft4_device_profile.h` recognized 6 GiB phones and older iPads, but a phone
reporting 4 GiB received `generic`. Both the launcher and game launch therefore
skipped the existing limited-memory graphics/output policy. This is reproducible
without running the game.

With a centered 16:9 2080x1170 display fit, the baseline 540p + FSR policy uses
a 2080x1170 output. The limited-memory policy keeps that same 960x540 scene but
uses 1920x1080 output: about **14.8% fewer output pixels**, not 14.8% faster gameplay.
This bounds presentation allocation/upscaling work. It does not prove that
presentation is the bottleneck behind the reported 4 FPS dips.

The candidate adds the 3–under-5 GiB phone memory band as `iphone-4gb` and shares
one limited-memory predicate between UI and launch. It reuses the existing
6 GiB quality limits: scene choices up to 900p, fixed 1080p output in 16:9 with FSR on, original
shadows, optimized distance, original-or-lower model detail, and no optional
reflections, AA, anisotropy, motion blur or depth of field. Unlike the existing
6 GiB profile, the 4 GiB profile preserves the FSR switch: **Off** retains output
at the selected scene size, avoiding an extra upscale for FRAME SPEED users.
These are explicit quality restrictions, including changes to persisted settings.
With Native Aspect Ratio enabled, extents expand to the screen shape; 1920x1080
is not a promise for that mode. The default 16:9 mode is the controlled comparison.

Unknown memory, 6 GiB phones, modern phones and iPads retain their previous
profile selection. This is a memory-tier fix, not an A14 instruction-set change.
The pre-existing capability-gated ASTC and one-frame stability policy remains
unchanged. No game data, prepared textures, shader code, simulation or frame
ownership changes are included. Build 145 exports its source revision so future
captures can identify the tested code.

## Already implemented or rejected work

Prefer `RELEASE_0.3.1.md`, `IOS_MODS.md` (builds 134–141) and
`THEFT4_0.3_ARCHITECTURE.md` over the September Vulkan reports. The current
release selects direct Metal. It already contains geometry tiling/shared uploads,
bounded cache retirement, constant/interface reuse, reduced binding work, and
wait-loop improvements. Reimplementing these would duplicate prior work.

The historical Vulkan image-version FPS-counter defect is not the active Metal
counter. Metal's counter and graph use **publication** timestamps; they do not
measure display scanout. A 4 FPS report is not automatically proof of a 250 ms
GPU frame. The native capture records renderer CPU spans, GPU envelopes and
memory evidence separately; waits can overlap those spans.

The retained M5 build-140 report has 37.80 ms median publication interval and
18.73 ms median renderer wall time in its final five seconds. This does not
identify the iPhone's bottleneck. Earlier M5 reports and excluded deferred binary
archive experiments are not iPhone 12 benchmarks. No current iPhone runtime log
or trace has yet been supplied, so CPU, GPU, first-use compilation, memory pressure
and scheduling remain hypotheses to distinguish, not confirmed diagnoses.

## Focused validation and build

The changed portable profile contract covers the 4 GiB band, reserved-memory
values, unknown memory, boundaries, existing device tiers and equal scene/video
dimensions under the bounded-output policy. It is run in the iOS workflow before
the expensive dependency builds. Existing resolution/native-aspect contracts
remain relevant because the policy is shared. No gameplay tests are repeated
as a substitute for device evidence.

Local checks on 2026-12-03 passed: the changed device-profile contract, centered
16:9 resolution/FSR contract, and 240 native-aspect cases plus framing/UI/depth
contracts. The profile header is valid C11 for its Objective-C consumers. A
separate baseline/candidate probe reproduces `generic` on the preserved header
and `iphone-4gb` on the candidate. The profile contract also verifies FSR-off
output at 540p/720p/900p without silently enabling upscaling. These host checks do not compile UIKit/Metal
or replace the pending iPhoneOS Actions build and physical-device test.

The iOS workflow remains manually dispatched. Run it from the candidate branch
with `source_ref` set to the **full candidate commit SHA**. The artifact includes
the IPA, `SOURCE_REVISION.txt`, and `SHA256SUMS`. Verify the run's checked-out
revision and artifact before installation. A successful workflow is a build
result only; device performance remains unverified until the comparison below.

## Phone handoff

1. **Before updating**, retain the current IPA, export saves using the existing
   save export action, and record all Graphics/Mods selections (screenshots are
   sufficient). The new policy can change saved settings; reinstalling build 144
   alone will not restore those preferences.
2. On the currently working app, keep the already-tested settings. In System,
   enable **LONG PERFORMANCE CAPTURE** before Play; enable the frame-time graph
   and FPS overlay. This is a new diagnostic capture, not another preset trial.
3. Use the same save/route where the drop occurs, for 60–120 seconds. Hold the
   frame-time graph and choose **Mark lag spike** when it happens, then
   **Stop and save capture**. The capture has a five-minute bound.
4. Open the three-finger menu and select **Quit Game · Reopen to Main Menu**;
   reopen the app. Use **System → Download Latest Log Capture**. Share the dated
   `Theft4-Performance-Capture-*.txt` from **Files → Theft4 → Diagnostics**,
   without sharing game files or keys. Note whether the phone was charging,
   Low Power Mode, thermal state/noticeable warmth, and the exact scenario.
5. Only after the candidate Actions run succeeds, download **BUCAZU-iOS-Build**,
   verify the checksum, and install build 145 through the same signing/container
   method as the existing app, updating in place with the same app identity.
   Do not delete the app, change game files, or erase/rebuild the ASTC cache.
6. Confirm build 145, source revision, `iphone-4gb`, and the launcher scene/output
   summary. If the profile is still generic, inspect the exported memory/model
   and launch overrides rather than assuming the change applied.
7. Compare the same route/save with matched graphics, mods, power and temperature.
   Warm the route first; treat the first traversal separately. If policy changes
   force different settings, record them and call this a profile comparison,
   not a same-quality engine speedup. Capture the new dip, if any, once.
8. Compare valid foreground publication intervals (median/p95/p99, >50/>100/>250 ms),
   renderer spans, GPU envelopes and memory warnings/footprint. Exclude menus,
   background transitions and missing/dropped records. Keep profiled results
   separate from an unprofiled FPS observation. Do not sum overlapping timing
   categories or treat disabled-counter zeros as no work.
9. If visual errors, crashes or worse pacing appear, reinstall the retained build
   144 in place using the same signing identity, then restore recorded Graphics/
   Mods settings. The protected source tag and baseline IPA hash identify rollback.

There is no measured iPhone FPS improvement yet, and this candidate does not
claim to fix the reported 4 FPS stalls. The device capture determines whether a
further renderer/runtime change is justified.

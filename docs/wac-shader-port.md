# WacIsland Liquid Glass source port (Pro.227)

## Provenance and licensing

This opt-in discrete-GPU Clear Glass shader uses WacIsland's original
`src/gfx/liquid_glass.hlsl` from commit
`1cd5c82884da6d2767780f366e689278ed96d1d3`.
Source: https://github.com/GEORGEWWWU/Wacisland/blob/1cd5c82884da6d2767780f366e689278ed96d1d3/src/gfx/liquid_glass.hlsl

The exact shader file SHA-256 is
`9F163A5AEC0B1FBF801931F59B52AD918446F63B760352F56822BF8EE47A4425`.
The shader includes upstream liquid-rust 0.2.6 attribution, and the source
includes the complete WacIsland MIT notice (Ryenryen, 2026) and liquid-rust
0.2.6 MIT notice (al1h3n, 2026, selected from MIT OR Apache-2.0).
Liquid-rust's exact version notice was retrieved from the official crates.io
artifact: https://static.crates.io/crates/liquid-rust/liquid-rust-0.2.6.crate

## Integration

One D3D11 SM5 pass writes analytic rounded-rectangle signed-distance-field
coverage, Snell refraction, chromatic dispersion, specular highlights and
rim lighting into the composition swap-chain backbuffer on the existing
explicit non-UMA GPU. Direct2D then draws the original JunkiNotch content
on that same backbuffer without clearing or drawing the older multipass
material on success. The exact original HLSL is embedded unmodified.

The source is a cropped sanitized BGRA packet already accepted by the existing
capture worker; no added capture path. Publication, generation, mask epoch,
origin and dimensions must match the latest verified packet. Pro.228 requires complete current body coverage plus one physical pixel for antialiasing. The exact Wac shader clamps to the verified cropped texture; the request retains a bounded 48 DIP optical halo plus guard while the Island is expanded. Both coordinator and visual HWND must remain exactly
capture-excluded at adoption, render and presentation. CPU/Stream/no-opt-in,
diagnostic, missing or stale source, incompatible shape or non-default overall
opacity retain the existing fallback/legacy path. Existing native hit geometry
is unchanged. No pixel data is published by the optional QA mapping.

The user's saved Floating Pill is symmetric, so this exact shader geometry
applies. Concave flush notch ears use the existing D2D material instead of
changing the user's silhouette. The original shader's no-backdrop branch is
intentionally not used: Pro.226's native/transparent fallback remains the
safe stable-tint path when current sanitized ROI is not available.

Constant mapping derives from WacIsland's liquid_glass.rs: 26 DIP bevel depth
bounded by half dimensions, refraction strength ×1.45, dispersion ×0.28,
specular and vertical rim strengths ×0.20 and ×0.22, settings magnification
and tint. JunkiNotch's existing auto-contrast can increase tint for readability.
Shader uses SDR BGRA packets already provided by JunkiNotch's worker; it does
not add WacIsland HDR capture or its whole renderer architecture. Material
opacity other than 100% stays legacy.

Both the legacy D2D bitmap and shader ROI texture are uploaded by the adopter
to preserve fallback compatibility; this is not zero-copy and does not remove
the cross-adapter display capture transfer. No blanket smoothness or FPS claim.

## Verification

The independent shader prototype in junki-wac-shader-prototype compiled as
an optimized Windows x64 fixture with -Wall -Wextra -Werror, ran on the actual
NVIDIA GTX 1650 Max-Q (4,129,292,288 bytes dedicated VRAM, non-UMA), and passed
31/31 synthetic checks. Exact shader readback had 450 antialiased partial-alpha
pixels, 0 premultiplication violations, 0 outside alpha. Zero-optics crop center
matched source, the refracted edge changed while deep center stayed unchanged;
same-device D2D overlay preserved nearby glass. Stale packet metadata and
invalid byte counts rejected. No desktop imagery was captured.

The new integrated fixture in tests/wac_integrated_fixture.cpp runs the actual
GPU allocator, synthetic mailbox adoption and integrated renderer for compact
and expanded Floating Pill, captures only its artificial swapchain, and tests
mask/purge/stream/CPU/shape/opacity/publication rejection plus numeric QA probe.
Its benchmark opt-in runs five alternating pairs of 24 varied geometry frames
for legacy D2D versus Wac HLSL on the same discrete device, measuring material
plus same D2D foreground through actual GPU query completion. Adoption excluded
and identical, no live FPS inference. The combined regression suite passed all seven sections, including 20 shader integration checks. The optional optimized benchmark has not been run.

For real local path proof, Read-WacShaderQA.ps1 creates the short-lived named
mapping and reports only numeric successful-presentation counters/path/time.
Path 1 means Wac SM5; 2 means discrete GPU legacy fallback; 0 means other
renderer. The settings status shows Wac SM5 only after a successful frame. On the local test machine, 18 seconds of live numeric readings confirmed 947 additional successful shader presentations and 65 additional fallback presentations. The test did not measure displayed frame rate or visual smoothness.

## Hover stability (Pro.228)

Pro.227 failed two regression checks when the current body and 42 DIP of valid source were available, but the fixed 48 DIP guard rejected the shader. Pro.228 preserves the same shader on a fully covered verified body and uses a neutral transparent veil when source coverage or identity fails. The request grows with the target and shrinks only after the compact pose has settled. In 12 alternating synthetic frames, the Wac shader remained active and the maximum color-channel difference was 1. All 28 hover ROI checks and 9 dock geometry checks passed. The original HLSL is unchanged.

## Capture visibility (Pro.229)

Clear mode is now capture-visible by default. The Stream switch is removed. The new `materials.clearGlassCaptureExcludedOptIn` setting defaults to false, and older real optics or Stream values do not enable monitor capture. The default software CPU renderer draws the selected transparent tint and geometry-only rim without host blur, wallpaper, or a displacement texture. The advanced option retains the exact Wac shader and requires capture exclusion. Missing or denied source returns the same clear tint and rim. Baseline cooldown alpha was 97; revised alpha is the selected 38. All 30 popup/default checks and combined regression sections passed.

## Native lens (Pro.230, historical; disabled in Pro.246)

**Current status:** the native Magnification control is disabled in production after an intermittent owned synthetic WDA_EXCLUDEFROMCAPTURE sentinel failure. The capture-visible route is tint/rim only, not linear magnification. Historical implementation details below do not describe an enabled feature. The explicit capture-excluded advanced Wac shader is unchanged.

The capture-visible Floating Pill uses a native Windows Magnification control when eligible, with a centered bounded source rectangle and the user-selected uniform zoom. Its per-effect filter excludes only the three owned lens/foreground/input HWNDs; all retain exact WDA_NONE for ordinary display capture. The mod never reads mag-control pixels. Initialization starts with an empty host region, checks filter and source, and keeps the foreground above the lens. The native lens host retires on policy, monitor, affinity, or API failure and uses the existing transparent tint and rim. Its rounded native window region is binary, inset to preserve the antialiased foreground rim. This does not reproduce WacIsland's non-linear edge refraction; that exact advanced shader is still an explicit capture-excluded mode.

Integrated tests used synthetic owned windows: 76/76 mapped stripe samples over expansion/closing, foreground marker excluded and still displayed, exact input retained, unprotected sentinel visible 9/9 and WDA_EXCLUDEFROMCAPTURE/WDA_MONITOR sentinel visible 0/9 each. Window/class/lease teardown and lock/fullscreen/screenshot/advanced transitions passed. No external or user desktop pixels were tested in the fixture.


## Pro.231: fixed native source and source-based motion

The capture-visible Clear Pill now holds one monitor-bounded native surface and source while its body grows or shrinks. The per-effect filter still excludes only the three owned windows, and each retains exact WDA_NONE. Geometry updates use merged rounded-rectangle region bands. A 1 physical pixel inward margin preserves the foreground antialiased fringe. The native edge remains binary. The geometry-only rim uses full physical-pixel resolution. InvalidateRect refreshes live native content; source setters run only during deliberate reconfiguration.

The normal Clear Pill width, height, and radius use the original WacIsland spring defaults (stiffness 290, bounce 34%). Other themes, inline lyrics, and OSD retain their own motion. The native optical anchor is fixed during morphs rather than moving with the body center. This avoids per-frame native source and child-window resize costs, but cannot reproduce WacIsland's nonlinear edge refraction in capture-visible mode.

The production fixture verified 122/122 owned stripe mappings, zero protected sentinel samples for both protected affinities, and exact full-resolution rim samples at three DPI settings. Separate D2D stress tests found zero outer-fringe intersections in 45 combinations at a one-pixel inset. The combined suite passed 414 checks. Native region API timing is a synthetic component measurement, not live frame rate.

The current `-NativeLens` regression verifies fail-closed policy and host retirement without starting Magnification or sampling pixels. `-WacMotion` retains pure geometry/animation checks.

## Pro.232: content morph

Ordinary Clear Pill expansion uses the same WacIsland critical content spring: stiffness 290 times 1.05, zero bounce, and 0.001 position tolerance. Width, height, and radius remain separate spring channels. Panel opacity follows the source height and morph phase gates. Transport and palette apply the panel alpha only once. Controls are inactive until opacity reaches 0.65, with JunkiNotch's existing geometric hit guard also retained.

JunkiNotch retains its own layout, panel dimensions, media controls, and specialized lyrics, page, OSD, and quick transitions. The source HLSL remains unchanged. Exact nonlinear refraction requires the explicit capture-excluded mode, which the original WacIsland also uses. Capture-visible Clear now uses tint/rims only; historical native magnification is disabled.

The combined suite passed 452 checks on retry. The first run encountered a transient native magnifier initialization failure (error 31); the rerun passed and verified 122/122 stripe mappings. The content fixture verifies the analytic spring at 60, 120, and 144 Hz, reversal, opacity gates, and one-pass alpha. Run `tests/Test-LyricsProviders.ps1 -WacContent`.

## Pro.233: mask recovery and capture cadence

The worker announces mask changes immediately and still invalidates all previous captured and derived pixels. The first accepted packet of each new mask epoch now announces readiness again, using the existing coalesced notification flag. Normal same-epoch frames remain timer-driven. This reduces avoidable delay after readback without retaining old pixels or relaxing capture exclusion. The final GPU presentation also rechecks the epoch.

While the Wac Pill's width, height, or radius spring is moving, capture uses the existing active power-profile interval instead of waiting for a prior pixel-change deadline. Mask changes mark recovery active even on an idle desktop. Low-power profiles retain their configured intervals. No shader, theme, layout or morph values change.

The combined suite passed 476 checks, including 24 focused recovery checks for coalesced notifications, rejected/stopped packets, both mask directions, movement, and profile isolation. Run `tests/Test-LyricsProviders.ps1 -WacRecovery`.

## Pro.234: finite recovery of GPU presenter

A live rapid expand and collapse sample showed the exact shader was inactive throughout, while the discrete renderer preference and desktop capture were still active. The GPU presenter failure latch had no automatic recovery. Pro.234 adds two bounded retry opportunities (3 and 10 seconds) after a previously successful GPU presentation, only for classified transient errors. The UI must be settled and the existing CPU fallback visible, exact capture exclusion verified, and no lock, screenshot, fullscreen hide, drag, or page transition active. Thirty seconds of healthy GPU presentation replenishes the retry budget. Initial unsupported hardware, permission denial, generic initialization failure and invalid calls do not automatically retry.

A best-effort shrink of an already verified rectangular visual envelope can defer twice, 250 ms each. The exact region is read back and must cover the current geometry, both owned windows remain excluded, and the retry is limited before controlled fallback. Growth remains fail-closed. New numeric-only QA mapping v3 reports the last GPU failure stage, HRESULT, retry count and deadline, without capturing pixels or changing prior mappings. Shader and motion source unchanged.

The combined suite passed 505 checks, including 29 focused recovery/owned-window checks. Run `tests/Test-LyricsProviders.ps1 -GpuRecovery`.

## Pro.235: Classic notch geometry

A live Classic test on Pro.234 recorded 183 additional fallback presentations and no exact shader presentations, with GPU healthy. The original Wac shader accepts symmetric rounded pills and the wrapper excluded flush notch shoulders. Pro.235 compiles a separate Classic pixel shader variant using an analytic distance to the actual closed silhouette: flat top, two concave ears, two straight sides and convex bottom arcs. Cusp coverage uses local 4×4 subpixel membership. Existing Wac refraction and lighting are retained; the flat top highlight is attenuated. The original Floating HLSL literal and Floating compilation remain byte-for-byte unchanged. Source coverage validation and scissor include both Classic ears. WDA, mask epochs and source identity checks are unchanged.

Explicit exact discrete-GPU Classic Clear mode uses the coherent Wac width, height, radius and ordinary content springs with Classic dimensions retained. Legacy themes and capture-visible Classic keep their previous motion path. The combined suite passed 535 checks. Actual offscreen GPU Classic coverage at compact/expanded states matched the independently drawn D2D body core with zero source mismatch, opaque outside, far outside, or premultiplication violations. Refraction changed 23,380 interior samples including 68 ear pixels; neutral center remained unchanged. Both missing ears and stale mask/source packets reject, and Floating is still verified. Run `tests/Test-LyricsProviders.ps1 -ClassicWac`.

## Pro.236: source-free GPU neutral pass for both contours

When the exact Wac shader is eligible but the verified source is temporarily absent or too small, a separate neutral pixel shader renders the same analytic silhouette and directional rim for Classic or Floating. The neutral shader source has no texture declaration or sampling entry point; slot zero is explicitly unbound. It uses the selected sheer tint and a bounded white reflective rim, with premultiplied alpha and no opacity floor. It cannot reproduce live refraction while the actual source is unavailable. Original exact Wac and Classic refraction shaders remain unchanged; WDA, epoch and ROI checks are unchanged. For other refusal reasons, neutral initialization failure or invalid geometry, the previous safe D2D veil remains available. Telemetry path 4 reports neutral distinctly from exact source path 1.

The combined suite passed 566 checks. Both geometries produced the selected alpha 38 at 15% tint, correct outside transparency, no premultiplication or core alpha errors, and directional rim lighting. A synthetic stale texture and mask epoch were ignored byte-for-byte by the neutral pass and rejected by the source path. CPU and capture-visible configurations do not silently select the exact neutral path. Run `tests/Test-LyricsProviders.ps1 -WacNeutral`.

## Pro.237: compact resting pose for both styles

The exact discrete-GPU Clear mode now uses Wac's 26 DIP idle-clock height and 28 DIP resting-eyes and ordinary single-media height for stock compact height only. Junki's existing widths, explicit chosen height/width, multiple badges, compact lyric, detached/peek and timer/Pomodoro surfaces retain previous sizing. Classic retains its ears and bottom-radius rule; Floating stays circular at the ends.

The actual compact target replaces the configured generic height in the Wac visible undershoot limit. A downward retarget may compress the visible bounce to at most 3 DIP below rest, while upward retargets remain continuous and the raw spring position/velocity are unchanged. The last actual compact height is retained as the opening media floor and bridge endpoint for both shapes. Autohide's short lip bypasses this floor. Existing expanded targets, source shaders, capture policy and legacy themes remain unchanged.

The combined suite passed 619 checks including 53 targeted compact checks on both shapes. Run `tests/Test-LyricsProviders.ps1 -CompactWac`.

## Pro.238: compact clock spacing and content handoff

The ordinary stock-size exact Clear clock now measures its time and period text before placing the ring and waveform. Visible elements share a centered row with 8 DIP separation. A hidden ring no longer reserves space. When date and time are disabled, the remaining ring stays centered.

The outgoing clock and resting eyes use the cached compact height instead of the generic 34 DIP value. On the ordinary clock-to-player transition, compact foreground opacity and album art opacity complement one another. The album art starts at 18 DIP, uses a smooth height-based interpolation to the existing 62 DIP endpoint, and waits for vertical clearance before appearing. The compact clock stays in its original vertical lane on the reverse transition. Classic and Floating share these content rules; expanded dimensions and source shaders remain unchanged.

Custom sizes, enlarged text, compact lyrics, secondary activities, other widgets, Pomodoro, reduced motion, high contrast, and legacy material paths retain their prior layout.

The combined suite passed 681 checks, including 62 focused checks for measured DirectWrite clock runs, centered spacing, rest-height continuity, and eligibility. Run `tests/Test-LyricsProviders.ps1 -CompactLayout`.

## Pro.240: fresh-only optical recovery

During a 65-second live test, the user reported the intermittent zoom again. The numeric probe recorded 1,492 inside-content samples, all hitting the input window. While Classic and Floating held their settled 416×172 and 396×172 pixel shapes, respectively, 10 changes in the NoFrame fallback counter added 26 presentations. The mask epoch changed during each event. Those source interruptions are separate from the intended Nusa dock expansion. Pro.239's fixed dock was reverted.

After a previously successful exact presentation, loss of a verified source still immediately clears all captured pixels and derived resources, and renders the neutral source-free contour. As soon as a current sanitized packet passes all identity and ROI checks, the shader holds neutral for 70 ms, then interpolates toward the fresh exact Wac result for 100 ms. Each mixed frame clears to neutral first and blends only the currently verified SRV, with premultiplied color and alpha. A new mask transition resets the phase. No previous captured texture is sampled or retained. Full weight uses the original shader and replacement draw without an extra neutral pass; the transition completes only on successful exact presentation. Cold initialization and reduced motion remain immediate. The geometry, Nusa dock animation, original Wac HLSL, WDA, and all capture guards are unchanged.

The numeric QA v4 mapping extends v3 without changing its prior layout. It tracks hold and mixed presentations separately from exact and failed-source presentations. Path 5 reports a mixed recovery; path 4 with reason 0 reports a fresh neutral hold. Recovery can soften the return of live optics but cannot eliminate the immediate neutral frame when Windows invalidates a source.

The combined suite passed 752 checks, including 71 focused recovery checks. Actual discrete-GPU synthetic fixtures for both shapes compared five intermediate weights with independently rendered neutral and exact endpoints. Maximum channel error was one byte, with zero premultiplication errors. Weight zero matched neutral byte-for-byte and weight one matched exact Wac byte-for-byte. Old-epoch and invalid ROI/publication keys were rejected. Run `tests/Test-LyricsProviders.ps1 -OpticsRecovery`.

## Pro.241: arm recovery after a presented gap

Two 60-second Pro.240 trials recorded 3,372 numeric observations. During the reported jerk at 00:09:47 ICT, Floating retained a 396×172 pixel input region and correct hit target while the source fallback count increased by seven and the mask epoch count by four. The intended Nusa dock animation remains separate.

Pro.240 armed its 70 ms neutral hold and 100 ms fresh-source interpolation at mask invalidation or source rejection, before the frame was presented. If a newly sanitized packet arrived in the same UI cycle, that behavior could create an artificial neutral hold even though an exact frame was available.

Pro.241 arms recovery only after successful presentation of an actual source-availability fallback following a prior exact presentation. Invalidation, discarded draws, and failed presentation do not arm the transition. If a new verified packet arrives before a fallback is presented, the original Wac shader continues at full weight. During an existing recovery, a new verified epoch can continue the time-only phase unless another real fallback is presented. The mask transition still immediately purges every old source and derived capture resource. All capture identity, WDA and final epoch checks remain unchanged. Policy exit, renderer destruction, and non-source failures reset the recovery state.

Numeric QA v5 classifies mask-change metadata as initial, pointer-only, desktop or other and records bounded acquisition-to-publication, acquisition-to-adoption and publication-to-adoption durations. Counters are per worker generation. No pixels or window titles are logged, and no protection signal is ignored. Geometry, Nusa animation, exact Wac HLSL and discrete renderer are unchanged.

The combined suite passed 792 checks, including 111 focused visible-gap/recovery checks. Actual offscreen GPU Present tests for both shapes verified same-tick purge/adopt remains bit-exact with no hold, failed or unpresented neutral draws do not arm, and successful actual fallback arms only then. Old keys failed every blend weight, fresh same-epoch/new-epoch samples preserve the permitted time-only phase, and a second visible gap restarts it. All prior blend endpoint checks passed. Run `tests/Test-LyricsProviders.ps1 -OpticsRecovery`.

## Pro.242 experiment and Pro.243: Auto output GPU

The Pro.242 temporary comparison selected the GPU owning the target monitor. On the test laptop, the actual WacIsland process and both displays used Intel UHD Graphics; the GTX 1650 owned no display. The same-device DDA route copies a verified, monitor-clipped ROI directly to a private GPU texture and D2D compatibility canvas. It avoids CPU pixel readback and cross-adapter upload. The user reported that this comparison felt stable. Pro.243 integrates the route as Auto without a diagnostic compile-time override.

The saved renderer values are dGPU=0, CPU=1 and Auto=2. Missing or invalid values use Auto. Explicit prior dGPU and CPU choices remain unchanged. Auto selects the hardware adapter owning the configured monitor, and safely falls back when the requested GPU or exact material is unavailable. The actual renderer is shown in Settings. Changes to renderer or monitor rebuild the presentation surface, retire the old source before resource changes, and reset the retry latch on a new renderer choice. The capture opt-in, source protection, CPU/dGPU paths and Nusa motion remain intact. Physical sleep/resume requires local user verification; synthetic tests exercise the lock and capture-policy boundary without changing system state.

Auto's direct capture polls at 20 ms idle on the quality profile, and at bounded monitor-frame intervals while active. Balanced uses 33 ms idle or 20 ms active; low-power values and dGPU cadence are unchanged. For a current, unmasked, unchanged ROI, Windows dirty/move metadata may establish that desktop changes do not intersect the crop. Those frames do not cause a new upload or redraw. Unavailable or malformed metadata, a new ROI identity, or any mask change requires a fresh safe copy. A masked desktop presentation also refreshes. This avoids unnecessary work without bypassing protection.

The 930 combined checks passed, including 85 direct-GPU crop checks and 53 Auto renderer/cadence/lifecycle checks. Actual synthetic excluded windows exercised Auto→dGPU→CPU→Auto, monitor mismatch and safe unavailable-output fallback. Settings hit regions cover all three renderer choices, and GPU crop equivalence and stale-source guards remain tested. Run the focused fixtures via tests/Test-LyricsProviders.ps1 -OutputGpu and -AutoRenderer.

# ReviTape Lite - Progress

## 2026-12-08
- Lite proposal (load breakdown + measured oversampling / NR costs
  + spec draft with ★ recommendations) presented in the dedicated
  side chat "ReviTape Lite (準備中)" and APPROVED by the user with
  "おすすめのまま進めて": 2x oversampling fixed, combinations kept
  in full, NR removed, Deck crosstalk + instance Link removed,
  Print-Thru / Azimuth / Mod Noise / Sync / Format (fixed Half) /
  EQ Std (fixed IEC) removed, Auto Level removed, Tape Level
  meter kept, 12 factory presets + user presets + A/B kept,
  name ReviTape Lite / code RTLT.
- Base: ReviTape v1.2.1 source (~/workspace/vst-revitape/, 128
  tests passing) copied as the starting point (derivative-by-copy
  pattern); the original project was NOT modified. The copy's
  build/ directory and logs were not carried over.

## 2026-12-08 - v1.0.0 source implementation

### What was implemented
- New project ~/workspace/vst-revitape-lite/: classes/targets
  renamed ReviTape -> ReviTapeLite consistently (processor,
  editor, CMake project/target, test/capture targets and their
  REVITAPELITE_BUILD_* options, JucePlugin_* defines, plugin
  code RTAP -> RTLT / hex 0x52544C54, bundle
  com.keiso.revitape-lite, PRODUCT_NAME "ReviTape Lite",
  version 1.0.0, workflow artifact ReviTapeLite-macOS).
- PluginDSP.h rewritten clean for Lite (no dead code for removed
  features - the NR companders, deck bleed, print-through,
  azimuth, mod-noise, link support code are deleted, not
  bypassed):
  - Oversampling: JUCE Oversampling (2, 1,
    filterHalfBandPolyphaseIIR) = **2x fixed**; tape section
    runs at sampleRate * 2.0.
  - Same combination tables and indices as ReviTape v1.2.1
    (machines 7, tapes 5, speeds 3, Cal +3/+6/+9).
  - Format fixed to Half by constants: hiss factor 0.55, bump
    factor 1.0 (dropped from the coefficient formula), L/R
    crosstalk kept as a fixed stage at -70 dB (0.000316, ~3 kHz
    LP). Head fixed to Repro and EQ fixed to IEC by simply not
    applying the Sync / NAB offsets in rebuildCoefficients.
  - Wow/flutter + hiss unchanged (minus the mod-noise envelope
    code). Tape Level meter tap unchanged.
- PluginProcessor: parameters reduced to bypass / mix / output /
  machine / tape / speed / drive / bias / wow / noise / cal /
  preset. No LinkRegistry include, no deck registry, no
  AsyncUpdater, no Auto Level scratch; snapshots cover every
  parameter except the preset selector with NO exclusions.
  Meter ballistics and guides kept verbatim (ceilings
  {111 +5, 206 +8, 456/911 +11, GP9 +13}, sweet tops
  {111 0, 206 +2, 456/911 +3, GP9 +5}).
- Factory presets: the 12 Lite rows of SPEC section 6. Every row
  sets Machine/Tape/Speed/Cal/Drive/Bias/Wow/Noise + Mix 100;
  Output never touched.
- PluginEditor: 680x516 window; rows = title, preset + A/>/B +
  ON, Machine/Tape dropdowns, Speed segmented, Cal segmented,
  Tape Level meter + hint, knob row A (Drive/Bias/Wow-Flutter/
  Noise), knob row B (Mix/Output). Arithmetic layout budget in
  the PluginEditor.cpp header comment.

### Interpretation choices (recorded per the standing rule)
1. "Vintage Tube" preset: the task list names it without a
   ReviTape counterpart of that exact name; it uses ReviTape's
   "60s British Tube" values (Swiss Tube / 206 / 15 ips /
   Cal +3 / Drive +7, Noise 8).
2. "Clean Master": ReviTape's "90s Clean Master" values
   (Swiss Modern / GP9 / 30 ips / Cal +9 / Drive +4) with its
   NR SR dropped (Lite has no NR).
3. Knob row B places Mix / Output in the first two columns of
   row A's 4-column grid, so all six knobs are the same size;
   the right half of row B is intentionally empty.
4. Meter hint text is initialised in the editor constructor for
   the current tape. In ReviTape the hint stayed blank until
   the first 15 Hz timer tick (harmless in a DAW, but blank in
   the headless capture); Lite sets it up front and the timer
   still refreshes it on tape changes.
5. CMake: the test/capture targets define
   JucePlugin_Name="ReviTape Lite" as a quoted CMake argument
   ("JucePlugin_Name=\"ReviTape Lite\"") so the space survives;
   the built VST3 binary's strings verify the name and version
   1.0.0.
6. GP9's THD at Drive +12 measures lower here (0.0441) than in
   ReviTape v1.0.0's test (0.0768): expected - Lite's setCommon
   (like v1.2.x) runs Cal +6, which is a -3 dB alignment offset
   against GP9's +9 standard, so the same Drive meets more
   headroom. The ordering checks (456/911 > GP9) hold.

### Local verification results (Linux)
- Build: VST3 + Standalone + test harness + capture tool all
  built successfully (Release, serial -j1 builds in this tree).
  Artefacts under build/ReviTapeLite_artefacts/. The VST3
  binary's strings contain "ReviTape Lite" and "1.0.0".
- DSP tests: **57 checks, 0 failures - ALL CHECKS PASSED.**
  Key measured values (48 kHz):
  - Bypass: max difference vs dry input = 0.00000000 (exact).
  - Reported latency = **3 samples**, equal to the 2x
    oversampler's latency (ReviTape's 4x reported 4).
  - Gain at 1 kHz, Drive 0 (Swiss/456/15 ips) = 0.9993.
  - THD (1 kHz, amp 0.5): Drive 0 = 0.0129, Drive +12 = 0.1229.
    At Drive +12 by tape: 456 = 0.1229, GP9 = 0.0441,
    911 = 0.1323 (ordering as specified; see note 6 for GP9).
  - Head bump ratio vs 1 kHz: 7.5 ips @105 Hz = 1.427,
    15 ips @58 Hz = 1.302, 30 ips @30 Hz = 1.098; peak moves
    down with speed; Japanese 1.146 < Swiss 1.302 at 15 ips.
  - HF response at 12 kHz rel 1 kHz: 7.5 ips = -4.57 dB,
    15 ips = -1.21 dB, 30 ips = +0.59 dB (same pattern as
    ReviTape; the small + at 30 ips is the record shelf's
    transition region).
  - Bias: THD at Drive +8 rises 0.0658 (bias 0) -> 0.1202
    (bias -50); gain at 12 kHz falls 0.870 (bias 0) -> 0.670
    (bias +50).
  - Cal on 456 at Drive +8: THD +3 = 0.0373 < +6 = 0.0658
    < +9 = 0.1069.
  - Wow/flutter (DFT-phase delay spread over 1 s at 100 Hz):
    0 % = 0.000 samples, 100 % = 10.238 samples.
  - Noise: silence RMS = 0.00000000 at Noise 0 (exact),
    0.001257 at Noise 60 (Half hiss factor 0.55, so quieter
    than ReviTape's Multi figure, as fixed by the spec).
  - Switching Machine+Tape+Speed mid-stream: max sample step
    0.1252 vs steady-state 0.1261 (no click).
  - Aliasing (11 kHz in, Drive +18, alias at 15 kHz):
    **0.000181 at 2x vs 0.133385 without oversampling =
    57.3 dB lower** (requirement was >= 20 dB; the preparation
    bench measured -60.7 dB for 2x through a slightly different
    harness - same order, small harness difference).
  - Extremes (Drive +24, Bias -50, Wow/Noise 100, 7.5 ips):
    finite, peak 1.662.
  - All 12 factory presets produce finite output; preset value
    checks for Lo-Fi Reel / Hot Print / Vintage Tube pass.
  - Snapshot, A/B copy+switch, user preset save/load/delete,
    and state round trips pass; machine choices = 7 (index 2
    "American Master"), tape choices = 5 (206, 111 appended).
  - Tape Level meter: 1 kHz amp 0.5 reads +8.60 dB over the
    456 reference (peak +8.62) - same as ReviTape's figure.
- CPU bench: NOT re-run for Lite (the preparation measurements
  stand, per the task allowance): 4x core ≈ 7.8 %/instance,
  2x core ≈ 4.0 %, NR A +73 % when on, all-on 4x ≈ 14.7 %
  (Linux bench box, 48 kHz stereo, Drive +12).
- UI capture: ui-capture.png rendered at 680x516 (2x =
  1360x1032) and visually checked - title "ReviTape Lite",
  preset row with A / ">" (28 px) / B and ON toggle, Machine /
  Tape dropdowns, Speed and Cal segmented rows (15 / +6
  selected), Tape Level meter with sweet-zone and ceiling
  zones drawn and the hint "peaks to +3, ceiling +11" visible,
  knob rows A (Drive/Bias/Wow-Flutter/Noise) and B
  (Mix/Output), version label v1.0.0 - no overflow, overlap or
  clipped labels.

### Final state
- v1.0.0 source implementation COMPLETE and verified locally
  (Linux build of VST3 / Standalone / test / capture targets,
  57/57 checks, UI capture). GitHub upload NOT done, Mac build
  NOT started - both wait for a separate user instruction.
  DAW check by the user is required after a Mac build.

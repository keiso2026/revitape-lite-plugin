# ReviTape Lite - Specification v1.0

Status: APPROVED by the user on 2026-12-08 ("おすすめのまま進めて" -
proceed as recommended, all ★ decision points of the Lite proposal
in the "ReviTape Lite" side chat). v1.0.0 source implementation
COMPLETED locally on 2026-12-08 (Linux build + DSP tests + UI
capture; see PROGRESS.md). GitHub upload and Mac build have NOT
been done and wait for a separate user instruction.
Base code: ReviTape v1.2.1 (~/workspace/vst-revitape/), copied and
reduced per this specification - the agreed derivative-by-copy
pattern. The original project is untouched.
Date: 2026-12-08

## 1. Basic Information
- Name: ReviTape Lite
- Series: lightweight derivative of ReviTape (tape saturator).
  A separate plugin from ReviTape: different plugin code, bundle
  ID and repository, so DAWs keep the two apart.
- Type: Analog tape saturator modelled as the combination of
  recorder (machine) x tape formulation x tape speed x
  calibration, with the feature set and CPU cost deliberately
  reduced (section 3). The product name and GUI do NOT use
  "Studer", "Otari", "Ampex", "Sony" or any tape brand name
  (trademarks); those machines and tapes are the sonic models
  only, mentioned only in this internal specification. This is a
  behavioural / character model, NOT a measured clone.
- Vendor: keiso (internal metadata only. GUI shows the plugin
  name only)
- Manufacturer code: Keis (unchanged) / Plugin code: RTLT
  (hex 0x52544C54)
- Formats: VST3 / AU / Standalone, JUCE 8.0.10, GitHub Actions
  (macos-15-intel; if that runner fails to start, do not re-queue
  the same runner indefinitely)
- Minimum macOS: Intel 10.13 or later / Apple Silicon 11 or
  later, fixed in both CMakeLists.txt (before project()) and
  the workflow; verified with vtool after the Mac build. An
  empty/unparseable vtool result counts as unverified, not passed.
- Universal binary (do not switch to Intel-only)
- Bundle ID: com.keiso.revitape-lite
- Repository: keiso2026/revitape-lite-plugin (Public, needed for
  free GitHub Actions builds) - NOT created yet; creation waits
  for a separate user instruction.
- Version display: small version label in the bottom-right corner
  of the GUI, taken from the project version definition
  (no hard-coded copy)
- Licence: AGPLv3 from the start (LICENSE file and README
  licence section, same as all other keiso plugins)

## 2. The combination model (kept in full from ReviTape)

The tape sound is a product of machine x tape x speed x Cal.
The tables and indices are IDENTICAL to ReviTape v1.2.1:

- Machine (7): 0 Swiss MTR (Studer A80/A800 type, 1970s-80s
  multitrack), 1 Japanese MTR (Otari MTR-90 type, 1980s),
  2 American Master (Ampex ATR-102 type, late 1970s mastering),
  3 American Tube (Ampex 300/350 type, 1950s, tube),
  4 Swiss Tube (Studer J37/C37 type, 1960s, tube),
  5 American MTR (Ampex MM1200 type, 1970s multitrack),
  6 Swiss Modern (Studer A827 type, 1990s).
- Tape (5): 0 = 456 (+6 standard, knee 1.10), 1 = GP9 (+9,
  knee 1.58), 2 = 911 (+6, knee 1.04), 3 = 206 (+3, knee 0.78),
  4 = 111 (+0, knee 0.55). Knee order 111 < 206 < 456/911 < GP9
  follows the operating levels.
- Speed (3): 0 = 7.5 ips, 1 = 15 ips (default), 2 = 30 ips.
  Head-bump frequency/gain, HF loss and wow/flutter character
  follow the same tables as ReviTape.
- Cal (3): +3 / +6 / +9, default +6. Offset = Cal - the tape's
  standard level, applied as extra drive into the saturation
  stage only (not overall gain).

Honest note (measured during the Lite preparation): REDUCING
the combination choices would NOT have saved any CPU. Machine /
tape / speed / Cal only select coefficients and scalar targets;
the per-sample work is identical for every combination. The full
set is therefore kept - the Lite savings come from section 3,
not from narrowing the combinations.

## 3. What Lite removes vs ReviTape, and why

Kept from ReviTape: the tape saturation core (record EQ ->
simplified hysteresis-style stateful soft clip, split LF/HF with
the HF path saturating earlier -> repro EQ with head bump + HF
loss), Drive / Bias / Wow-Flutter / Noise / Mix / Output, Cal,
the Tape Level meter (same guides and ballistics), user presets,
A/B comparison, ON/OFF ~40 ms crossfade with DSP running while
bypassed.

Removed:

| Removed | Real CPU saving? | Reason |
|---|---|---|
| Oversampling 4x -> **2x fixed** | **YES - the main saving.** Measured on the Linux bench box (48 kHz stereo, Drive +12, 10 s renders): 4x core ≈ 7.8 %/instance, 2x core ≈ 4.0 % (about half). Aliasing (11 kHz in, Drive +18, fold-back at 15 kHz): 4x = -61.5 dB vs no-OS, 2x = -60.7 dB - only 0.8 dB worse. | Predictable, clearly lower load; the quality cost at 2x measured negligible for this test. No 2x/4x switch: a switch would invite leaving it at 4x and doubles the test surface. |
| NR (Off / NR A / NR SR / NR Wide companders) | **YES - the second saving.** NR A measured +73 % on top of the 4x core when on (7.8 % -> 13.6 %); all-features-on 4x measured ≈ 14.7 %/instance. | The 4-band companders run log/exp envelope maths per sample at the base rate, before AND after the tape stage. |
| Deck crosstalk (Deck/Track/Xtalk, shared registry, auto-assignment) | Only when used (zero when off) | Complexity and the shared-registry block exchange go away with the multitrack workflow Lite does not target. |
| Instance Link (groups/scopes, A/B linking) | ~None (message-thread polling) | Complexity only; Lite is a single-insert effect. |
| Auto Level | ~None steady-state (its scratch re-measurement runs on the message thread) | Removes the measurement machinery and the "does it actually work?" question from Lite; Output is manual. |
| Print-Thru | ~None (measured within noise) | Complexity / one 0.9 s delay buffer less. NOT a CPU decision - stated honestly. |
| Azimuth | ~None | Complexity only. |
| Mod Noise | ~None | Complexity only. |
| Head Sync (Sync playback) | None (coefficient offsets) | Fixed to Repro. |
| Format selection | None (coefficients + one LP pair) | Fixed to **Half**: hiss factor 0.55, head-bump factor 1.0, L/R crosstalk -70 dB (0.000316, ~3 kHz LP, kept as a fixed stage). |
| EQ Std selection | None (coefficient offsets) | Fixed to **IEC** (the neutral base; no NAB offsets). ReviTape presets that used NAB are adapted to IEC here. |

Expected total: a typical Lite instance (NR was off anyway)
costs about **half** of a ReviTape core instance; against a
ReviTape instance with NR on or everything on, about **1/3**.

## 4. Signal flow / DSP
```
Audio in
  -> Input gain (Drive)
  -> [2x oversampled: Record EQ (machine x speed pre-emphasis)
     -> Tape saturation (simplified hysteresis-style stateful
        soft clip; knee and distortion rise set by tape type;
        Cal offset applied to its drive; HF saturates earlier
        than LF, amount set by speed)
     -> Reproduction EQ (head bump + HF loss, machine x speed;
        IEC, Repro head, Half bump factor 1.0)]
  -> Wow / Flutter (very short modulated delay, machine
     stability x speed; amount is a user knob, default 0; at 0
     the delay is bypassed in effect - the line is written but
     not read)
  -> Hiss (tape-type noise x Half factor 0.55, only when Noise
     is above 0; default 0)
  -> Fixed Half L/R crosstalk (low-passed bleed, -70 dB)
  -> Mix (dry/wet, default 100 %)
  -> Output trim -> Audio out
```
- Oversampling: the EQ + saturation section runs at **2x**,
  fixed. Latency introduced by the oversampler is reported to
  the host, not hidden.
- Stereo: stereo in / stereo out, saturation processed per
  channel with the same state model. Mono in is handled as
  dual-mono through the same path (processor mirrors it).
- Sample rates: 44.1 kHz to 192 kHz (coefficients / oversampling
  recomputed per rate).
- Denormal protection included.
- ON/OFF: about 40 ms crossfade, DSP keeps running while
  bypassed (common rule for all keiso plugins).
- Parameter smoothing: Drive / Bias / Mix / Output smoothed
  over a few ms so moving them while playing does not click.
  Machine / Tape / Speed switching crossfades the biquad
  coefficients briefly (about 20 ms).
- No file IO, no allocation in process().

## 5. Parameters
| Parameter | Range | Default | Notes |
|---|---|---|---|
| Machine | 7 choices (section 2) | Swiss MTR | Dropdown |
| Tape | 456 / GP9 / 911 / 206 / 111 | 456 | Dropdown |
| Speed | 7.5 / 15 / 30 ips | 15 ips | Segmented switch |
| Cal | +3 / +6 / +9 | +6 | Segmented switch |
| Drive | -12 to +24 dB | 0 dB | Level into the tape relative to the tape's operating level |
| Bias | -50 to +50 (relative) | 0 | Under-bias: more distortion, brighter but rougher. Over-bias: smoother, more HF loss |
| Wow/Flutter | 0-100 % | 0 % | Amount knob, default OFF in effect |
| Noise | 0-100 % | 0 % | Tape hiss amount, default OFF in effect |
| Mix | 0-100 % | 100 % | Parallel tape colour when lowered |
| Output | -24 to +24 dB | 0 dB | Manual trim. NO auto level in Lite |
| ON/OFF | - | ON | About 40 ms crossfade |

Tape Level meter (GUI only, no audio parameter): shows the level
actually hitting the tape (post-Drive / post-record-EQ / post-Cal,
pre-saturation, max of L/R), VU-like ballistics (fast attack
~10 ms, slow release ~300 ms) plus a peak-hold tick. 0 on the
meter = the selected Cal reference level for the selected tape.
Guides per tape (same as ReviTape): 3% THD (MOL) ceilings
{111 +5, 206 +8, 456/911 +11, GP9 +13} dB, sweet-zone tops
{111 0, 206 +2, 456/911 +3, GP9 +5} dB, sweet zone from -6 dB.
A short hint under the meter states the tape's figures.

## 6. Presets (12 factory presets)
Adapted from ReviTape's corresponding presets to Lite's
parameter set only (Format fixed Half, EQ fixed IEC, no NR /
Print-Thru / Mod Noise). Every preset sets Machine / Tape /
Speed / Cal / Drive / Bias / Wow / Noise (defaults Bias 0,
Wow 0, Noise 0 unless listed) and Mix 100; Output is never
touched.

| # | Name | Machine | Tape | Speed | Cal | Drive | Extras |
|---|---|---|---|---|---|---|---|
| 1 | Init | Swiss MTR | 456 | 15 | +6 | 0 | - |
| 2 | Master Glue | Swiss MTR | 456 | 30 | +6 | +4 | - |
| 3 | Warm Bus | Swiss MTR | 456 | 15 | +6 | +8 | - |
| 4 | Hot Print | American Master | 456 | 15 | +9 | +12 | - |
| 5 | Clean Master | Swiss Modern | GP9 | 30 | +9 | +4 | - |
| 6 | Vocal Tape | Japanese MTR | 456 | 15 | +6 | +7 | - |
| 7 | Punchy Drums | American MTR | 456 | 15 | +6 | +12 | - |
| 8 | Bass Weight | American Master | 911 | 15 | +6 | +10 | - |
| 9 | Acoustic Natural | Japanese MTR | 911 | 30 | +6 | +3 | - |
| 10 | Vintage Tube | Swiss Tube | 206 | 15 | +3 | +7 | Noise 8 |
| 11 | Lo-Fi Reel | Swiss MTR | 456 | 7.5 | +6 | +12 | Bias -20, Wow 35, Noise 20 |
| 12 | Hot Vocal Print | American Master | 456 | 15 | +9 | +14 | - |

Plus the standard features (standing user rule, 2026-12-03):
- User presets: save current settings under a user-given name,
  shown in the same preset menu below a separator as
  "User: <name>", with save / delete. Stored as one JSON file
  per preset in the user's application data folder under
  keiso/ReviTape Lite/User Presets. No file IO on the audio
  thread.
- A/B comparison: two snapshots A and B, edits auto-kept in the
  selected side, one-button toggle, A->B copy button (">",
  28 px), contents stored in the plugin state so they survive
  DAW project save/load.

## 7. GUI
```
        ReviTape Lite                       [ ON/OFF ]
        Preset [________ v]        [A] [>] [B]

        Machine [ Swiss MTR v ]  Tape [ 456 v ]
        Speed   [ 7.5 | 15 | 30 ] ips
        Cal     [ +3 | +6 | +9 ]

        Tape Level [======bar======]  peaks to +3, ceiling +11

        [ Drive ] [ Bias ] [ Wow/Flutter ] [ Noise ]
        [ Mix ]   [ Output ]
                                            v1.0.0
```
- Title: "ReviTape Lite" only (no developer name, no machine or
  tape brand names).
- Window 680x516; the arithmetic layout budget is in the
  PluginEditor.cpp header comment and is verified before every
  build (plus a rendered ui-capture.png visual check).

## 8. Verification before delivery
- Linux local build first (VST3 / Standalone) as a code check only.
- DSP sanity checks: bypass exact; at Drive 0 dB the output is
  close to unity apart from the combination EQ; saturation (THD)
  rises with Drive and rises earlier on 456 / 911 than on GP9 at
  the same Drive; Cal +9 raises THD vs +6 on 456, +3 lowers it;
  head bump frequency moves down from 7.5 to 15 to 30 ips and its
  amount follows the machine table; HF loss is largest at
  7.5 ips and smallest at 30 ips; Bias negative increases THD
  and Bias positive increases HF loss; Wow/Flutter at 0 % is
  steady in the delay path (transparent), at 100 % it wanders;
  Noise at 0 % adds nothing; switching Machine / Tape / Speed
  does not click; extremes stay finite; all 12 factory presets
  produce finite output; user preset + A/B + snapshot + state
  round trips; meter moves in range.
- Aliasing check at **2x**: 11 kHz input, Drive +18 - the alias
  at 15 kHz must be at least 10x (-20 dB) lower than the
  no-oversampling render (measured expectation ≈ -60 dB).
- Latency check: the latency reported to the host equals the
  2x oversampler's latency.
- GUI layout budget verified arithmetically before the Mac
  build; ui-capture.png rendered and visually checked.
- Mac build on GitHub Actions (separate user instruction);
  vtool minos reported separately for Intel and Apple Silicon.
  An empty result is reported as unverified, not passed.
- Artifact confirmed to contain VST3 and AU before delivery.
- DAW check by the user is still required after delivery; do
  not call the plugin finished before that confirmation.

## 9. Confirmed / standing rules applied
1. No trademark names in the product name or GUI; real machines
   and tapes are sonic models only.
2. Standard features from the start: 10+ factory presets (12),
   user presets, A/B comparison with A->B copy, ON/OFF about
   40 ms crossfade with DSP running while bypassed, Mix default
   100 %, small version display from the project definition.
3. This is a NEW plugin at v1.0.0: parameters are defined
   cleanly in one order; there is no state-compatibility or
   migration code for ReviTape projects (Lite and ReviTape are
   different plugins to the DAW).
4. GitHub upload and Mac build do NOT start on this
   specification alone; both wait for a separate user
   instruction.

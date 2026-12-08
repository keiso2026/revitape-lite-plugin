# ReviTape Lite

<!-- One-paragraph description. No trademark product names in the
     product name or GUI; a hardware model may be mentioned here and
     in the SPEC as "in the style of ..." only. -->
Lightweight analog tape saturator in the style of classic studio tape machines, combining recorder, tape formulation and tape speed models. ReviTape Lite is the reduced-CPU derivative of ReviTape: the same tape-saturation core and the same machine x tape x speed combinations, with the heavy and complex extras removed.

<!-- Feature bullets: keep the standard ones, add this plugin's. -->
- ON/OFF with a ~40 ms crossfade (DSP keeps running while bypassed)
- Seven recorder models spanning the 1950s to the 1990s, each
  carrying its era with it (no separate era switch - the machine
  IS the era): Swiss MTR, Japanese MTR, American Master,
  American Tube (1950s), Swiss Tube (1960s), American MTR and
  Swiss Modern (1990s). Five tape formulations (456 / GP9 / 911 /
  206 / 111) and three tape speeds (7.5 / 15 / 30 ips), combined
  freely - the full ReviTape combination set
- Cal (+3 / +6 / +9): the alignment level. Running a tape hotter
  than its standard level (e.g. 456 at +9) saturates it earlier,
  exactly as in a studio alignment
- Drive, Bias, Wow/Flutter and Noise controls; the tape section
  (EQ + saturation) runs at a **fixed 2x oversampling**, with the
  latency reported to the host
- Tape Level meter: shows the level hitting the tape (after
  Drive, before saturation) against the selected tape's own
  alignment reference (0 dB). The green band is the sweet zone
  (up to the tape's recommended peak level), the red band
  starts at the tape's approximate 3 % distortion ceiling
  (111: +5, 206: +8, 456/911: +11, GP9: +13 dB over
  reference). Peaks inside the green band print clean; pushing
  into the red is where the tape audibly saturates
- 12 factory presets (Init, Master Glue, Warm Bus, Hot Print,
  Clean Master, Vocal Tape, Punchy Drums, Bass Weight,
  Acoustic Natural, Vintage Tube, Lo-Fi Reel, Hot Vocal Print),
  adapted from ReviTape's presets. User preset save/delete
  ("User: <name>"), A/B comparison with A->B copy (persisted in
  the DAW project)

What Lite removes vs ReviTape, honestly:

- **Oversampling 4x -> 2x** is the main CPU saving: on the
  preparation bench (Linux, 48 kHz stereo, Drive +12) the core
  cost roughly halved (about 7.8 % -> about 4.0 % per instance;
  absolute figures differ on a Mac, the ratio is the guide).
  Aliasing stays well suppressed: with an 11 kHz input at
  Drive +18, the fold-back component measured 57 dB lower than
  the no-oversampling render in the Lite test suite (the 4x
  version measured about 61 dB in the same test family - a
  small difference for half the cost).
- **Noise reduction (NR) is removed.** It was the second-largest
  cost (NR A measured +73 % on top of the core when on). If you
  need hiss reduction with tape character, use ReviTape.
- Also removed for simplicity (these cost little or no CPU, and
  are NOT the reason Lite is lighter): instance linking, Deck
  crosstalk between instances, Auto Level, Print-Thru, Azimuth,
  Mod Noise, Sync head mode, the Format axis (fixed to Half:
  hiss factor, head bump and -70 dB L/R crosstalk of a 1/2-inch
  deck) and the EQ Std axis (fixed to IEC). Output level is
  manual only.
- Narrowing the machine / tape / speed combinations would not
  have saved CPU at all (they only select coefficients), so the
  combinations were kept in full.

Formats: VST3 / AU / Standalone (JUCE 8.0.10).
Minimum macOS: Intel 10.13 or later / Apple Silicon 11 or later
(deployment target 10.13, verified with vtool after a Mac build).

Status: v1.0.0 source implemented and verified locally on Linux (57 DSP checks, UI capture). The Mac build has not been run yet - it waits for a separate instruction. See SPEC.md and PROGRESS.md.

## 手順

### 1. Actions でビルドを実行する

- ファイルをアップロード（main ブランチへの push）すると自動でビルドが始まります
- 手動実行は、リポジトリの **Actions** タブ →「Build macOS plugin」→「Run workflow」

### 2. 成果物をダウンロードする

1. Actions タブで完了した実行（run）を開きます
2. ページ下部の **Artifacts** から `ReviTapeLite-macOS` をダウンロードします（要GitHubログイン）
3. zip を展開すると、中に次の2つが入っています
   - `ReviTape Lite.vst3`
   - `ReviTape Lite.component`

### 3. Mac にインストールする

| ファイル | コピー先 |
|---|---|
| `ReviTape Lite.vst3` | `~/Library/Audio/Plug-Ins/VST3/` |
| `ReviTape Lite.component` | `~/Library/Audio/Plug-Ins/Components/` |

すでに古い版が入っている場合は、先に古い版を削除してからコピーしてください。

### 4. 隔離属性を外す（未署名ビルドのため必要）

そのままコピー＆ペーストで使えます。

```sh
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/"ReviTape Lite.vst3"
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/"ReviTape Lite.component"
```

### 5. DAW で確認する

1. Studio One などの DAW を起動します（起動時にスキャンされます）。すでに起動していた場合はプラグインの再スキャンを実行してください
2. エフェクト一覧に **ReviTape Lite**（keiso 製）が表示されれば成功です
3. ReviTape Lite が表示され、音が出ること。Machine / Tape / Speed の組み合わせで音色が変わること、Drive を上げると飽和が増えること、Bias で歪みと高域が連動して変わること、Wow/Flutter と Noise は 0 % で無効なこと、Cal +9 で 456 が早く飽和すること、Tape Level メーターが Drive に追従し、テープごとの推奨ゾーン（緑）と天井（赤）が切り替わること、プリセット12種と A/B 比較が使えることを確認してください
4. 負荷の確認：ReviTape と同じ設定（同じ Machine / Tape / Speed / Drive）で挿し比べ、DAW の CPU メーターで Lite の方が軽いこと（目安として半分程度）を確認してください

## Changelog

### v1.0.0

- First release. Lightweight derivative of ReviTape v1.2.1: same machine (7) x tape (5) x speed (3) combination model, same Drive / Bias / Wow-Flutter / Noise / Cal controls and Tape Level meter, with the tape section at a fixed 2x oversampling instead of 4x, and without NR, instance linking, Deck crosstalk, Auto Level, Print-Thru, Azimuth, Mod Noise, Sync head, Format selection (fixed to Half) and EQ Std selection (fixed to IEC). 12 factory presets adapted from ReviTape, user presets and A/B comparison.

## Licence

AGPLv3. See LICENSE.

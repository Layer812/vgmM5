# vgmM5

## 全機種開発引き継ぎ / All-device development handoff (2026-12-18)

本プロジェクトの全対応機種（AtomS3R / Cardputer / CoreS3 / Module Audio / Tab5）を他の開発ツールに引き継ぐ際は、まず次のGit管理ファイルを参照してください。公開済みmainと実機未確認の開発ブランチを混同しないでください。

- [rule.txt — 全機種開発規約・安全制約](rule.txt)
- [handoff.txt — 機種別実装構造、現在地、実機の合否、過去の失敗](handoff.txt)
- [backlog.txt — 全機種の今後の実装課題と検証条件](backlog.txt)
- [source_manifest.txt — mainの全trackedファイルと99ブランチ固定SHA索引](source_manifest.txt)
- [archive/project-upload-20260730/README.txt — 旧プロジェクト添付ソース21点の照合と保管](archive/project-upload-20260730/README.txt)

**Source / reproducibility:** The repository holds the production source for every listed device; experimental changes remain at the exact Git commits shown in the handoff/manifest files. A native build PASS or WAV match is **not** hardware audio validation. Never merge a Draft trial or overwrite a device partition without checking its actual boot mode and protected data.

vgm and mdx player for M5Stack

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)

![CoreS3](out.png)

(English version follows below)

---

## 日本語版 (Japanese)

### 概要
vgmM5 は M5Stackシリーズで動作するVGM/VGZおよびMDX(MXDRV)ファイルプレイヤーです。
🎥 **動作風景 (Demonstration):** [https://x.com/layer812/status/2065461081305489671](https://x.com/layer812/status/2065461081305489671)

#### 対応デバイスと機能 (Supported Devices & Features)
| 機能 (Features) \ デバイス (Device) | M5Stack AtomS3R (Echo) | M5Stack Cardputer | M5Stack CoreS3 | + [Module Audio](https://docs.m5stack.com/ja/module/Module-Audio) | [M5 TAB5](https://docs.m5stack.com/ja/core/Tab5) |
| :--- | :---: | :---: | :---: | :---: | :---: |
| **ステータス (Status)** | ✔️ 対応済 | [✔️ R67 正式版](cardputer/README.md) | [✔️ R67 正式版](cores3/README.md) | [✔️ R67 正式版](cores3/README.md) | [✔️ R67 正式版](tab5/README.md) |
| **VGM/VGZ 再生** | ✔️ | ✔️ | ✔️ | ✔️ | ✔️ |
| **MDX 再生** | ✔️ | ✔️ | ✔️ | ✔️ | ✔️ |
| **内蔵フラッシュ (USB Drive)** | ✔️ | - | - | - | - |
| **MicroSD** | - | ✔️ | ✔️ | ✔️ | ✔️ |
| **オンラインモード** | - | - | - | - | - |
| **キーボード操作** | - | ✔️ | - | - | - |


#### 対応音源チップ (Supported Sound Chips)
| チップ名 (Chip) | ステータス (Status) |
| :--- | :--- |
| **YM2612 (OPN2)** | ✔️ 対応済 (Supported) |
| **YM3812 (OPL2)** | ✔️ 対応済 (Supported) |
| **SN76489 (PSG)** | ✔️ 対応済 (Supported) |
| **AY-3-8910 (SSG)** | ✔️ 対応済 (Supported) |
| **YM2203 (OPN)** | ✔️ 対応済 (Supported) |
| **YM2608 (OPNA)** | ✔️ 対応済 (Supported |
| **YM2610 (OPNB)** | ✔️ 対応済 (Supported) |
| **YM2151 (OPM)** | ✔️ 対応済 (Supported) |
| **YM2413 (OPLL)** | ✔️ 対応済 (Supported) |
| **SegaPCM** | ✔️ 対応済 (Supported) |
| **K051649 (SCC1)** | ✔️ 対応済 (Supported) |
| **MSM6258** | ✔️ 対応済 (Supported) |
| **OKIM6295** | ✔️ 対応済 (Supported) |
| **Namco C140** | ✔️ 対応済 (Supported |
| **Namco C352** | ✔️ 対応済 (Supported) |

※ 従来のv0.98系に加え、Cardputer R67・CoreS3 R67・Tab5の更新版ソースを公開しています。
※ ステータスが「対応済」となっていても、もし再生時に音がおかしい・違和感があると感じた場合は、曲名とおかしい点を優しく申告していただければ対応いたします！

#### M5Stack Cardputer版 R67 正式版（2026年11月10日 UI更新）

CoreS3 R67と同じ `vgmM5lib` 音源コアを採用。起動すると**直接microSDのファイル一覧**が表示され、VGM/VGZ・MDX/PDXを選択できます。240×135画面に**左5行のファイル一覧＋右側のサムネイル／曲情報**を表示。画像がなくても色付きサムネイルを自動生成し、同じ画像を再生画面でも使います。フォルダは水色と末尾 `/`、タイトル右に `M:HELP` を配置して操作説明を必要なときだけ表示します。再生画面は曲名・音源・画像と `NOW PLAYING`／`PAUSED` のシンプルな構成で、BSでファイル一覧に戻れます。**オンライン／ローカル選択メニューやWi-Fi設定はなく、DBファイルも不要です。**

[Cardputer R67の説明・ビルド方法](cardputer/README.md) ／ [Web Burner（従来のCardputer掲載版）](https://burner.m5stack.com/METQC2)

#### M5Stack CoreS3版 R67 正式版（2026年11月7日）

YM2151・C140/C352を含む音源エンジン、PCM再生、I2S転送、ES8388音量操作を更新しました。M5Unified 0.2.28／M5GFX 0.2.35に対応しています。

[CoreS3版の説明](cores3/README.md) / [Web Burner（R67 初期版）](https://burner.m5stack.com/share/firmware/P8DPPV)

#### M5Stack Tab5版 R67 正式版（2026年11月4日）

![vgmM5 Tab5画面](tab5/tab5.png)

ESP32-P4採用のTab5に対応。VGM/VGZ・MDXのmicroSD再生、タッチ操作、JPEG/PNG/BMPカバー画像表示が利用できます。

**R67の更新:** 実機でプチプチノイズの消失が確認された微弱PCM方式（R66-A）を正式採用しました。激しいノイズが出た2msフェード方式（R66-B）は**不採用**。AY/SCC、C140、C352、MSM6258、FM/PCM音量バランスなどR62〜R65の改善も含みます。M5Unified 0.2.28 / M5GFX 0.2.35に固定。

[正式版ソース（main）](https://github.com/Layer812/vgmM5/tree/main/tab5) / [R67ネイティブビルド](https://github.com/Layer812/vgmM5/actions/runs/41661806444) / [Tab5版の説明・app-only書き込み](tab5/README.md)

**Tab5用M5Burner新シェアコード：`rg69duyAcUQoohOl`（作者提供）。** ただしM5Burner配布BINとGitHubのR67ビルドBINのSHA-256一致は未確認です。

### 特徴
- **オンラインモード**: Wi-Fiに接続することで、VGM/VGZXファイルをダウンロードする手間なく、クラウドのファイルを指定して再生できます。
- **MDX (MXDRV) フォーマット対応**: VGM形式に加えて、X68000で広く使われたMDX形式の再生にも対応しました。
- **VGZ(GZIP圧縮)対応**: 解凍せずにそのまま再生可能。
- **軽量・高速**: M5Stackの限られたリソースに最適化。

### インストール方法（Web Burner / M5 Burner）

#### Web Burner（ブラウザから書き込み）
M5Stack Web Burnerから、それぞれの機種向けファームウェアの書き込みページを開けます。

- **M5Stack CoreS3（R67 初期版）**：[Web Burnerを開く](https://burner.m5stack.com/share/firmware/P8DPPV)
- **M5Stack Tab5**：[Web Burnerを開く](https://burner.m5stack.com/MWUJ4T)
- **M5Stack Cardputer（従来の掲載版）**：[Web Burnerを開く](https://burner.m5stack.com/METQC2)

> **CoreS3のWeb Burner掲載版はR67の初期版です。** 開発中のCoreS3 PR試験版とは区別してください。

#### M5 Burner（シェアコード）
従来のM5 Burnerを使う場合は、以下のシェアコードを利用できます。

- **M5Stack Tab5用 シェアコード:** `rg69duyAcUQoohOl`
- **M5Stack CoreS3用 シェアコード:** `wEBeKwOKFsqAmlsu`（Module Audioあり・なし共通）
- **M5Stack Cardputer従来版 シェアコード:** `rqz95QwaAsM6bN3O`
- **M5Stack Atom Echo S3R用 シェアコード:** `zoSd8neRRq7ZQFjB`

---

### 操作方法

#### 📺 M5Stack CoreS3
CoreS3版はタッチパネル操作と内蔵スピーカー再生に対応しています。外部 [Module Audio](https://docs.m5stack.com/ja/module/Module-Audio)（ES8388）を接続した場合も同じR6で再生できます。

> [!IMPORTANT]
> **Module-Audio を使用する場合、正常に動作させるためにモジュール内部のDIPスイッチを「B」に切り替えてから接続してください。**

**基本操作 (タッチパネル):**
- **ファイルリストのタップ**: フォルダ移動、ファイル選択・再生
- **画面下部のアイコン**: (左から) ブラウザに戻る / 前の曲 / 再生・停止 / 次の曲
- **再生中サムネイルのタップ**: 上半分で音量アップ、下半分で音量ダウン

#### 💻 M5Stack Cardputer

**[Cardputer R67 microSD専用プレイヤー](cardputer/README.md)**。起動後すぐにSDファイル一覧を表示します。

- **`;` ／ `.`**: 上／下に移動
- **`,` ／ `/`**: ページ移動
- **Space**: ファイル選択・再生／停止
- **A**: フォルダ内の連続再生
- **`+` ／ `-`**: 音量調整
- **B／Backspace**: ファイル一覧を再読み込み

#### 🎧 M5Stack Atom Echo S3R
AtomS3Rは画面表示を持たず、メインボタンで操作します。起動時は無音状態で待機します。
- **1クリック**: 再生 / 停止
- **ダブルクリック**: 次の曲
- **トリプルクリック**: 前の曲
- **起動中にボタン長押し**: USBドライブモードに入り、PCから直接ファイルを追加できます。

---

## English Version

### Overview
vgmM5 is a VGM/VGZ and MDX (X68000) file player designed specifically for the M5Stack series.
🎥 **Demonstration:** [https://x.com/layer812/status/2065461081305489671](https://x.com/layer812/status/2065461081305489671)


| Features \ Device | M5Stack AtomS3R (Echo) | M5Stack Cardputer | M5Stack CoreS3 | + [Module Audio](https://docs.m5stack.com/ja/module/Module-Audio) | [M5 TAB5](https://docs.m5stack.com/ja/core/Tab5) |
| :--- | :---: | :---: | :---: | :---: | :---: |
| **Status** | ✔️ Supported | [✔️ R67 Production](cardputer/README.md) | [✔️ R67 Production](cores3/README.md) | [✔️ R67 Production](cores3/README.md) | [✔️ R67 Official](tab5/README.md) |
| **VGM/VGZ Playback** | ✔️ | ✔️ | ✔️ | ✔️ | ✔️ |
| **MDX Playback** | ✔️ | ✔️ | ✔️ | ✔️ | ✔️ |
| **Internal Flash (USB Drive)** | ✔️ | - | - | - | - |
| **MicroSD** | - | ✔️ | ✔️ | ✔️ | ✔️ |
| **Online Mode** | - | - | - | - | - |
| **Keyboard Control** | - | ✔️ | - | - | - |

#### Supported Sound Chips
*(Please refer to the Supported Sound Chips table in the Japanese section above)*

*Note: Updated Cardputer R67, CoreS3 R67 and Tab5 sources are available alongside the original v0.98 implementation.*
*Even if a chip is listed as "Supported," if you notice any strange sounds or something feels off during playback, please kindly report it (gently) with the song title and the issue, and I will address it!*

#### M5Stack Cardputer R67 production edition (UI update November 10, 2026)

Uses the same `vgmM5lib` sound cores as CoreS3 R67, with a **two-pane 240×135 browser** (five file rows on the left, real or automatically generated cover and file metadata on the right), cyan folders ending in `/`, and `M:HELP` in the header. Playback shows the same cover, title, chip and `NOW PLAYING` / `PAUSED` status with no progress bar; Backspace stops and returns to files. Boots **directly into the microSD browser**, supporting local VGM/VGZ and MDX/PDX. **No Online/Local chooser, Wi-Fi setup or embedded cloud DB is required.**

[Cardputer R67 source and build guide](cardputer/README.md) / [Web Burner (previously published Cardputer edition)](https://burner.m5stack.com/METQC2)

#### M5Stack CoreS3 R67 production edition (November 7, 2026)

Updated YM2151 and C140/C352 sound engines, PCM playback, I2S delivery and ES8388 volume controls, using M5Unified 0.2.28 / M5GFX 0.2.35.

[CoreS3 documentation](cores3/README.md) / [Web Burner (initial R67 edition)](https://burner.m5stack.com/share/firmware/P8DPPV).

#### M5Stack Tab5 R67 official edition (November 4, 2026)

Supports ESP32-P4 Tab5 with VGM/VGZ and MDX playback from microSD, touch controls and JPEG/PNG/BMP cover artwork.

**R67:** adopts the physically confirmed R66-A ±1-LSB in-song silent PCM treatment; repeated note clicks disappeared on Tab5. Rejects the R66-B 2ms note fade which caused severe noise. Includes R62–R65 AY/SCC, C140/C352, MSM6258 and FM/PCM gain fixes. M5Unified 0.2.28 / M5GFX 0.2.35 are pinned.

[Source (main)](https://github.com/Layer812/vgmM5/tree/main/tab5) / [verified R67 native build](https://github.com/Layer812/vgmM5/actions/runs/41661806444) / [Tab5 release and app-only flashing notes](tab5/README.md).

**Updated M5Burner Tab5 share code: `rg69duyAcUQoohOl` (author-provided).** The binary served by M5Burner has not yet been SHA-256 matched against the GitHub R67 build.

### Features
- **Online Mode (Jukebox)**: Connect via Wi-Fi to play VGM/VGZ files directly from the cloud without the need to download and save them to a MicroSD card.
- **MDX (X68000) Support**: Added playback support for the MDX format, popular on the Sharp X68000.
- **VGZ (GZIP) Support**: Plays directly without decompression.
- **Lightweight & Fast**: Highly optimized for M5Stack's limited hardware resources.

### Installation (Web Burner / M5 Burner)

#### Web Burner (browser-based flashing)
Open the M5Stack Web Burner firmware page for your device:

- **M5Stack CoreS3 (initial R67 release):** [Open Web Burner](https://burner.m5stack.com/share/firmware/P8DPPV)
- **M5Stack Tab5:** [Open Web Burner](https://burner.m5stack.com/MWUJ4T)
- **M5Stack Cardputer (previous edition):** [Open Web Burner](https://burner.m5stack.com/METQC2)

> **The CoreS3 firmware published on Web Burner is the initial R67 edition.** It is separate from the experimental CoreS3 pull-request builds.

#### M5 Burner (share codes)
Alternatively, use M5 Burner with the following share codes:

- **M5Stack Tab5 Share Code:** `rg69duyAcUQoohOl`
- **M5Stack CoreS3 Share Code:** `wEBeKwOKFsqAmlsu` (with or without Module Audio)
- **M5Stack Cardputer previous-edition Share Code:** `rqz95QwaAsM6bN3O`
- **M5Stack Atom Echo S3R Share Code:** `zoSd8neRRq7ZQFjB`
---

### Controls

#### 📺 M5Stack CoreS3
The CoreS3 version supports touch input and the built-in speaker, with optional output via [Module Audio](https://docs.m5stack.com/ja/module/Module-Audio) (ES8388). Both configurations have been hardware-tested.

> [!IMPORTANT]
> **When using the Module-Audio, you must switch its internal DIP switch to "B" before connecting it for proper operation.**

**Basic Controls (Touch Panel):**
- **Tap File List**: Navigate folders, select/play files
- **Tap Bottom Icons**: (From left to right) Back to Browser / Previous Track / Play/Stop / Next Track
- **Tap Thumbnail Image**: Top half for Volume Up, Bottom half for Volume Down

#### 💻 M5Stack Cardputer

**[Cardputer R67 microSD-only player](cardputer/README.md)** starts directly in its local file browser.

- **`;` / `.`**: Move up/down
- **`,` / `/`**: Page up/down
- **Space**: Select/play or stop
- **A**: Play all files in a folder
- **`+` / `-`**: Volume
- **B / Backspace**: Rescan files

#### 🎧 M5Stack Atom Echo S3R
The AtomS3R version runs headlessly and is controlled via the main screen button. It boots into a silent idle state.
- **1 Click**: Play / Stop
- **Double Click**: Next Track
- **Triple Click**: Previous Track
- **Hold while booting**: Enters USB Drive Mode to add files from your PC.

---

### License
Our original source code, modifications, and the matrix processing sound engine are released under the **MIT License**.

This project utilizes and references the following excellent libraries, code, and assets:
- [mdxtools](https://github.com/vampirefrog/mdxtools) - GPL3.0
- [M5Unified](https://github.com/m5stack/M5Unified) - MIT License
- [MAME](https://www.mamedev.org/) - GPL
- ESP-IDF (FFat / Wear Levelling) - Apache License 2.0
- Puff (zlib decompressor) by Mark Adler - zlib License
- [Misaki Font](https://littlelimit.net/misaki.htm) / Little Limit - Free Font License
- [ymfm](https://github.com/aaronsgiles/ymfm) by Aaron Giles - BSD 3-Clause License
# Installation & Offline Packaging Guide (`drunken-goddess-switch`)

> **Important:** The public repository contains source code, build scripts, QA tools, and documentation only. Commercial game files come strictly from the user's legally owned Steam copy of *Drunken Goddess Reflux* (`appid 4150720`).

## 1. Preparing the SD Bundle on PC (Linux / Fedora)
1. Ensure Steam copy `PUKEY_GODDESS_SHOT_TRICK` is installed locally.
2. Run offline asset extraction (`retoc`, `CUE4Parse`, `vgmstream`, `ffmpeg`) into `private_assets/sd_ready/switch/drunken-goddess-switch/`.
3. Build release `.nro` (automatically embeds official 256×256 game icon when `private_assets/app_icon_256.jpg` is present):
   ```bash
   ./scripts/build.sh release
   ```
4. Sync built `.nro` to `sd_ready/`:
   ```bash
   cp build/drunken-goddess-switch.nro private_assets/sd_ready/switch/drunken-goddess-switch/drunken-goddess-switch.nro
   ```

## 2. Copying to Nintendo Switch (`Atmosphère`)
- Copy the **entire** folder `private_assets/sd_ready/switch/drunken-goddess-switch/` (`~320 MiB`) onto your microSD card at:
  `sdmc:/switch/drunken-goddess-switch/`
- **DBI users:** Open **DBI -> `External SD Card`** (never `MicroSD Install` — `.nro` homebrew is copied as files, not installed as signed NSP).
- **Recommended launch mode:** Hold **R** while starting any installed HOME title (Title Takeover / Application Mode) to open Homebrew Menu with full RAM/GLES3 allocation, then launch **Drunken Goddess Switch**.

## 3. Verifying Build & Reporting Visual Evidence
- Press **`-` (Minus)** at any time to check exact `APP_VERSION (GIT_SHA)`, `GPU GLES3`, `AUDIO OGG ok=1`, and clip diagnostics.
- For remote Differential QA against Fedora PC Reference Observer, take normal phone photos/videos or USB screenshots and pass them through `qa/tools/switch_intake.py` + `qa/tools/diff_analyzer.py` (zero sysmodule installation required).

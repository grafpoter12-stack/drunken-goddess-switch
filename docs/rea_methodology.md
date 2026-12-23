# Track C — REA & Reverse Engineering Methodology

## 1. Verified Tooling & Provenance
No placeholder or guessed tooling is used (TZ v4.1 §2.C). Exact tools verified on Fedora 44 host:

| Tool | Exact Version & Source | Verification Command / Status | Purpose |
|---|---|---|---|
| **REA (`rea-agents`)** | `7.1.0` ([github.com/morluto/rea](https://github.com/morluto/rea), MIT) | `npx --yes rea-agents@7.1.0 doctor --json` -> `reports/rea/doctor_output.json` (`Node v24.22.3`, `OpenJDK 25.0.5.1`, 228 CLI cmds; Ghidra 12.2+ optional) | Binary inspection & MCP workflow catalog |
| **retoc CLI** | `private_assets/tools/retoc` (`96.5 MB`, `retoc_cli-x86_64-unknown-linux-gnu.tar.xz`) + `liboo2corelinux64.so.9` | Unpacks UE5.8 Zen IoStore containers (`PUKEY_GODDESS_SHOT_TRICK-Windows.utoc`/`.ucas`, `container_flags=0x00`) | Convert IoStore Zen assets -> legacy `.uasset`/`.uexp` |
| **CUE4Parse (.NET 9/10)** | `private_assets/tools/CUE4Parse` + `mcr.microsoft.com/dotnet/sdk:{9,10}.0` | Extracted cooked `.uasset`/`.uexp` -> full JSON trees under `private_assets/ue5_export/json/` | Serialize Blueprint defaults, UMG `WB_*` widget layouts, `DataTable`, `DataAsset`, `Level`, `ChooserTable` |
| **extract_pe_jmap.py** | `tools/asset_pipeline/extract_pe_jmap.py` | Generated `bacchus_enums.json` (`372 KB`) and `bacchus_structs.json` (`5.88 MB`) | Recover exact `/Script/Bacchus` C++ UEnum & UScriptStruct schemas directly from `.exe` reflection |
| **pefile + capstone** | `pefile 2024.8.26`, `capstone 5.0.9` in QA venv | Direct PE32+ header, section, `.pdata` & import parsing | Binary inventory & static leaf lifting |
| **vgmstream-cli + ffmpeg** | `private_assets/tools/vgmstream/vgmstream-cli`, `/usr/bin/ffmpeg` | Converted `.binka` -> 890 `.ogg` + demuxed `T_PRERENDER_OP_{EN,JP}.mp4` -> `opening_{en,jp}.ogg` | Full audio & movie parity pipeline |

## 2. UE5.8 IoStore / Pak Structure (`++UE5+Release-5.8-CL-58902052`)
From Steam appid `4150720` (unencrypted `.pak` v12 `4,633` entries + unencrypted `.utoc` v8 `5,970` blocks):
- **`PUKEY_GODDESS_SHOT_TRICK-Windows.pak`** (`592,471,391` B): 85 `.mp4` movies (`Content/Bacchus/Movie/`), Steam Input VDFs, ICU/localization binary tables.
- **`PUKEY_GODDESS_SHOT_TRICK-Windows.utoc` / `.ucas`** (`849,459` B / `390,163,568` B) + `global.{utoc,ucas}`: Cooked levels, UMG widgets, materials, 90 meshes, textures, `ChobiScript` (`CBS_*`), `DataAsset`s, `DataTable`s, `.binka` audio.

## 3. Reproducibility & Truth Rules
1. Every extracted asset links back to exact source SHA-256 (`reports/source_hashes.sha256` & `docs/content_manifest.json`).
2. Commercial game binaries/assets never enter tracked Git history (`.gitignore`d inside `private_assets/`).
3. Serialized Blueprint/DataAsset inspection (`CUE4Parse` JSON + PE reflection) is cross-checked against live **PC Reference Observer** runtime observations (`qa/tools/pc_observer.py`), distinguishing "file exists in pak" from "actually invoked & visually verified in game".

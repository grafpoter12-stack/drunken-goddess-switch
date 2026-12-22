# QA Final Report — drunken-goddess-switch (`v2.0.0-3d-ue5`)

## 1. Автоматические тесты (Host & Container Cross-Build)
| Набор тестов | Команда | Результат |
|---|---|---|
| Asset Pipeline (Python `unittest`) | `tools/asset_pipeline/test_inspect_and_pack.py` | **PASS** (3/3) |
| C Core / Gameplay / 3D / AnimationDirector / Loc / Stress | `make test` (`-std=c11 -O2 -Wall -Wextra -Werror`) | **PASS** (316/316) |
| Nintendo Switch ARM64 Build + NACP + NRO | `./scripts/build.sh release` (`devkitA64`, `libnx`, `SDL2`, `GLES3`, `SDL2_mixer`, `FFmpeg 7.1`) | **PASS** (0 warnings, 0 errors, `23482424` B) |
| Release Package & Integrity Check | `./scripts/verify_release.sh` (`SHA256SUMS` + `NRO0` + `ASET`) | **PASS** (`3fa224cc57d419aef68373e105f2dd619f37eba915b3724d87e5267ac8ff539f`) |
| Media/Audio/World Catalog Verification | `reports/media/{video,audio}_catalog.csv`, `reports/ue5/world_asset_coverage.csv` | **PASS** (85 MP4, 892 OGG, 79/90 `.dmesh`, `239,690` LOD tris) |
| Chroma-Key Visual Simulation | `private_assets/qa_chroma_key/{fam_drink,player_lighter}_before_after.png` | **PASS** |

## 2. Матрица совместимости (ТЗ v2.0 §18)
| Функция | Host / Бинарный чек | Эмулятор | Реальная Nintendo Switch |
|---|---|---|---|
| Сборка `.nro` и заголовок `NRO0`/`ASET` | **PASS** | — | — |
| Запуск NRO | — | **NOT TESTED** (`BLK-004`) | **NOT TESTED** (`BLK-004`) |
| Opening / Title Loop (`T_PRERENDER_TITLE`) | **PASS** (`AnimationDirector` + `BGM/opening_{en,jp}.ogg`, 316/316) | **NOT TESTED** | **NOT TESTED** |
| Оригинальный UI (`WB_Title` / `WB_MainGame` / `WB_*`) | **PASS** (текстуры 1531 PNG + `T_ENDING_*`/`T_SPECIALART_*` warmup + aspect-fit) | **NOT TESTED** | **NOT TESTED** |
| 3D-сцена `bar_world.dscene` и мировое освещение | **PASS** (binary loader + GLSL) | **NOT TESTED** | **NOT TESTED** |
| Двухслойное видео (`vp_femme` + `vp_overlay` + chroma-key) | **PASS** (FFmpeg decode + prologue/corridor/rule/toilet/11 endings) | **NOT TESTED** | **NOT TESTED** |
| Звук OGG (BGM / ME / SE / Voice, 892 треков) | **PASS** (runtime paths + `opening_{en,jp}.ogg` + self-test) | **NOT TESTED** | **NOT TESTED** |
| Сохранения (атомарность, `.bak`, CRC32) | **PASS** | **NOT TESTED** | **NOT TESTED** |
| Длительная сессия (30+ мин, handheld/docked) | **PASS** (headless 18 000 ticks) | **NOT TESTED** | **NOT TESTED** |
| HOME Menu Forwarder (`.nsp`) | **NOT TESTED** (нет пользовательских keys; `.nro` работает через Homebrew Menu) | **NOT TESTED** | **NOT TESTED** |

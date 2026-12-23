# QA Final Report — drunken-goddess-switch (`v2.1.0-3d-ue5`)

## 1. Автоматические тесты (Host, Research & Container Cross-Build)
| Набор тестов | Команда | Результат |
|---|---|---|
| Asset Pipeline (Python `unittest`) | `tools/asset_pipeline/test_inspect_and_pack.py` | **PASS** (3/3) |
| C Core / Gameplay / 3D / BottleShelf / Cutscene / Stress | `./scripts/test.sh` (`-std=c11 -O2 -Wall -Wextra -Werror`) | **PASS** (328/328) |
| Differential QA Harness (Dewarp + OCR + Diff) | `~/.cache/dgs-qa-venv/bin/python qa/tools/test_qa_harness.py` | **PASS** (1/1) |
| Track B Static Recompilation Prototype (x64->ARM64) | `~/.cache/dgs-qa-venv/bin/python tools/research/static_recomp_proto.py` | **PASS** (host `gcc` + `aarch64-none-elf-gcc` LL/SC `ldaxr`/`stlxr`) |
| Nintendo Switch ARM64 Build + NACP + NRO + Icon | `./scripts/build.sh release` (`devkitA64`, `libnx`, `SDL2`, `GLES3`, `SDL2_mixer`, `FFmpeg 7.1`) | **PASS** (0 warnings, 0 errors, `23531227` B, `icon_sz=32419` B) |
| Release Package & Integrity Check | `./scripts/verify_release.sh` (`SHA256SUMS` + `NRO0` + `ASET`) | **PASS** (`4005335f61d8b33001cffef2e814737f93b577b58bf7a9c63a16cc6408dc3799`) |

## 2. Интерактивное сквозное прохождение PC (Live Multi-Agent Session, Fedora 44)
- **Сценарий прохождения:** Boot (`Просьба от адского бара`) -> `WB_Title` -> Раунд 1 (`Фамм 0/6`, `Ты 0/15`, Полка `Замена` `0->10->20->30`, `Проверка` и `Охлаждение`) -> Победа в Раунде 1 (`Фамм 7/6`, `186` монет, `12/30` XP) -> 3D `Search Mode` (`[E] Поговорить` с 3 вариантами, `MI_PP_SRSOutline`, `Кролик-плюш`, закрытая дверь) -> Раунд 2 (`0/12`, `Две руки` 2 рюмки) -> намеренный перебор (`16 > 15`) -> `ПЛОХОЙ ФИНАЛ: ПОГИБЕЛЬ` -> экран `WB_GameOver` (`28/30` XP сохранён!).
- **Низкокачественное видео прохождения:** `artifacts/qa/live_playthrough/playthrough_20261223_180517.mkv` (`3028.8s`, `640x360`, `10 fps`, VP8 `268 kbps`, `96.75 MiB`) и `playthrough_lowres_360p.mp4` (`640x360`, `10 fps`, H.264 `179 kbps`, `64.70 MiB`, вне Git).
- **Полный справочник механик:** [`docs/mechanics_and_interactions_complete.md`](../docs/mechanics_and_interactions_complete.md).

## 3. PC Reference Observer (Steam AppID `4150720`, Proton Experimental, Headless Mutter `1280x720`)
| Run ID | Сценарий | Видео / Аудио / Ключевые кадры | Статус |
|---|---|---|---|
| `pc_traced_01` | `boot_to_title.json` (`--profile traced`) | `pc_capture.mp4`, `24.97s` PCM (`rms=0.6008`), 7 PNG keyframes + Proton/open-fd/journalctl logs | **CAPTURED & ANALYZED** |
| `pc_baseline_01` | `title_to_newgame_bar.json` | `pc_capture.mp4`, `36.85s` PCM (`rms=0.3721`), New Game -> Pandemonium entrance -> `CP-07` Bottle Shelf | **CAPTURED & ANALYZED** |
| `pc_battle_01` | `battle_flow_full.json` | `pc_capture.mp4`, `54.93s` PCM (`rms=0.3977`), multi-turn battle sequence | **CAPTURED & ANALYZED** |
| `pc_glasses_01` | `battle_glasses.json` | `pc_capture.mp4`, `50.69s` PCM (`rms=0.3594`), `CP-08..CP-10` Bottle Shelf hover (`Замена`/`Играть`) | **CAPTURED & ANALYZED** |

> Примечание: коммерческие видео/PNG/WAV и `private_assets/` исключены из Git (`.gitignore`); пути сохранены локально в `artifacts/qa/`.

## 3. Матрица совместимости и честный статус проверки (Host vs Switch HW)
| Функция | Host / Бинарный чек | Эмулятор | Реальная Nintendo Switch |
|---|---|---|---|
| Сборка `.nro` + `NRO0`/`ASET` + PC Icon `256x256` | **PASS** (`32419` B icon OK) | — | — |
| Запуск NRO и заголовок в Homebrew Menu | — | **NOT TESTED** (`BLK-004`) | **NOT TESTED** (`BLK-004`) |
| `WB_Boot` («Просьба от адского бара») + `opening_{en,jp}.ogg` | **PASS** (325/325) | **NOT TESTED** | **NOT TESTED** |
| `WB_Title` (`Ver.1.0.2`, рамка, удаление сохранения, розовое выделение) | **PASS** (`dgs_ui3d_render`) | **NOT TESTED** | **NOT TESTED** |
| UE5 шкалы (`15..34` игрок, `6..168` Фамм), 12 напитков, 10 карт, 18 правил | **PASS** (325/325) | **NOT TESTED** | **NOT TESTED** |
| Фаза полки бутылок (`Замена`, «Бонус за челлендж», `Играть`) + `Выбирай` | **PASS** (325/325) | **NOT TESTED** | **NOT TESTED** |
| 3D-бар (`bar_world.dscene`), двухслойное видео (`vp_femme` + `vp_overlay`), 892 OGG | **PASS** | **NOT TESTED** | **NOT TESTED** |
| Атомарные сохранения `.dat`/`.bak` + CRC32 + 11 концовок | **PASS** (325/325) | **NOT TESTED** | **NOT TESTED** |
| Switch Evidence Intake (фото/видео экрана -> `diff_analyzer.py`) | **PASS** (`test_qa_harness.py`) | **NOT TESTED** | **Ждёт фото/видео от @KaDZuto (`BLK-004`)** |
| HOME Menu Forwarder (`.nsp`) | **NOT TESTED** (нет пользовательских `prod.keys`) | **NOT TESTED** | **NOT TESTED** |

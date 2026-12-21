# QA Final Report — drunken-goddess-switch (v0.1.0-alpha)

## 1. Автоматические тесты (Host)
| Набор тестов | Команда | Результат |
|---|---|---|
| Asset Pipeline (Python `unittest`) | `tools/asset_pipeline/test_inspect_and_pack.py` | **PASS** (3/3) |
| C Core / Gameplay / Save / Audio / Manifest / 30-min Stress | `make test` (`-std=c11 -O2 -Wall -Wextra -Werror`) | **PASS** (261/261) |
| Nintendo Switch ARM64 Build + NACP + NRO | `make switch` (`devkitA64 r29.2`, `libnx 4.12.0`, `SDL2 2.28.5`) | **PASS** (0 warnings, 0 errors) |
| Release Package & Integrity Check | `./scripts/verify_release.sh` (`SHA256SUMS` + `NRO0` + `ASET`) | **PASS** |

## 2. Матрица совместимости (ТЗ §16)
| Проверка | Host / Бинарный чек | Эмулятор Switch | Реальная Switch |
|---|---|---|---|
| Сборка `.nro` и заголовок `NRO0`/`ASET` | **PASS** | — | — |
| Запуск NRO | — | **NOT TESTED** (`BLK-004`) | **NOT TESTED** (`BLK-004`) |
| Главное меню | **PASS** (state machine) | **NOT TESTED** | **NOT TESTED** |
| Полный игровой цикл | **PASS** (261/261 + 18 000 ticks) | **NOT TESTED** | **NOT TESTED** |
| Все кнопки Joy-Con / Pro Controller | **PASS** (action layer mapping) | **NOT TESTED** | **NOT TESTED** |
| Звук (DSP синтез, mute, anti-clipping) | **PASS** (PCM peaks checked) | **NOT TESTED** | **NOT TESTED** |
| Сохранения (атомарность, `.bak`, сброс) | **PASS** | **NOT TESTED** | **NOT TESTED** |
| Handheld / Docked | Logical 1280×720 scaling implemented | **NOT TESTED** | **NOT TESTED** |
| Длительная сессия (30+ мин) | **PASS** (headless 18 000 ticks) | **NOT TESTED** | **NOT TESTED** |
| Возврат в Homebrew Menu | `appletMainLoop()` + clean exit | **NOT TESTED** | **NOT TESTED** |

## 3. Найденные и исправленные дефекты в ходе QA
1. `inspect_and_pack.py`: метка `ue_iostore_toc_maybe` → `ue_iostore_toc` (поймано unit-тестом).
2. `game_state.c`: `dgs_game_new_campaign()` сбрасывал накопительные счётчики `total_rounds_played`, `total_wins`, `showdowns_99_wins` (поймано 30-минутным стресс-тестом). Исправлено.
3. `Makefile`: добавлен `-lstdc++` при линковке `libEGL.a` из `switch-mesa`. Исправлено.

# TASKS — drunken-goddess-switch

## Stage 0 — Bootstrap
- [x] Прочитать ТЗ и проверить доступность локальной легальной копии (BLK-001)
- [x] Проверить ОС, инструменты, podman, Node.js, Java, devkitPro
- [x] Создать репозиторий и структуру проекта (`drunken-goddess-switch/`)
- [x] Загрузить `docker.io/devkitpro/devkita64` и проверить библиотеки (`libnx 4.12.0`, `SDL2 2.28.5`, `deko3d 0.5.0`)
- [x] Собрать рабочий тестовый `.nro` (`NRO0` + `ASET`)

## Stage 1 — Исследование
- [x] Исследовать PortHub (BLK-002 смягчён; изучены 5 реальных портов)
- [x] Проверить документацию и `doctor --json` для `rea-agents` v7.1.0 (`reports/rea/setup.md`, `BLK-003`)
- [x] Заполнить `reports/source_inventory.md`, `source_hashes.sha256`, `engine_identification.md`, `initial_risk_register.md`
- [x] Подготовить `reports/porthub_architecture_review.md` и `reports/architecture_decision.md`
- [x] Локальная инвентаризация и статический анализ оригинальных PE/PAK/UTOC/VDF (**BLK-001 RESOLVED**)

## Stage 2 — PoC (Switch NRO)
- [x] Собрать ARM64 `.nro` с `libnx` + `SDL2` (графика + Joy-Con/Pro Controller + аудио + сохранения + чтение manifest)
- [x] Проверить заголовки `NRO0`/`ASET`, размеры и SHA-256
- [ ] Тест на эмуляторе/реальной Switch (**BLOCKED: BLK-004**)

## Stage 3 — Asset Pipeline
- [x] Реализовать `tools/asset_pipeline/inspect_and_pack.py`
- [x] Покрыть asset pipeline автотестами (3/3 PASS)
- [x] Подготовить `reports/asset_manifest.md` и `reports/asset_conversion_tests.md`

## Stage 4 — Core Runtime
- [x] Core loop, состояния (`Boot`..`Exit`), ресурсный загрузчик с fallback
- [x] Атомарные сохранения с CRC32 и восстановлением из `.bak`
- [x] Ввод (Joy-Con/Pro Controller/handheld/touch hook) и процедурный аудио-движок (48 кГц stereo S16)
- [x] SDL2 рендерер с логическим 1280×720 и встроенным ASCII+кириллица шрифтом (RU + EN)

## Stage 5 — Игра (Clean-Room Prototype)
- [x] Drinking roulette, ABV, уровни 1–20, свечи, монеты, overkill
- [x] Карты Drunken Tricks (Check, Blessing, Swap, Cool Off, Rule Shift) и 5 правил Femme
- [x] Story Levels 1–3, ключи, души, картины, бар-хаб, 99 Showdowns, все 11 концовок
- [ ] Сверка с оригиналом (**BLOCKED: BLK-001**)

## Stage 6 — Оптимизация и QA
- [x] Прогнать автотесты и 30-минутный эквивалентный стресс-тест (`./scripts/test.sh` — 3/3 + 261/261 PASS)
- [ ] Проверить handheld/docked и 30+ минут на реальной Switch (**NOT TESTED — BLK-004**)

## Stage 7 — Релиз и передача
- [x] `./scripts/build.sh release` (воспроизводимая сборка `.nro`, `manifest.json`, `SHA256SUMS`)
- [x] `./scripts/verify_release.sh` (PASS)
- [x] Заполнить `FINAL_REPORT.md`, `reports/qa_final.md`, `docs/*`, `README.md`, `RESUME.md`

# FINAL REPORT — drunken-goddess-switch

- **Дата:** 2026-12-21
- **Версия сборки:** `0.1.0-alpha`
- **Целевая платформа:** Nintendo Switch (Tegra X1, Atmosphère homebrew, `.nro`)
- **Итоговый статус по Definition of Done (§1 ТЗ):** **ПРЕДВАРИТЕЛЬНЫЙ ПРОТОТИП (не готов к релизу на железе — открыты BLK-001 и BLK-004)**

## 1. Выбранная архитектура
Стратегия **C — Clean-Room Reimplementation + Manifest Asset Hook** (`reports/architecture_decision.md`):
- Независимое ядро на C11 (`src/core/`, `src/gameplay/`, `src/save/`, `src/resources/`, `src/audio/`, `src/input/`, `src/diagnostics/`, `src/app/`) без прямых вызовов SDL2/libnx.
- Платформенный слой Switch (`src/platform/switch/main_switch.c`, `src/renderer/renderer_sdl2.c`) на базе **`devkitA64 r29.2` + `libnx 4.12.0` + `switch-sdl2 2.28.5`**, собираемый воспроизводимо в rootless Podman (`docker.io/devkitpro/devkita64:latest`).
- Встроенный bitmap-шрифт 8×8 с поддержкой **ASCII + кириллицы** (растеризация Liberation Mono Bold, OFL-1.1).
- Автономный процедурный режим (`procedural_fallback`) без внешних проприетарных файлов.

## 2. Реализованные и проверенные (Host) функции
- Состояния: `Boot`, `Loading`, `MainMenu`, `Settings`, `Gameplay`, `BarHub`, `Pause`, `Result`, `Ending`, `Error`, `Exit`.
- Игровая механика (по публичным спецификациям): пул бокалов (3–6) с ABV (0–80%), опьянение игрока и Femme, уровни игрока 1–20, свечи 1–3, монеты, **Overkill** бонус, тактический AI Femme, карты *Check*, *Demon's Blessing x2*, *Swap*, *Cool Off*, *Rule Shift*, 5 модификаторов правил Femme, Story Levels 1–3, ключи (Silver/Golden), души (Silver/Golden/Cursed), 3 картины, режим **99 Showdowns in Hell**, условия всех **11 концовок**.
- Интерфейс ввода: Joy-Con / Pro Controller / handheld / single Joy-Con (стиками и D-pad) + сенсорный хук для выбора бокалов.
- Звук: процедурный stereo S16 48 кГц синтезатор (эмбиент бара, чоканье бокалов, разливание, карты, стингеры), регулировка BGM/SFX, mute, плавный fade.
- Сохранения: бинарный формат `DGS1`, версия 1, CRC32, атомарная запись (`.tmp` → rename), резервная копия `.bak`, автовосстановление при повреждении и сброс с двойным подтверждением.
- Локализация UI: **RU** и **EN**.
- Asset pipeline: `tools/asset_pipeline/inspect_and_pack.py` для безопасной оффлайн-инвентаризации будущей легальной копии (SHA-256, сигнатуры PE/UE Pak/IoStore/Godot/Unity/PNG/WAV/OGG, `manifest.json`).

## 3. Неперенесённые / непроверенные пункты (честная фиксация)
- **BLK-001 (OPEN):** Оригинальная легальная копия игры v1.0.2 не предоставлена (передана только magnet-ссылка на `bt4.t-ru.org`, не использовалась согласно ТЗ §2). Нет локальных PE-исследований, реальных SHA-256 оригинала, оригинальной 3D-графики, анимаций, озвучки, музыки и точных балансных таблиц.
- **BLK-002 (MITIGATED):** PortHub UUID `0530ebad-8599-4b45-9d7d-5eeb77b1bebb` отсутствует среди 586 опубликованных записей `porthub.fun`. Вместо него изучены 5 реальных портов (`buckshot-roulette-nx`, `shrekNX`, `TCRSVx360-Port-Switch`, `SpaceCadetPinball-NX`, `beatbanger-nx`).
- **BLK-003 (OPEN):** Отсутствует Ghidra 12.2+ для REA (`rea-agents@7.1.0 doctor --json` выполнен: Node 24.22.3 и JDK 25 готовы).
- **BLK-004 (OPEN):** Реальная Nintendo Switch и Switch-эмулятор недоступны. Все проверки на железе/эмуляторе помечены **NOT TESTED**.
- Локализация 13 дополнительных языков (включая японский): требует подключения FreeType/TTF шрифтов (`switch-freetype 2.13.3` доступен в контейнере).

## 4. Результаты тестирования
- `tools/asset_pipeline/test_inspect_and_pack.py`: **PASS (3/3)**
- `make test` (`-std=c11 -O2 -Wall -Wextra -Werror`): **PASS (261/261)**
- `make switch` (`devkitA64 r29.2`): **PASS (0 warnings, 0 errors)**
- `./scripts/verify_release.sh`: **PASS** (`NRO0`, `ASET`, `SHA256SUMS`)
- Эмулятор Switch: **NOT TESTED**
- Реальная Switch (handheld / docked / FPS / RAM): **NOT TESTED**

## 5. Артефакт релиза и контрольные суммы
- Файл: `release/drunken-goddess-switch.nro`
- Размер: `6 836 280` байт (`6.6 MB`)
- SHA-256: `99f1cb93a0a01d78a5a05c3e7d8c2cd5815af275da8b02817693202d8e4e9e7c`
- Полный список сумм: `release/SHA256SUMS`
- Инструкция установки: `release/README-INSTALL-RU.md` и `release/README-INSTALL-EN.md`

## 6. Лицензии и соответствие правилам безопасности
- Код проекта: **MIT** (`LICENSES/MIT.txt`).
- Шрифт (8×8 растр): **Liberation Mono Bold (OFL-1.1)** (`LICENSES/OFL-LiberationMono.txt`).
- Коммерческие файлы, EXE, DLL, ключи, дампы и пиратские копии **отсутствуют**.
- `NOTICE` содержит полный перечень инструментов и изученных референсов (код из GPL/NOASSERTION репо не копировался).

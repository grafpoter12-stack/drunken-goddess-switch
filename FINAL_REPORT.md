# FINAL REPORT — drunken-goddess-switch

- **Дата:** 2026-12-21
- **Версия сборки:** **`0.2.0-rc1`** (Release Candidate для тестов на Nintendo Switch)
- **Целевая платформа:** Nintendo Switch (Tegra X1, Atmosphère homebrew, `.nro`)
- **Статус по Definition of Done (§1 ТЗ):** **ГОТОВ К ТЕСТАМ НА РЕАЛЬНОЙ SWITCH** (финальная приёмка после прогона [docs/SWITCH_TEST_CHECKLIST.md](docs/SWITCH_TEST_CHECKLIST.md) — `BLK-004`)

## 1. Подтверждённые данные оригинальной игры (Steam AppID 4150720)
- **Путь:** `/home/magister_fyoda/.local/share/Steam/steamapps/common/PUKEY_GODDESS_SHOT_TRICK` (`26` файлов, `1 172 518 216` байт / `1.09 GiB`).
- **SHA-256:** [reports/source_hashes.sha256](reports/source_hashes.sha256) (все 26 реальных сумм).
- **Движок:** **Unreal Engine 5.8** (`++UE5+Release-5.8-CL-58902052`), проект **`Bacchus`**.
- **Архивы (не зашифрованы!):**
  - `PUKEY_GODDESS_SHOT_TRICK-Windows.pak` (592 МБ, v12, `bEncryptedIndex=0`, 4 633 записи)
  - `PUKEY_GODDESS_SHOT_TRICK-Windows.ucas` / `.utoc` (390 МБ, IoStore v8, `container_flags=0x00`, 5 970 блоков)
- **Ключевое открытие:** Все основные анимации Femme Soule, игрока и катсцен — **85 пререндеренных `.mp4` роликов** (`T_FAM_*`, `T_PLAYER_*` — 12 трюков: *Bell*, *BloodVomit*, *CoinToss*, *Doping*, *Hammer*, *IcePick*, *Lighter*, *Pray*, *PraySoul*, *PukeyKiss*, *ResetShot*, *TwoHand*, `T_PRERENDER_*`, `T_SPECIALART_*`).
- **Официальный ввод:** `switch_pro_controller.vdf` и `switch_joycon_pair_controller.vdf` (два набора: `GameControls` и `SearchControls`).
- **Коммерческие файлы не включены** в Git и `.nro` (ТЗ §2).

## 2. Выбранная архитектура
Стратегия **C — Clean-Room Reimplementation + Manifest Asset Hook**:
- Нативный C11 runtime без прямых зависимостей от SDL2/libnx в ядре.
- Switch backend: `devkitA64 r29.2` + `libnx 4.12.0` + `switch-sdl2 2.28.5` (rootless Podman `docker.io/devkitpro/devkita64:latest`).
- Встроенный 8×8 шрифт **ASCII + кириллица** (Liberation Mono Bold, OFL-1.1).
- Процедурный stereo S16 48 кГц аудио-синтезатор (BGM/SFX/mute/fade).
- Атомарные сохранения `DGS1` с CRC32 и `.bak`-восстановлением.
- **Следующий шаг после завтрашних тестов:** интеграция локального видео-слоя (`ffmpeg`/`libavcodec`) для воспроизведения легально извлечённых пользователем `.mp4` роликов из собственной копии Steam + глубокий анализ `ChobiScript` в Ghidra (`BLK-003`).

## 3. Результаты проверок (`v0.2.0-rc1`)
- `tools/asset_pipeline/test_inspect_and_pack.py`: **PASS (3/3)**
- `make test` (`-std=c11 -O2 -Wall -Wextra -Werror`): **PASS (261/261)**
- `make switch` (`devkitA64 r29.2`, `-Wall -Wextra -Werror`): **PASS (0 warnings, 0 errors)**
- `./scripts/verify_release.sh`: **PASS** (`NRO0`, `ASET`, `SHA256SUMS`)
- Эмулятор Switch: **NOT TESTED**
- Реальная Nintendo Switch: **NOT TESTED** (тесты запланированы на завтра — см. `docs/SWITCH_TEST_CHECKLIST.md`)

## 4. Блокеры
- **BLK-001:** **RESOLVED** (Steam `appid 4150720` установлен и проинвентаризирован).
- **BLK-002:** MITIGATED (PortHub UUID отсутствует среди 586 записей; разобраны 5 живых портов).
- **BLK-003:** OPEN (Ghidra 12.2+ не установлен — нужен только для глубокой декомпиляции C++/`ChobiScript`).
- **BLK-004:** OPEN (ожидаются результаты завтрашних тестов на реальной Switch).

## 5. Артефакт для завтрашнего теста
- **Файл:** `release/drunken-goddess-switch.nro`
- **Размер:** `6 836 280` байт (`6.6 MB`)
- **SHA-256:** `754f8a859ced3297d2e3bf70d0e58f00b3937d4755e516ff6cb897bf3279f86c`
- **Путь на SD-карте Switch:** `sdmc:/switch/drunken-goddess-switch/drunken-goddess-switch.nro`
- **Чек-лист тестов:** [docs/SWITCH_TEST_CHECKLIST.md](docs/SWITCH_TEST_CHECKLIST.md)
- **Лицензии:** MIT (`LICENSES/MIT.txt`), OFL-1.1 (`LICENSES/OFL-LiberationMono.txt`), `NOTICE`.

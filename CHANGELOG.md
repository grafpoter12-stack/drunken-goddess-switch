# CHANGELOG

## 0.2.0-rc1 (2026-12-21)
- **BLK-001 RESOLVED:** Проинвентаризирована легальная копия Steam (`appid 4150720`, `PUKEY GODDESS SHOT TRICK`, 26 файлов, `1.09 GiB`, реальные `SHA-256` в `reports/source_hashes.sha256`).
- **Локально подтверждён движок:** **Unreal Engine 5.8** (`++UE5+Release-5.8-CL-58902052`), кодовое имя `Bacchus`, `.pak` v12 (`bEncryptedIndex=0`), `.utoc`/`.ucas` v8 (`container_flags=0x00`), **85 пререндеренных `.mp4` видеоклипов** (`T_FAM_*`, `T_PLAYER_*`, `T_PRERENDER_*`).
- Выровнена раскладка контроллеров по официальным `Config/SteamInput/switch_pro_controller.vdf` и `switch_joycon_pair_controller.vdf` (`L`/`R` быстрый переход по табам в `BarHub`).
- Добавлен пошаговый чек-лист для тестирования на Switch: `docs/SWITCH_TEST_CHECKLIST.md`.
- Пересобран и верифицирован `release/drunken-goddess-switch.nro` (`SHA-256: 754f8a859ced3297d2e3bf70d0e58f00b3937d4755e516ff6cb897bf3279f86c`).

## 0.1.0-alpha (2026-12-21)
- Первичная clean-room реализация runtime, автотестов (3/3 Python + 261/261 C), документации и первого Switch `.nro`.

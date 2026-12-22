# RESUME — drunken-goddess-switch

- **Дата обновления:** 2026-12-23
- **Текущий этап:** **`v2.0.0-3d-ue5`** (`port/full-fidelity-v2`, билд из коммита `643ed7c`) — устранены дефекты теста на Switch: звук интро (`BGM/opening_en.ogg` / `BGM/opening_jp.ogg`), сюжетные/боевые кат-сцены и 11 концовок (`CUTSCENE_*`), предзагрузка и aspect-fit отрисовка `T_ENDING_000..100` / `T_SPECIALART_000..020`.
- **Готовая папка для SD-карты (`320 MiB`):** `private_assets/sd_ready/switch/drunken-goddess-switch/`
- **Копировать на Switch:** в `sdmc:/switch/drunken-goddess-switch/` через **DBI → `External SD Card`** (НЕ `MicroSD Install`!).
- **`.nro` SHA-256 (`build/` = `release/` = `sd_ready/`):** `3fa224cc57d419aef68373e105f2dd619f37eba915b3724d87e5267ac8ff539f` (`23 482 424` байт)
- **Проверенные тесты:** Python 3/3 PASS, C 316/316 PASS, `./scripts/verify_release.sh` PASS, 85 MP4 + 892 OGG + 79/90 `.dmesh` проверены; Switch hardware/emulator: **NOT TESTED (`BLK-004`)**.

## Оставшиеся внешние блокеры
1. **BLK-004 (P0):** Физическая проверка `.nro` на реальной Nintendo Switch (Title Takeover, Title Loop, 3D-бар, звук, последовательность анимаций, 30-мин прогон) + side-by-side скриншоты (`reports/visual_parity/`).
2. **HOME Menu Forwarder (P1 optional):** Создание отдельного `.nsp` forwarder требует пользовательских `prod.keys` владельца консоли (в публичный Git ключи не включаются).

# RESUME — drunken-goddess-switch

- **Дата обновления:** 2026-12-22
- **Текущий этап:** **`v2.0.0-3d-ue5`** (`port/full-fidelity-v2`) — завершены все P0-исправления (3D-сцена с мировым освещением, оригинальный Title Loop + UE5 UI, двухслойный `AnimationDirector`, OGG-микшер с self-test, оверлей диагностики по `[-]`).
- **Готовая папка для SD-карты (`317 MiB`):** `private_assets/sd_ready/switch/drunken-goddess-switch/`
- **Копировать на Switch:** в `sdmc:/switch/drunken-goddess-switch/` через **DBI → `External SD Card`** (НЕ `MicroSD Install`!).
- **`.nro` SHA-256 (`build/` = `release/` = `sd_ready/`):** `4f1ab0a09c69b5fc1153e1455bc697b0d3300c0322c6462990159d10032ccc02` (`23 474 232` байт)
- **Проверенные тесты:** Python 3/3 PASS, C 291/291 PASS, `./scripts/verify_release.sh` PASS, 85 MP4 + 890 OGG + 79/90 `.dmesh` проверены; Switch hardware/emulator: **NOT TESTED (`BLK-004`)**.

## Оставшиеся внешние блокеры
1. **BLK-004 (P0):** Физическая проверка `.nro` на реальной Nintendo Switch (Title Takeover, Title Loop, 3D-бар, звук, последовательность анимаций, 30-мин прогон) + side-by-side скриншоты (`reports/visual_parity/`).
2. **HOME Menu Forwarder (P1 optional):** Создание отдельного `.nsp` forwarder требует пользовательских `prod.keys` владельца консоли (в публичный Git ключи не включаются).

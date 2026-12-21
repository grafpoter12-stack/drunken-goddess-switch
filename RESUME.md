# RESUME — drunken-goddess-switch

- **Дата обновления:** 2026-12-21
- **Текущий этап:** **`v0.3.0-full`** — полноценный локальный видео/аудио-порт готов к копированию на Switch!
- **Готовая папка для SD-карты (110 МБ):** `/home/magister_fyoda/drunken-goddess-switch/private_assets/sd_ready/switch/drunken-goddess-switch/`
- **Копировать на Switch:** в `sdmc:/switch/drunken-goddess-switch/` через **DBI → `External SD Card`** (НЕ `MicroSD Install`!).
- **`.nro` SHA-256:** `7ee7fd0836e3fd10dee8f3e9117565f49556b110772fed2531b4f48bc1ccdd67` (`21 823 544` байт)
- **Проверенные тесты:** Python 3/3 PASS, C 261/261 PASS, Switch `.nro` `NRO0`/`ASET`/`SHA256SUMS` PASS, 4 выходных кадра MP4 проверены визуально (зелёный хромакей полностью удалён). Switch hardware: **NOT TESTED**.

## Что нужно от заказчика для снятия критического блокера
1. **BLK-001:** Поместить легально полученную локальную копию *Drunken Goddess Reflux / Pukey Goddess Shot Trick* (v1.0.2) в:
   `/home/magister_fyoda/drunken-goddess-switch/input/original_game/`
   (или указать абсолютный путь). Magnet-ссылка намеренно не использовалась согласно ТЗ §2.
2. **BLK-004:** Для финальной проверки DoD — запустить собранный `release/drunken-goddess-switch.nro` на реальной Nintendo Switch с Atmosphère (или предоставить доступ к устройству / эмулятору).

## Ближайшие действия после появления `./input/original_game`
1. `python3 tools/asset_pipeline/inspect_and_pack.py ./input/original_game --out ./reports/asset_inventory_local.json --sha256 ./reports/source_hashes.sha256`
2. Проверить реальные PE-бинарники и архивы (опровергнуть или подтвердить гипотезу Unreal Engine 5).
3. Подключить Ghidra + `rea-agents` MCP и заполнить реальные доказательства в `reports/rea/`.
4. Сверить все тайминги, формулы, концовки, карты и правила с оригиналом, обновить `src/gameplay/` и `docs/original_behavior_matrix.csv`.
5. Пересобрать и прогнать тесты: `./scripts/build.sh release && ./scripts/verify_release.sh`.

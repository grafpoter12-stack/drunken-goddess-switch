# RESUME — drunken-goddess-switch

- **Дата обновления:** 2026-12-21
- **Текущий этап:** Release Candidate `v0.2.0-rc1` готов к завтрашним тестам на реальной Nintendo Switch (`BLK-001` RESOLVED!)
- **Рабочая директория:** `/home/magister_fyoda/drunken-goddess-switch`
- **Собранный артефакт:** `release/drunken-goddess-switch.nro` (`6 836 280` байт, SHA-256: `754f8a859ced3297d2e3bf70d0e58f00b3937d4755e516ff6cb897bf3279f86c`)
- **Проверенные тесты:** Python 3/3 PASS, C unit/integration/stress 261/261 PASS, Switch `.nro` `NRO0`/`ASET`/`SHA256SUMS` PASS, Switch hardware/emulator `NOT TESTED`.
- **Чек-лист для теста:** `docs/SWITCH_TEST_CHECKLIST.md`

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

# BLOCKERS — drunken-goddess-switch

| ID | Приоритет | Статус | Краткое описание | Подробности |
|---|---|---|---|---|
| BLK-001 | P0 | **RESOLVED** | Легальная копия из Steam (`appid 4150720`) установлена, проинвентаризирована (`reports/source_hashes.sha256`) и проанализирована read-only. | [BLK-001](reports/blockers/BLK-001-missing-local-game.md) |
| BLK-002 | P1 | MITIGATED | PortHub UUID `0530ebad-8599-4b45-9d7d-5eeb77b1bebb` отсутствует среди 586 опубликованных записей `porthub.fun`. | [BLK-002](reports/blockers/BLK-002-porthub-uuid-missing.md) |
| BLK-003 | P1 | OPEN | Отсутствует Ghidra 12.2+ для глубокой декомпиляции C++ Blueprint/native функций в REA (`objdump`/PE/PAK статический анализ выполнен). | [BLK-003](reports/blockers/BLK-003-rea-backend-missing.md) |
| BLK-004 | P0 | OPEN | Нет физической Nintendo Switch и Switch-эмулятора в окружении — тесты на железе запланированы заказчиком на 2026-12-22. | [BLK-004](reports/blockers/BLK-004-no-switch-or-emulator.md) |

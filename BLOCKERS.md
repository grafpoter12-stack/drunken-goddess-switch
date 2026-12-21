# BLOCKERS — drunken-goddess-switch

| ID | Приоритет | Статус | Краткое описание | Подробности |
|---|---|---|---|---|
| BLK-001 | P0 | OPEN | Отсутствует локальная легальная копия оригинальной игры (1.0.2); передана только magnet-ссылка на `bt4.t-ru.org`. | [reports/blockers/BLK-001-missing-local-game.md](reports/blockers/BLK-001-missing-local-game.md) |
| BLK-002 | P1 | MITIGATED | PortHub UUID `0530ebad-8599-4b45-9d7d-5eeb77b1bebb` отсутствует среди 586 опубликованных записей `porthub.fun`. | [reports/blockers/BLK-002-porthub-uuid-missing.md](reports/blockers/BLK-002-porthub-uuid-missing.md) |
| BLK-003 | P1 | OPEN | Отсутствуют локальный Ghidra/Hopper/IDA backend для REA и целевой PE-бинарник для статического анализа. | [reports/blockers/BLK-003-rea-backend-missing.md](reports/blockers/BLK-003-rea-backend-missing.md) |
| BLK-004 | P0 | OPEN | Нет физической Nintendo Switch и нет установленного Switch-эмулятора (Ryujinx/Eden/etc.) в окружении. | [reports/blockers/BLK-004-no-switch-or-emulator.md](reports/blockers/BLK-004-no-switch-or-emulator.md) |

> **Примечание:** Ни один из блокеров не останавливает выполнение независимых инженерных задач (проектирование, asset pipeline, clean-room runtime, сборка реального `.nro`, unit/integration/scenario тесты и документация).

# BLOCKERS — drunken-goddess-switch

| ID | Приоритет | Статус | Краткое описание | Подробности |
|---|---|---|---|---|
| BLK-001 | P0 | **RESOLVED** | Легальная копия из Steam (`appid 4150720`) установлена, проинвентаризирована (`reports/source_hashes.sha256`), UE5-ресурсы полностью экспортированы (`1931` JSON, `89` GLB, `1520+` PNG, `890` OGG, `85` MP4). | [BLK-001](reports/blockers/BLK-001-missing-local-game.md) |
| BLK-002 | P1 | MITIGATED | PortHub UUID `0530ebad-8599-4b45-9d7d-5eeb77b1bebb` отсутствует; изучен `HolyJoey/buckshot-roulette-nx` (применён паттерн separation of runtime + local pack, shader warmup, diagnostics overlay). | [BLK-002](reports/blockers/BLK-002-porthub-uuid-missing.md) |
| BLK-003 | P1 | OPEN (Non-Blocking) | Отсутствует Ghidra 12.2+ для декомпиляции C++ / `ChobiScript`; все `DataAsset`, `WidgetBlueprint` (`WB_*`), `LocalizeTextData`, карты `LV_Sandbox_MainGame_*` и таблицы `UECodeGen_Private` успешно извлечены без Ghidra. | [BLK-003](reports/blockers/BLK-003-rea-backend-missing.md) |
| BLK-004 | P0 | **OPEN** | Нет физической Nintendo Switch / эмулятора в окружении — требуется проверка собранного `v2.0.0-3d-ue5` `.nro` владельцем на консоли (и фото/скриншоты для `reports/visual_parity/`). | [BLK-004](reports/blockers/BLK-004-no-switch-or-emulator.md) |

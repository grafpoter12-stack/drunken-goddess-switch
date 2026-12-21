# Asset Conversion Tests

- **Инструмент:** `tools/asset_pipeline/inspect_and_pack.py`
- **Автотест:** `tools/asset_pipeline/test_inspect_and_pack.py`
- **Проверяемые сценарии:**
  1. Распознавание синтетической структуры UE5 (`Engine/Binaries/Win64/*.exe`, `pakchunk0.pak` с footer magic `0x5A6F12E1`, `.utoc`, `.png`, `.wav`, `.ogg`) и генерация `manifest.json`.
  2. Корректная обработка пустой директории (`procedural_fallback`).
  3. Распознавание Godot `.pck` (`GDPC`).
- **Реальная конвертация ассетов игры:** `NOT TESTED` (ожидается `BLK-001`).
- **Статус запуска автотестов:** фиксируется при выполнении `./scripts/test.sh` и в `FINAL_REPORT.md`.

# REA Setup Report

- **Дата:** 2026-12-21
- **Источник:** официальный пакет npm `rea-agents` v7.1.0 ([github.com/morluto/rea](https://github.com/morluto/rea), лицензия MIT)
- **Команда проверки (read-only, без изменения конфига агента):**
  ```bash
  npx --yes rea-agents@7.1.0 doctor --json > reports/rea/doctor_output.json
  ```

## Результаты диагностики (см. `reports/rea/doctor_output.json`)
| Компонент | Статус | Детали |
|---|---|---|
| Node.js | **OK** | `v24.22.3` (требуется `^22.23.4 \|\| ^24.22.1 \|\| >=26.12.1`) |
| ОС | **OK** | Fedora 44 (Linux x86_64) |
| Java (JDK) | **OK** | OpenJDK `25.0.5.1` (удовлетворяет требованию Ghidra: JDK 25+) |
| Ghidra | **NOT CONFIGURED** | `GHIDRA_INSTALL_DIR` не задан (требуется Ghidra 12.x >= 12.2) |
| Hopper | **MISSING** | Не установлен |
| IDA | **NOT CONFIGURED** | `REA_IDA_MCP_CONFIG` не задан |
| JADX / Kuna | **NOT CONFIGURED** | Не установлены (для Win64 PE не требуются) |
| Antigravity MCP config | **DETECTED (MISSING ENTRY)** | `/home/magister_fyoda/.gemini/config/mcp_config.json` (изменения не вносились) |
| OpenCode MCP config | **DETECTED (MISSING ENTRY)** | `/home/magister_fyoda/.config/opencode/opencode.json` (изменения не вносились) |
| REA Catalog | **OK** | 228 CLI-команд, 285 MCP-инструментов, 6 промптов |

## Причина отсутствия записи в конфиги агентов
По правилам безопасности и согласно BLK-001/BLK-003 (нет целевого бинарника и нет Ghidra) автоматическая мутация MCP-конфигов не выполнялась. После получения легального PE (BLK-001):
1. Создать резервную копию `~/.gemini/config/mcp_config.json`.
2. Установить официальный релиз Ghidra 12.2+ и задать `GHIDRA_INSTALL_DIR` и `JAVA_HOME`.
3. Выполнить `npx rea-agents@7.1.0 setup` и `npx rea-agents@7.1.0 doctor --provider ghidra --json`.

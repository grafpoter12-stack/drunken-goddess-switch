# Source Inventory — Drunken Goddess Reflux / Pukey Goddess Shot Trick

- **Дата:** 2026-12-21
- **Ожидаемая директория:** `./input/original_game`
- **Фактический статус:** **НЕ ПРЕДОСТАВЛЕНА** (см. `BLK-001`)

## Проверенные локальные пути
| Путь | Наличие игры | Примечание |
|---|---|---|
| `/home/magister_fyoda/drunken-goddess-switch/input/original_game` | Нет | Директория пуста |
| `/home/magister_fyoda/Загрузки/Telegram Desktop/` | Нет | Только `ТЗ_Drunken_Goddess_Switch_Port.md` и посторонние учебные файлы |
| `/home/magister_fyoda/.local/share/Steam/steamapps/common/` | Нет | Установлена только `OxygenNotIncluded` |

## Полученная ссылка в ТЗ
- Magnet-ссылка на трекер `bt4.t-ru.org` (`Drunken Goddess Reflux / Pukey Goddess Shot Trick [P] [RUS + ENG + 13 / JPN] (2026, Arcade) (1.0.2) [Portable]`).
- **Не использовалась** согласно ТЗ §2 (запрет загрузки пиратских копий с трекеров).

## Неподтверждённые локальные характеристики (подлежат проверке после BLK-001)
- Дерево файлов, размеры, SHA-256 — `NOT VERIFIED`
- PE-типы EXE/DLL, архитектура, таблицы импорта/экспорта, строки — `NOT VERIFIED`
- Архивы ресурсов (`.pak`/`.utoc`/`.ucas`/иные), локализации, конфиги, шрифты, аудио, видео — `NOT VERIFIED`
- Сетевые зависимости и DRM (Steamworks API и т. п.) — `NOT VERIFIED`
- Механизм сохранений и фактический способ запуска — `NOT VERIFIED`

## Автоматизация
После помещения легальной копии в `./input/original_game/` выполните:
```bash
python3 tools/asset_pipeline/inspect_and_pack.py ./input/original_game \
  --out ./reports/asset_inventory_local.json \
  --sha256 ./reports/source_hashes.sha256
```

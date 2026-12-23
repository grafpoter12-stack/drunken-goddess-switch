# RESUME — drunken-goddess-switch

- **Дата обновления:** 2026-12-23
- **Текущий этап:** **`v2.1.0-3d-ue5`** (`port/full-fidelity-v2`, выполнена программа ТЗ v4.1):
  - Завершены исследования треков A/B/C/D и создан рабочий ARM64 прототип статической рекомпиляции ([static_recomp_proto.py](tools/research/static_recomp_proto.py)).
  - Создан и проверен **Differential QA Harness** (`qa/tools/pc_observer.py`, `switch_intake.py`, `diff_analyzer.py`), выполнены 4 живых захвата Steam-версии на headless Mutter (`pc_traced_01`, `pc_baseline_01`, `pc_battle_01`, `pc_glasses_01`).
  - Выполнены калибровка игры по UE5 Ground Truth (`15..34` игрок, `6/12/18..168` Фамм, `12` напитков, `10` карт, `18` правил, Полка с бутылками `Замена`/`Играть` + `Бонус за челлендж`), экран предупреждения `WB_Boot`, выравнивание `WB_Title` (`Ver.1.0.2`), и встраивание оригинальной 256×256 иконки в `.nro` (`ASET icon_sz=32419` Б).
- **Готовая папка для SD-карты (`~320 MiB`):** `private_assets/sd_ready/switch/drunken-goddess-switch/`
- **Копировать на Switch:** в `sdmc:/switch/drunken-goddess-switch/` через **DBI → `External SD Card`** (НЕ `MicroSD Install`!).
- **`.nro` SHA-256 (`build/` = `release/` = `sd_ready/`):** `4005335f61d8b33001cffef2e814737f93b577b58bf7a9c63a16cc6408dc3799` (`23 531 227` байт)
- **Проверенные тесты:** Python asset pipeline `3/3 PASS`, C host/integration/stress `328/328 PASS`, `verify_release.sh PASS`, `qa/tools/test_qa_harness.py` `1/1 OK`, `static_recomp_proto.py OK`; живое прохождение PC + запись `640x360 @ 10fps` завершены ([docs/mechanics_and_interactions_complete.md](docs/mechanics_and_interactions_complete.md)); Switch hardware/emulator: **NOT TESTED (`BLK-004`)**.

## Оставшиеся внешние блокеры
1. **BLK-004 (P0):** Физическая проверка обновлённой `.nro` на реальной Nintendo Switch (иконка в Homebrew Menu, экран «Просьба от адского бара», главное меню `WB_Title`, полка с бутылками `Замена`/`Играть`, 3D-бар, звук, 30-мин прогон) + фото/видео экрана через `qa/tools/switch_intake.py` -> `diff_analyzer.py`.
2. **HOME Menu Forwarder (P1 optional):** Создание отдельного `.nsp` forwarder требует пользовательских `prod.keys` владельца консоли.

# FINAL_REPORT — `drunken-goddess-switch` (`v2.1.0-3d-ue5`, TZ v4.1)

## 1. Исполнительное резюме
Выполнена полная исследовательская и инженерная программа **TZ v4.1 (`port/full-fidelity-v2`, v2.1.0-3d-ue5)**:
1. Проведены параллельные исследования всех 4 технических направлений (Tracks A/B/C/D) с практическим кросс-компилируемым прототипом ARM64 статической рекомпиляции (Track B) и архитектурным решением [`docs/adr/ADR-0001-architecture-selection.md`](docs/adr/ADR-0001-architecture-selection.md).
2. Создан неинвазивный **Differential QA Harness** (`qa/tools/`): **PC Reference Observer** (`pc_observer.py` на headless Mutter `1280x720` + PipeWire + Proton Experimental), **Switch Evidence Intake** (`switch_intake.py` с авто-деварпом перспективы фото и `libtesseract.so.5.5` OCR) и **Differential Analyzer** (`diff_analyzer.py`).
3. Выполнены **4 живых захвата Steam-версии** (`boot_to_title`, `title_to_newgame_bar`, `battle_flow_full`, `battle_glasses`) и извлечён полный Ground Truth из UE5 DataAssets/DataTables (`private_assets/ue5_truth_dump.json`, `docs/content_manifest.csv` — `4,439` ассетов).
4. Устранены критические расхождения Switch-порта с реальной PC-версией и сквозным прохождением ([`docs/mechanics_and_interactions_complete.md`](docs/mechanics_and_interactions_complete.md)): в `.nro` встроена оригинальная **256×256 иконка игры** (`ASET icon_sz=32419`), добавлен стартовый экран **`WB_Boot` («Просьба от адского бара»)**, выровнено меню **`WB_Title`** (`Ver.1.0.2`), откалиброваны числовые шкалы UE5 (**Игрок `15..34`**, **Фамм `6/12/18..168`**, кривая XP `30, 33...` с сохранением уровня/монет после «ПОГИБЕЛИ»), реализована 3-рюмочная одновременная рулетка с мгновенной выплатой «Бонуса за челлендж» (`×1.5` / `×2.0`) каждый ход, **12 напитков**, **10 карт «Хмельного трюка»** (`[R1]` + `[L1]`), **18 правил Фамм** (каждую 3-ю рюмку), двойные вертикальные трубки табло счёта и интерактивы `Search Mode` (`Выпей со мной`, `Кролик-плюш +50`).
5. Многоагентная верификация в живой игре: Агент 1 (`game_player`) прошёл Раунд 1 с победой + 3D `Search Mode` + Раунд 2 с намеренным поражением (`ПЛОХОЙ ФИНАЛ: ПОГИБЕЛЬ`); Агент 2 (`video_recorder`) записал прохождение в `640x360 @ 10fps` (`playthrough_20261223_180517.mkv`, `96.75 MiB` + `playthrough_lowres_360p.mp4`, `64.70 MiB`); Агент 3 (`mechanics_chronicler`) зафиксировал полный разбор механик в [`docs/mechanics_and_interactions_complete.md`](docs/mechanics_and_interactions_complete.md).

---

## 2. Итоги исследования треков A / B / C / D
| Track | Суть | Проверенный результат | Вердикт | Документ |
|---|---|---|---|---|
| **A (`autorun`)** | Запуск Win64 UE5 через translation layer на Switch | `autorun` поддерживает Linux x86_64/Wine, но не Horizon OS; UE5.8 (`151.4 МБ`, `.text 0x68efbac`, 41+13 DLL) требует DX12/D3D11 + Wine64 | **Отклонён для продакшена** (документировано) | [`docs/autorun_compatibility.md`](docs/autorun_compatibility.md) |
| **B (x64->ARM64)** | Статическая рекомпиляция Win64 Shipping `.exe` в ARM64 C | Прототип `tools/research/static_recomp_proto.py` поднял реальную функцию `RVA 0x11560e0..0x11560ff` (`cmpxchg`) -> C11 -> verified ARMv8 `ldaxr`/`stlxr` (`aarch64-none-elf-gcc`); но полный подъём `458,625` `.pdata` + UE5 Win32 ABI нецелесообразен без месячного проекта | **Исследовательский прототип PASS; отклонён для полного движка** | [`docs/static_recompilation_research.md`](docs/static_recompilation_research.md) |
| **C (REA + CUE4Parse/retoc)** | Полное извлечение UE5 DataAssets, UMG layout, карт, медиа и локализации | `4,439` записей каталогизированы; получены точные таблицы `DT_PlayerLevelStatus`, `DA_GameLevel_01..05`, `DA_Drink_*`, `DA_SkillItemV2_*`, `DA_FamSkillItem_*`, all 15 языков | **Принят как Source of Truth** | [`docs/rea_methodology.md`](docs/rea_methodology.md), [`docs/content_manifest.csv`](docs/content_manifest.csv) |
| **D (Native Switch + Buckshot NX)** | Нативный C11/GLES3/FFmpeg/SDL2_mixer `.nro` + паттерны `buckshot-roulette-nx` | Собрано чисто (`0 warnings`, `23 531 227` Б), вшита 256×256 PE-иконка, 328/328 тестов пройдены | **Принят для целевого `.nro`** | [`docs/buckshot_nx_reference.md`](docs/buckshot_nx_reference.md), [`docs/adr/ADR-0001-architecture-selection.md`](docs/adr/ADR-0001-architecture-selection.md) |

---

## 3. Differential QA Harness & PC Reference Observer (Fedora 44)
- **Неинвазивный наблюдатель PC:** [`qa/tools/pc_observer.py`](qa/tools/pc_observer.py) запускает изолированную сессию `dbus-run-session -- mutter --headless --virtual-monitor 1280x720`, записывает видео через `org.gnome.Mutter.ScreenCast` + GStreamer `pipewiresrc`, звук через `pw-record`, управляет вводом через `org.gnome.Mutter.RemoteDesktop` и собирает `/proc`, Proton/UE4/journalctl метрики.
- **Intake для фото/видео Switch без взлома/sysmodule:** [`qa/tools/switch_intake.py`](qa/tools/switch_intake.py) (EXIF поворот, 4-corner auto-dewarp к `1280x720`, проверка бликов/смаза/муара FFT, OCR через `/usr/lib64/libtesseract.so.5.5`).
- **Анализатор расхождений:** [`qa/tools/diff_analyzer.py`](qa/tools/diff_analyzer.py) (SSIM, PSNR, Sobel gradient corr, HSV histogram corr, luma quadrants, overlay + INFERNO diff heatmap, audio RMS diff -> `state_diff.json`, `report.md`, `report.html`).
- **Живые прогоны PC Reference Observer:**
  - `pc_traced_01` (`boot_to_title.json`): `24.97s` аудио (`rms=0.6008`), выявлены стартовый экран `WB_Boot` («Просьба от адского бара») и все элементы `WB_Title` (`Ver.1.0.2`, «Удалить сохранение», 4 центральные + 5 нижних кнопок).
  - `pc_baseline_01` (`title_to_newgame_bar.json`): `36.85s` аудио (`rms=0.3721`), `CP-07` выявил Полку с 3 бутылками на цепях (`5 5 1`), плашку «Бонус за челлендж» (`+16`), деревянное табло «Фамм 0/6 | Ты 0/15», верхнюю плашку раунда и `[Проверить руку]`.
  - `pc_battle_01` (`battle_flow_full.json`, `54.93s`) и `pc_glasses_01` (`battle_glasses.json`, `50.69s`): подтверждены hover/press состояния `[Замена]` и `[Играть]`.

---

## 4. Сборка, целостность и верификация (`2.1.0-3d-ue5`)
| Проверка | Результат после финальных правок |
|---|---|
| `tools/asset_pipeline/test_inspect_and_pack.py` | **PASS** (`3/3`, `0.003s`) |
| `make test` (`gcc -std=c11 -Wall -Wextra -Werror`) | **PASS** (`328/328` assertions, 0 failed) |
| `qa/tools/test_qa_harness.py` | **PASS** (`1/1`) |
| `tools/research/static_recomp_proto.py` | **PASS** (host `gcc` + ARM64 `ldaxr`/`stlxr`) |
| `./scripts/build.sh release` + `./scripts/verify_release.sh` | **PASS** (`drunken-goddess-switch.nro`: `23 531 227` B, `SHA-256 = 4005335f61d8b33001cffef2e814737f93b577b58bf7a9c63a16cc6408dc3799`, `NRO0 = 23482368`, `ASET icon_sz = 32419`) |
| Switch `sd_ready/` синхронизация | **PASS** (`sha256sum` идентичен `release/drunken-goddess-switch.nro`) |
| Реальная консоль Nintendo Switch / Эмулятор | **NOT TESTED (`BLK-004`)** — ожидает живого теста и фото/видео экрана от `@KaDZuto` |

## 5. Известные пробелы и дальнейшие шаги
1. **`BLK-004` (Switch HW Test):** Установить обновлённую сборку из `private_assets/sd_ready/switch/drunken-goddess-switch/` на SD через **DBI -> `External SD Card`** и прислать фото/видео экрана (Boot Warning, Main Menu, Bottle Shelf, Glass Select, Hand View, Endings) для прогона через `switch_intake.py` -> `diff_analyzer.py`.
2. **`DEF-V4-03` / `DEF-V4-08` / `DEF-V4-09`:** Начальный экран выбора сложности (`Normal` / `Hard` cards), все `19` интерактивных точек `SearchMode` (включая граммофон и все души) и 3-вкладочный `WB_Setting` готовы к следующей итерации после обратной связи с реальной консоли.

# drunken-goddess-switch

Автономный homebrew-порт / clean-room прототип **Drunken Goddess Reflux / Pukey Goddess Shot Trick** для **Nintendo Switch (Atmosphère)**, разработанный по `ТЗ_Drunken_Goddess_Switch_Port.md` (v1.0).

> [!IMPORTANT]
> **Статус проекта (честная фиксация):**
> - **Локальная легальная копия оригинальной игры отсутствует (`BLK-001`)** — в ТЗ передана только magnet-ссылка на трекер `bt4.t-ru.org`, которая **не использовалась** (ТЗ §2).
> - Репозиторий содержит **100% собственный clean-room код**, воспроизводимый Switch `.nro` с процедурной графикой (встроенный кириллический+ASCII шрифт) и процедурным аудио (48 кГц stereo PCM), asset pipeline для будущей легальной копии, автотесты и доказательные отчёты.
> - **Проверка на физической Switch и в эмуляторе: `NOT TESTED` (`BLK-004`).**

## Быстрый старт (сборка)
```bash
./scripts/build.sh release
```
Требуются: `podman` + образ `docker.io/devkitpro/devkita64:latest`, `python3`.

## Установка на Nintendo Switch
Скопируйте `release/drunken-goddess-switch.nro` в:
```
sdmc:/switch/drunken-goddess-switch/drunken-goddess-switch.nro
```
Запустите через **Homebrew Menu** (рекомендуется Title Takeover: удерживайте **R** при старте любой игры).

## Основные документы
- [FINAL_REPORT.md](FINAL_REPORT.md) — итоговый отчёт, матрица тестов и честный перечень ограничений
- [TASKS.md](TASKS.md), [DECISIONS.md](DECISIONS.md), [BLOCKERS.md](BLOCKERS.md), [RESUME.md](RESUME.md)
- [docs/architecture.md](docs/architecture.md) · [docs/gameplay_spec.md](docs/gameplay_spec.md) · [docs/state_machine.md](docs/state_machine.md) · [docs/ui_flow.md](docs/ui_flow.md) · [docs/controls.md](docs/controls.md)
- [docs/build.md](docs/build.md) · [docs/install.md](docs/install.md) · [docs/troubleshooting.md](docs/troubleshooting.md) · [docs/known_issues.md](docs/known_issues.md)
- [reports/porthub_architecture_review.md](reports/porthub_architecture_review.md) · [reports/architecture_decision.md](reports/architecture_decision.md) · [reports/rea/setup.md](reports/rea/setup.md)
- [NOTICE](NOTICE) · [LICENSES/](LICENSES/)

## Лицензия
Собственный код и документация распространяются под лицензией **MIT** (`LICENSES/MIT.txt`). Встроенный bitmap-шрифт растеризован из **Liberation Mono Bold (OFL-1.1)** (`LICENSES/OFL-LiberationMono.txt`). Никакие коммерческие файлы, EXE, DLL, дампы, ключи или защищённые ресурсы оригинальной игры не включены.

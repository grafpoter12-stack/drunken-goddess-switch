# drunken-goddess-switch

Автономный 3D homebrew-порт **Drunken Goddess Reflux / Pukey Goddess Shot Trick** для **Nintendo Switch (Atmosphère)** на OpenGL ES 3.0 (`libnx` + `SDL2` + `SDL2_mixer` + `SDL2_ttf` + `FFmpeg 7.1`).

> [!IMPORTANT]
> **Статус проекта (честная фиксация):**
> - **Версия:** `2.0.0-3d-ue5` (ветка `port/full-fidelity-v2`).
> - Локальный asset pipeline (`UE 5.8`, `Bacchus`) извлекает оригинальные `.dmesh`/`.dscene`, 1 531 PNG текстур (включая оригинальный UI `WB_Title` / `WB_MainGame` / `T_CARD_I_*`), 890 `.ogg` (BGM/ME/SE/Voice), 85 `.mp4` и RU/EN локализацию из собственной легальной копии игры в `private_assets/` (**никогда не коммитится в Git**).
> - **Автотесты (Host + Switch Cross-Build):** Python 3/3 PASS, C 291/291 PASS, `./scripts/verify_release.sh` PASS.
> - **Проверка на физической Nintendo Switch / эмуляторе:** **`NOT TESTED` (`BLK-004`)**.

## Быстрый старт (сборка)
```bash
./scripts/build.sh release
```
Требуются: `podman` + образ `docker.io/devkitpro/devkita64:latest`, `python3`.

## Установка на Nintendo Switch
Скопируйте локально собранную папку `private_assets/sd_ready/switch/drunken-goddess-switch/` целиком в:
```
sdmc:/switch/drunken-goddess-switch/
```
Запустите через **Homebrew Menu** строго в режиме **Title Takeover** (удерживайте **R** при запуске любой игры). Нажмите **`-` (Minus)** в игре для просмотра оверлея диагностики (версия, Git SHA, FPS, GLES3 и OGG-аудио).

## Отчёты и документация
- [reports/build_identity.md](reports/build_identity.md) · [reports/qa_final.md](reports/qa_final.md)
- [reports/ue5/world_inventory.md](reports/ue5/world_inventory.md) · [reports/gameplay/original_gameplay_audit.md](reports/gameplay/original_gameplay_audit.md)
- [TASKS.md](TASKS.md) · [BLOCKERS.md](BLOCKERS.md) · [RESUME.md](RESUME.md) · [CHANGELOG.md](CHANGELOG.md)
- [docs/install.md](docs/install.md) · [docs/architecture.md](docs/architecture.md) · [docs/controls.md](docs/controls.md)
- [NOTICE](NOTICE) · [LICENSES/](LICENSES/)

## Лицензия
Собственный код и инструменты распространяются под лицензией **MIT** (`LICENSES/MIT.txt`). Коммерческие ресурсы оригинальной игры в репозиторий не входят.

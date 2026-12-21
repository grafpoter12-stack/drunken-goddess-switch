# Сборка проекта (Build Instructions)

## Требования
- **Podman** (или Docker) с доступом к образу `docker.io/devkitpro/devkita64:latest` (включает `devkitA64 r29.2`, `libnx 4.12.0`, `switch-sdl2 2.28.5`, `switch-tools`, `gcc`, `make`).
- **Python 3.10+** (для `tools/asset_pipeline/` и скриптов проверки).

## Воспроизводимая сборка одной командой
```bash
./scripts/build.sh release
```

Что делает скрипт:
1. Проверяет доступность Podman и образа `devkitpro/devkita64:latest`.
2. Компилирует и запускает все host-тесты (`./scripts/test.sh`).
3. Компилирует ARM64 `.elf`, генерирует `.nacp` и собирает `build/drunken-goddess-switch.nro` через `elf2nro`.
4. Упаковывает `release/` (`./scripts/package.sh`): `.nro`, инструкции RU/EN, `CHANGELOG.md`, `LICENSES/`, `NOTICE`, `manifest.json`, `SHA256SUMS`.
5. Проверяет релиз (`./scripts/verify_release.sh`).

## Проверка asset pipeline на вашей легальной копии (после BLK-001)
```bash
python3 tools/asset_pipeline/inspect_and_pack.py ./input/original_game \
  --out ./reports/asset_inventory_local.json \
  --sha256 ./reports/source_hashes.sha256 \
  --manifest ./private_assets/manifest.json
```

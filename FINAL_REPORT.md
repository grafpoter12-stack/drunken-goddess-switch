# FINAL REPORT — drunken-goddess-switch (v0.3.0-full)

- **Дата:** 2026-12-22
- **Версия:** **`0.3.0-full`** (полноценный локальный видео/аудио-порт на реальных ресурсах Steam-копии `appid 4150720`)
- **Целевая платформа:** Nintendo Switch (Tegra X1, Atmosphère homebrew, `.nro`)

## 1. Что изменилось в `v0.3.0-full`
После честной критики прототипа `v0.2.0-rc1` проект полностью переведён на **реальные игровые видео, анимации, встроенное аудио и готическую типографику**:
- **Извлечение из вашей легальной Steam-копии (`extract_local_pak_media.py`):** из незашифрованного UE5.8 `.pak` v12 (`bEncryptedIndex=0`) извлечены **все 85 реальных `.mp4` роликов** (`461.6 MiB`).
- **Анализ и удаление хромакея (`transcode_for_switch.py`):** визуальная проверка выявила, что ролики `T_FAM_*`, `T_PLAYER_*` и `T_FAM_RULE_CUTIN` сняты на `#00FF00` хромакее. Автоматически сконвертированы все **85 клипов** (**66 с `colorkey + despill`** поверх реального размытого фона свечной таверны *Pandemonium* из `T_PRERENDER_TITLE.mp4`!) в Switch-friendly **`1280×720` H.264 Constrained Baseline (без B-frames) + AAC 48 кГц стерео** — размер сжался с `461.6 MiB` до **`88.3 MiB`**.
- **Нативный Switch-видеоплеер (`src/video/video_player_ffmpeg.c`):** **`switch-ffmpeg 7.1-5`** (`libavformat`, `libavcodec`, `libswresample`, `libswscale`, `libavutil`), прямой аплоад `SDL_PIXELFORMAT_IYUV` текстур без CPU RGB-конверсии, `thread_count = 3`, реальное встроенное AAC аудио, без чёрных вспышек между роликами.
- **Режиссёр сцен (`src/video/clip_director.c`):** привязаны вступление (`T_PRERENDER_OP_EN.mp4`), анимированное меню (`T_PRERENDER_TITLE.mp4`), `STANDBY` по стадиям опьянения `A/B/C`, `CHEERS`, `DRINK`, `SHUFFLE`, `RULE_CUTIN`, `PUKE`, `RESULT`, все 12 трюков игрока (`T_PLAYER_*`), коридор (`T_PRERENDER_CORRIDO`), лестница/смерть, дверь, наказание, `CRIME`, `SPECIALART_000..030`.
- **Типографика и UI:** **`switch-sdl2_ttf 2.22.0-2`** + `FreeType` + `HarfBuzz` со шрифтом **Liberation Serif Bold (OFL-1.1, кириллица + латиница)**, тёмно-золотой полупрозрачный HUD, оставляющий центр экрана полностью открытым для живой **Femme Soule**.

## 2. Готовая папка для копирования на SD-карту Switch (**110 МБ**)
```text
private_assets/sd_ready/switch/drunken-goddess-switch/
  drunken-goddess-switch.nro   (21 823 544 байт, SHA-256: 7ee7fd0836e3fd10dee8f3e9117565f49556b110772fed2531b4f48bc1ccdd67)
  manifest.json                (85 клипов, 66 с удалённым хромакеем)
  fonts/LiberationSerif-Bold.ttf
  movies/*.mp4                 (85 реальных клипов, 88.3 MiB)
```
Копировать через **DBI → MTP Responder → `External SD Card`** (НЕ `MicroSD Install`!) в `sdmc:/switch/drunken-goddess-switch/`, запускать через **Homebrew Menu (Title Takeover: R + любая игра)**.

## 3. Результаты проверок
- `tools/asset_pipeline/test_inspect_and_pack.py`: **PASS (3/3)**
- `make test` (`-Wall -Wextra -Werror`): **PASS (261/261)**
- `make switch` (`devkitA64 r29.2`, `FFmpeg 7.1-5`, `SDL2_ttf 2.22.0-2`, `libnx 4.12.0`): **PASS (0 warnings / 0 errors)**
- `./scripts/verify_release.sh`: **PASS** (`NRO0`, `ASET`, `SHA256SUMS`)
- Визуальная проверка перекодированных кадров (`TYPEB`, `COINTOSS`, `RULE_CUTIN`, `PUKE`): **PASS** (зелёного экрана и ореолов нет!)
- Тестирование на реальной Nintendo Switch: **NOT TESTED** (ждёт запуска пользователем по [docs/SWITCH_TEST_CHECKLIST.md](docs/SWITCH_TEST_CHECKLIST.md))

## 4. Приватность и лицензии
- Папка `private_assets/` исключена в `.gitignore` — **коммерческие `.mp4` и бинарники НЕ попадают в Git**.
- Исходный код: **MIT** (`LICENSES/MIT.txt`).
- Шрифты: **OFL-1.1** (`LICENSES/OFL-LiberationMono.txt`, `LICENSES/OFL-LiberationSerif.txt`).
- FFmpeg: **LGPL-2.1+** (зависимость сборки `devkitPro switch-ffmpeg`).

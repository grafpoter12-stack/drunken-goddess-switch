# Установка на Nintendo Switch (Atmosphère) — v0.3.0-full

## Что нужно скопировать на SD-карту
> **Важно:** НЕ используйте `MicroSD Install` в DBI/Tinfoil (это только для `.nsp`/`.xci`). Просто **скопируйте папку** через **DBI → MTP Responder → `External SD Card`**, FTP (binary mode) или кардридер!

Скопируйте всю готовую локальную папку:
```text
private_assets/sd_ready/switch/drunken-goddess-switch/
```
в корень `/switch/` на SD-карте Switch, чтобы получилось:
```text
sdmc:/switch/drunken-goddess-switch/
  drunken-goddess-switch.nro    (21 МБ — libnx + SDL2 + SDL2_ttf + FFmpeg 7.1)
  manifest.json
  fonts/
    LiberationSerif-Bold.ttf
  movies/
    *.mp4                       (85 роликов из вашей собственной копии Steam,
                                 сконвертированных под Switch 720p с удалённым хромакеем!)
```

## Запуск
1. Загрузите **Atmosphère**.
2. Откройте **Homebrew Menu** через **Title Takeover** (удерживайте **R** при запуске любой установленной игры — обязательно для полного объёма RAM при декодировании видео!).
3. Запустите **Drunken Goddess Switch**.

## Примечания по приватности и лицензиям
- Папка `private_assets/` создана локально из **вашей собственной легальной копии Steam** (`appid 4150720`) и добавлена в `.gitignore` — коммерческие `.mp4` никогда не публикуются и не попадают в Git.
- Если скопировать только `.nro` без `movies/`, приложение автоматически перейдёт в автономный fallback-режим.

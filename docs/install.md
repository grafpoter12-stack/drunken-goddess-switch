# Установка на Nintendo Switch (Atmosphère) — v2.0.0-3d-ue5

## Что нужно скопировать на SD-карту
> **Важно:** НЕ используйте `MicroSD Install` в DBI/Tinfoil (это только для `.nsp`/`.xci`). Просто **скопируйте папку** через **DBI → MTP Responder → `External SD Card`**, FTP (binary mode) или кардридер!

Скопируйте всю готовую локальную папку:
```text
private_assets/sd_ready/switch/drunken-goddess-switch/
```
в `/switch/` на SD-карте Switch, чтобы получилось:
```text
sdmc:/switch/drunken-goddess-switch/
  drunken-goddess-switch.nro    (GLES3 3D + SDL2_mixer + SDL2_ttf + FFmpeg 7.1)
  manifest.json
  fonts/LiberationSerif-Bold.ttf
  loc/{ru.tsv,en.tsv}
  scenes/bar_world.dscene
  meshes/*.dmesh
  textures/*.png
  audio/{BGM,ME,SE,Voice}/*.ogg
  movies/*.mp4
```

## Запуск
1. Загрузите **Atmosphère**.
2. Откройте **Homebrew Menu** через **Title Takeover** (удерживайте **R** при запуске любой установленной игры — обязательно для полного объёма RAM и стабильных 3D-шейдеров!).
3. Запустите **Drunken Goddess Switch**.
4. Для проверки версии, FPS, аудио/видео потоков и загруженных 3D-мешей в любой момент нажмите **Minus (`-`)** — откроется оверлей диагностики.

## Примечания по приватности и лицензиям
- Папка `private_assets/` создана локально из **вашей собственной легальной копии Steam** (`appid 4150720`) и добавлена в `.gitignore` — коммерческие файлы никогда не публикуются и не попадают в Git.

# CHANGELOG

## 2.0.0-3d-ue5 (2026-12-22)
- **Приведение 3D-порта к оригинальному виду PC/UE5.8 (`port/full-fidelity-v2`):**
  - Добавлен единый `AnimationDirector` ([animation_director.c](src/animation/animation_director.c)) с двумя раздельными видеослоями (`vp_femme` за барной стойкой + `vp_overlay` для Opening/Title/Player-трюков/Ending), синхронизированный с фактическим завершением роликов (`dgs_video_duration_sec` / `dgs_video_has_finished`).
  - Восстановлен оригинальный главный экран по `WB_Title.json`: полноэкранный луп двери «Pandemonium» (`T_PRERENDER_TITLE.mp4`), логотип `BACCHUS_logo_mihon_EN.png` и оригинальные спрайты кнопок `Bacchus_GUI_16_Title_NEWGAME_Button_*` / `title03_Button_*`.
  - В бою клипы игрока `T_PLAYER_*` накладываются отдельным хромакей-слоем поверх живой 3D-сцены, пока Фамме продолжает оставаться за стойкой (`BP_BT0000_C_1`, 16:9 `2.816×1.584m`).
  - Обновлён интерфейс (`WB_MainGame`, `WB_GameMenu`, `WB_Setting`, `WB_GameOver`, `Ending`) под оригинальные текстуры UE5; диагностический оверлей (`[-]`, Git SHA, GLES3, `DgsOggAudioDiag`) скрыт от обычного HUD и включается вручную.
  - Исправлен расчёт мировых координат `LightComponent` в `bake_switch_world.py` и повышено разрешение UI-текстур до 1024px.

## 0.3.0-full (2026-12-22)
- **Полноценный видео/аудио-порт на базе локальной Steam-копии (`appid 4150720`):**
  - Добавлен нативный видеодекодер `src/video/video_player_ffmpeg.c` на **`switch-ffmpeg 7.1-5`** (`libavformat`, `libavcodec`, `libswresample`, `libavutil`, H.264 Baseline `IYUV` texture upload без CPU RGB-конверсии + реальное встроенное AAC 48 кГц стерео аудио).
  - Добавлен режиссёр сцен `src/video/clip_director.c`, привязывающий **все 85 реальных `.mp4` роликов** (`T_PRERENDER_OP_EN`, `T_PRERENDER_TITLE`, `T_FAM_STANDBY_A_TYPEA/B/C`, `CHEERS`, `DRINK`, `SUGGEST`, `SHUFFLE`, `RULE_CUTIN`, `PUKE`, `RESULT`, 12 трюков `T_PLAYER_*`, `CORRIDO`, `TOILET_STAIRS`, `DOOR_OPEN`, `PUNISHMENT`, `CRIME`, `SPECIALART_*`).
  - Добавлен авто-конвертер `tools/asset_pipeline/extract_local_pak_media.py` + `transcode_for_switch.py`: автоматическое определение `#00FF00` хромакея, удаление зелёного фона (`colorkey` + `despill`) и композитинг на реальный размытый фон свечной таверны *Pandemonium*!
  - Подключён **`switch-sdl2_ttf 2.22.0-2`** + `FreeType` + `HarfBuzz` со шрифтом **Liberation Serif Bold (OFL-1.1, кириллица + латиница)** и полным редизайном тёмно-золотого готического HUD поверх живого видео.
  - Пересобран `release/drunken-goddess-switch.nro` (`21 823 544` байт, `0 warnings / 0 errors`, SHA-256 `7ee7fd0836e3fd10dee8f3e9117565f49556b110772fed2531b4f48bc1ccdd67`).

## 0.2.0-rc1 (2026-12-21)
- Инвентаризация Steam-копии, подтверждение UE5.8 (`Bacchus`), выравнивание VDF-контролов.

## 0.1.0-alpha (2026-12-21)
- Первичная clean-room реализация ядра и автотестов.

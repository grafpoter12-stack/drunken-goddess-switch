# TASKS — drunken-goddess-switch (`v2.0.0-3d-ue5`)

## Stage 0–1 — Аудит, референсы и база UE 5.8
- [x] `port/full-fidelity-v2` создана от `main` (`3761ed9`); зафиксирован `reports/build_identity.md`
- [x] Инвентаризация локальной Steam-копии (`appid 4150720`, UE 5.8 `Bacchus`), экспорт `1931` JSON (включая `WB_*`), `89` GLB, `1520+` PNG, `890` Bink Audio, `85` MP4 (`BLK-001` RESOLVED)
- [x] Изучены архитектурные решения `HolyJoey/buckshot-roulette-nx` (separation of runtime + local assets, shader warmup, diagnostics overlay) и ограничения `autorunhq/autorun` (FEX+Wine+VKD3D для UE5 непригоден как замена нативного порта без просадки/несовместимости)

## Stage 2 — 3D-мир и материалы
- [x] Исправлена иерархия `AttachParent` и мировые координаты `LightComponent` в `bake_switch_world.py`
- [x] Запечены 90 `.dmesh` (LOD `1,238,609 -> 239,690` инстансированных полигонов) + `bar_world.dscene` (`reports/ue5/world_inventory.md`, `world_asset_coverage.csv`)
- [x] Проверен `dgs_r3d_load_scene` / warmup / GLES3 диагностика (`[-]` toggle)

## Stage 3 — Оригинальный UI и Title Loop
- [x] В `APP_STATE_MAIN_MENU` подключён оригинальный луп `CLIP_TITLE_LOOP` (`T_PRERENDER_TITLE.mp4`) вместо `CLIP_FEMME_STANDBY_A`
- [x] В `APP_STATE_BOOT` подключён пропуск заставки `[A]/[B]/[+]` без обрезания на 0.4s
- [x] Интерфейс `WB_Title`, `WB_MainGame`, `WB_GameMenu`, `WB_Setting`, `WB_GameOver`, `Ending` переведён на реальные текстуры UE5 (`BACCHUS_logo_mihon_EN`, `Bacchus_GUI_*`, `title03_Button_*`, `Base_Button_*`, `EXPbar_*`, `zabuton_*`, `T_CARD_I_*`)

## Stage 4–5 — Звук и двухслойный Animation Director
- [x] `890/890` `.ogg` декодированы; проверены все `46/46` путей `audio_mixer.c` (`reports/media/audio_catalog.csv`)
- [x] Добавлены `Mix_OpenAudio`/`Mix_Load*` ошибки, startup self-test и счётчики `DgsOggAudioDiag`
- [x] Реализован `AnimationDirector` ([animation_director.c](src/animation/animation_director.c)) с двумя слоями (`vp_femme` + `vp_overlay`): `T_PLAYER_*` накладывается поверх живой 3D-сцены, переходы привязаны к завершению роликов (`dgs_video_has_finished`)

## Stage 6–9 — Сборка, QA и аппаратные тесты
- [x] Обновлены `./scripts/build.sh release`, `scripts/package.sh`, `CHANGELOG.md`, `docs/install.md`
- [x] Пройдены тесты Python 3/3 PASS, C 291/291 PASS (`-Wall -Wextra -Werror`), Switch NRO + `verify_release.sh` PASS
- [ ] Физический запуск на Nintendo Switch и visual parity captures (**OPEN: BLK-004 — NOT TESTED**)
- [ ] Опциональный HOME Menu `.nsp` forwarder (требуются пользовательские `prod.keys` владельца)

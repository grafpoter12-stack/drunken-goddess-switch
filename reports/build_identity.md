# Build Identity & Baseline Audit

| Поле | Фактическое значение (`v2.1.0-3d-ue5`) |
|---|---|
| Git branch | `port/full-fidelity-v2` (backup tag/branch `pre-v4-recovery` -> `bc774ae`) |
| APP_VERSION | `2.1.0-3d-ue5` (runtime menu banner `Ver.1.0.2`) |
| NACP title / version | `Drunken Goddess Switch` / `2.1.0-3d-ue5` |
| NRO SHA-256 (`release/` = `sd_ready/`) | `4005335f61d8b33001cffef2e814737f93b577b58bf7a9c63a16cc6408dc3799` |
| NRO size & ASET icon | `23531227` bytes (`NRO0 = 23482368`, `ASET icon_sz = 32419` [256x256 JPEG], `nacp_sz = 16384`) |
| Renderer backend | OpenGL ES 3.0 (`switch-mesa`, `SDL_GL_CreateContext`, warmup enabled, aspect-fit sprites, bottle shelf & dual-tube scoreboard HUD) |
| Audio backend | `SDL2_mixer` 48 kHz stereo + `libvorbisidec` (892 `.ogg` including `BGM/opening_{en,jp}.ogg`, startup self-test) |
| Video backend | Dual `DgsVideoPlayer` (`vp_femme` 3D billboard + `vp_overlay` title/cutscene/skill/ending) |
| Verification stamp | Python `3/3 PASS`, C `328/328 PASS`, `verify_release.sh PASS`, QA Harness `1/1 PASS`, Track B ARM64 `OK`; HW/Emulator `NOT TESTED (BLK-004)` |

## Ключевые изменения относительно `v2.0.0-3d-ue5` (`bc774ae`)
1. В `Makefile` и `release` интегрирована оригинальная 256×256 иконка игры из PC PE (`private_assets/app_icon_256.jpg` -> `ASET icon_sz=32419`).
2. `APP_STATE_BOOT` отображает официальный дисклеймер `WB_Boot` (`SYS_ATTENTION_010` / `SYS_ATTENTION_020`: «Просьба от адского бара») до/поверх старта ролика с кнопкой `[A] Пропустить`.
3. `APP_STATE_MAIN_MENU` выровнен по `WB_Title` (`main_21.png`): готическая рамка, `Ver.1.0.2`, плашка «Удалить сохранение», малиновый фокус пунктов, нижняя строка ссылок и копирайт.
4. `game_state.{h,c}`, `app.c` и `ui_screens_3d.c` откалиброваны под UE5 DataAssets и сквозное живое прохождение (`docs/mechanics_and_interactions_complete.md`): шкала игрока `15..34`, Фамм `6/12/18..168`, 3-рюмочная одновременная рулетка из 3 бутылок полки, мгновенный пошаговый Бонус за челлендж (`×1.5` при 2 / `×2.0` при 3 совпадающих бутылках), эскалация `Замена` (`0->10->20->30`), кривая XP `DT_PlayerLevelStatus` (`30, 33...`) + перенос Уровня/XP/монет после «ПОГИБЕЛИ», двойные вертикальные трубки на табло «Фамм / Ты» и взаимодействия `Search Mode` (`Выпей со мной`, `Кролик-плюш +50`).

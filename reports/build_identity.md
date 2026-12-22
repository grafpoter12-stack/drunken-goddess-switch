# Build Identity & Baseline Audit

| Поле | Фактическое значение (`v2.0.0-3d-ue5`) |
|---|---|
| Git branch | `port/full-fidelity-v2` (branched from `main` `3761ed9`, build SHA `643ed7c`) |
| APP_VERSION | `2.0.0-3d-ue5` (compiled with `-DDGS_GIT_SHA="643ed7c"`) |
| NACP title / version | `Drunken Goddess Switch` / `2.0.0-3d-ue5` |
| NRO SHA-256 (`build/` = `release/` = `sd_ready/`) | `3fa224cc57d419aef68373e105f2dd619f37eba915b3724d87e5267ac8ff539f` |
| NRO size | `23482424` bytes |
| Renderer backend | OpenGL ES 3.0 (`switch-mesa`, `SDL_GL_CreateContext`, warmup enabled + `T_ENDING_000..100` / `T_SPECIALART_000..020` + `dgs_r3d_draw_sprite_fit`) |
| Audio backend | `SDL2_mixer` 48 kHz stereo + `libvorbisidec` (892 `.ogg` включая `BGM/opening_{en,jp}.ogg`, startup self-test) |
| Video backend | Dual `DgsVideoPlayer` (`vp_femme` 3D billboard + `vp_overlay` title/cutscene/skill/ending) |
| Verification stamp | Python 3/3 PASS, C 316/316 PASS, Switch `.nro` `verify_release.sh` PASS; HW `NOT TESTED` |

## Историческая причина рассинхронизации на фото (`v0.5.0-polish`)
- Фотографии с `v0.5.0-polish` / `snd=SYNTH` показывали старый билд `.nro` на SD-карте.
- В ветке `port/full-fidelity-v2` (`v2.0.0-3d-ue5`) также устранены доказанные дефекты `3761ed9`:
  1. `APP_STATE_BOOT` больше не обрезает `T_PRERENDER_OP_EN.mp4` (40.55s) через 0.8s; пропуск — `[A]/[B]/[+]`.
  2. `APP_STATE_MAIN_MENU` показывает оригинальный видеофон `CLIP_TITLE_LOOP` (`T_PRERENDER_TITLE.mp4` — дверь «Pandemonium»), логотип `BACCHUS_logo_mihon_EN.png` и оригинальные спрайты кнопок `WB_Title`.
  3. Клипы игрока `T_PLAYER_*` перенесены на отдельный foreground хромакей-слой (`vp_overlay`), чтобы не вытеснять Фамме со стойки и не обрезаться фиксированным таймером `1.45s`/`1.65s`.
  4. `bake_switch_world.py` преобразует позиции `LightComponent` в мировые координаты и сохраняет UI-текстуры до `1024px`.
  5. `audio_mixer.c` и `renderer_gles3.c` выводят полную телеметрию в оверлей диагностики по кнопке `[-]` (в обычной игре HUD чистый).

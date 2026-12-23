# Architecture — `drunken-goddess-switch` (TZ v4.1 Full Fidelity)

## 1. Selected Architecture (ADR-0001)
After empirical experiments across Track A (`autorunhq/autorun` `19945cb`), Track B (`pefile`+`capstone` -> `aarch64-none-elf-gcc` prototype), Track C (`retoc` + `CUE4Parse` + `rea-agents`), and Track D (`libnx` + GLES3 + `SDL2_mixer` + `FFmpeg 7.1`), **Track C + Track D (Native C11 Switch Runtime Fed by Complete Extracted UE5 Assets & Verified by Fedora PC Reference Observer)** is selected as the primary delivery architecture.

```text
src/
  core/              # Platform-independent types, xorshift32 RNG, CRC32, UTF-8 decoder
  gameplay/          # Deterministic game state machine calibrated against DT_PlayerLevelStatus, DA_GameLevel_01..05, DA_Drink_*, DA_SkillItemV2_*, DA_Soul_*
  input/             # Abstract actions + Joy-Con / Pro Controller / Touch mapping matching SteamInput VDF
  resources/         # Binary world loader, localization JSON/SV tables, external SD asset manifest
  world/             # 3D Pandemonium bar scene (bar_world.dscene, 79 .dmesh, world lights, camera presets Far/Near/WatchBoard/Search)
  save/              # Atomic versioned saves + .bak + CRC32 + crash recovery
  video/             # FFmpeg 7.1 H.264/IYUV dual-layer video engine + chroma-key despill (clip_director + video_player_ffmpeg)
  animation/         # Dual-layer AnimationDirector + story/round/ending cutscene sequencer
  audio/             # SDL2_mixer 48kHz stereo OGG Vorbis playback (BGM/ME/SE/Voice) + host DSP fallback
  renderer/          # OpenGL ES 3.0 (switch-mesa, shader warmup, aspect-fit 2D sprites, Liberation Serif TTF, 3D static meshes)
  ui/                # Full-fidelity UE5 UI screens (WB_Boot disclaimer, WB_Title, WB_DifficultySelect, WB_MainGame, WB_SearchMode, WB_GameMenu, WB_Setting, WB_GameOver, WB_Ending)
  platform/switch/   # libnx entrypoint, application mode, RomFS + SDMC runtime
  diagnostics/       # Non-intrusive telemetry overlay (`-` button toggle): SHA, FPS, GLES3, Audio OGG self-test, clip status
qa/
  tools/
    pc_observer.py       # Fedora 44 Proton + headless Mutter ScreenCast/RemoteDesktop + PipeWire/strace/journalctl observer
    switch_intake.py     # EXIF correction, screen quad perspective dewarp, keyframe extraction, blur/glare check, libtesseract OCR
    diff_analyzer.py     # Side-by-side, alpha overlay, heatmap, SSIM/PSNR/hist/OCR/motion/audio differential analyzer
  scenarios/             # Reproducible scenario scripts covering TZ §12 24-item matrix
tools/
  asset_pipeline/        # Offline extractor/packer (zero commercial assets committed to Git)
  research/              # Track B static recompilation prototype & UE5 structure auditors
```

## 2. Clean Separation Boundaries
- Zero proprietary `.uasset`, `.pak`, `.mp4`, `.ogg`, `.png`, or `.nro` binaries in Git.
- Gameplay logic in `src/gameplay/` compiles natively on both Fedora container host (`gcc -Wall -Wextra -Werror`) and Nintendo Switch (`aarch64-none-elf-gcc`).
- No Switch sysmodule/sys-botbase/network daemons required for testing (`Switch Evidence Intake` accepts Fyodor's standard photos, videos, and USB captures).

# Audio Catalog (`Bacchus/Audio/` — 892 OGG Tracks)

All original UE5 `.binka` streams were decoded via `vgmstream-cli` -> OGG Vorbis (`48 kHz` stereo, `libvorbis`) plus opening movie audio demuxed via `ffmpeg`. Full per-file SHA/byte ledger: [audio_catalog.csv](../reports/media/audio_catalog.csv).

## 1. Music & Stingers (`BGM/` & `ME/`)
- **Opening (`APP_STATE_BOOT`):** `BGM/opening_en.ogg` / `BGM/opening_jp.ogg` (`577,689` B, `40.55s`, `-8.5 dB`)
- **Title & Prologue (`APP_STATE_MAIN_MENU`):** `BGM/bgm010.ogg` (`1,603,299` B)
- **Dynamic Level 1 (`DA_GameLevel_01`):** `bgm020-1.ogg` (`alc>=0`), `bgm020-2.ogg` (`alc>=7`), `bgm020-4.ogg` (`alc>=14`); Search: `bgm070.ogg`
- **Dynamic Level 2 (`DA_GameLevel_02`):** `bgm030-1/2/4.ogg` (`alc>=0/14/27`); Search: `bgm080.ogg`
- **Dynamic Level 3 (`DA_GameLevel_03`):** `bgm040-1/2/4.ogg` (`alc>=0/21/41`); Search: `bgm090.ogg`
- **Dynamic Level 4 (`DA_GameLevel_04`):** `bgm050-1/2/4.ogg` (`alc>=0/27/54`); Search: `bgm100.ogg`
- **Level 5 / 99 Showdowns:** `bgm060_1/2/4.ogg`
- **Endings & Special Events:** `bgm110..210.ogg`, `ME/me001.ogg`..`me008.ogg`

## 2. Sound Effects & Voice (`SE/` & `Voice/`)
- **Battle & Tricks:** `SE/Glass_Pour*`, `SE/Glass_Put*`, `SE/Glass_Cheers*`, `SE/Glass_Break*`, `SE/Trick_IcePick.ogg`, `SE/BATTLE_TRICK_PUKEYKISS_*.ogg`, `SE/SealFemme.ogg`, `SE/LEVEL4_OVERKILL_PUKE_SE.ogg`, `SE/PlayerVomit_Toilet.ogg`, `SE/Blackout.ogg`, `SE/JustLocked.ogg`
- **UI & System Voices (`Voice/`):** Localized/voiced cues (`SYS_STARTUP_*`, `SYS_WINDOW_TITLE_*`, `SYS_SETTINGS_*`, `SYS_POSE_*`, Femme battle/ending reactions).

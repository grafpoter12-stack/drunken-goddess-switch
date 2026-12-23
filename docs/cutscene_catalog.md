# Cutscene Catalog (`Bacchus`)

| ID | Trigger State | Assets (`Movie/*.mp4` / `Textures/T_EVENT_*`) | Audio (`BGM/ME/SE`) | Skippable | Next State |
|---|---|---|---|---|---|
| `CUTSCENE_BOOT_DISCLAIMER` | Process boot (`WB_Boot`) | Localized `"Просьба от адского бара"` warning | `SE` click on confirm | Confirm/Click `[A]` | `CUTSCENE_OPENING` |
| `CUTSCENE_OPENING` | After disclaimer | `T_PRERENDER_OP_EN.mp4` / `OP_JP.mp4` + `WB_Common_SkipButton` | `BGM/opening_en.ogg` / `opening_jp.ogg` (`loops=1`) | `[A]` / `[B]` / `[+]` | `APP_STATE_MAIN_MENU` |
| `CUTSCENE_PROLOGUE` | `New Game` start (`CS_EVENT_000`) | `T_PRERENDER_OP_*` + 6-step `T_EVENT_000_020..030`, `T_KEY_I_*`, `T_SPECIALART_000` | `BGM/bgm010.ogg`, `ME/me004.ogg` | `[B]` / `[+]` | `APP_STATE_GAMEPLAY` |
| `CUTSCENE_ROUND_INTRO` | Round start (`CS_Battle_Start`) | `T_FAM_RULE_CUTIN` + `T_FAM_CHEERS` | `ME/me008.ogg` | Auto / `[A]` | `TURN_ANIM_IDLE` |
| `CUTSCENE_BAR_CORRIDOR` | Enter `BarHub` (`T_PRERENDER_CORRIDO`) | `T_PRERENDER_CORRIDO.mp4` | `BGM/bgm070..100.ogg` | `[B]` / `[+]` | `APP_STATE_BAR_HUB` |
| `CUTSCENE_TOILET_STAIRS` | Loss with `candles > 0` | `T_PRERENDER_TOILET_STAIRS.mp4` + `T_EVENT_020_001..003` (3 steps) | `SE/PlayerVomit_Toilet.ogg` | `[B]` / `[+]` | `APP_STATE_BAR_HUB` |
| `CUTSCENE_KEY_UNLOCK` | Key item gained (`DA_KeyItem_*`) | `T_FAM_DRINK_A_KEY.mp4` + `T_KEY_I_00_SilverKey`/`GoldKey` | `ME/me002.ogg` / `SE/JustLocked.ogg` | `[A]` | Next stage |
| `CUTSCENE_ENDING_STORY` | Any ending `0..10` | Per-ending multi-step MP4 + `T_EVENT_*` / `T_SPECIALART_*` + `T_ENDING_*` | Per-ending BGM (`bgm110..210` / `me006`) | `[B]` / `[+]` (Replay `[X]`) | `APP_STATE_ENDING` |

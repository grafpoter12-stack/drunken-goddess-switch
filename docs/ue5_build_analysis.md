# UE5.8 Build Analysis — `PUKEY_GODDESS_SHOT_TRICK` (`Bacchus`)

- **Engine:** Unreal Engine 5.8 (`++UE5+Release-5.8-CL-58902052`), Project: `Bacchus`, Display Title: *Drunken Goddess Reflux*, Runtime Version Banner: `Ver.1.0.2`.
- **Steam AppID:** `4150720`, BuildID `27430232`, Depot `4150721`.

## 1. Scene & Rendering Architecture Observed
Contrary to simplified assumptions ("pure 3D bar with free camera" vs "pure 2D"), UE5 exports (`LV_Sandbox_MainGame*`, `BP_MainGameDirector`, `BP_Player_Search`) + live PC capture show **hybrid composition**:
1. **Boot & Title (`Map /Game/Bacchus/Maps/Boot`):**
   - Fullscreen UI layer `WB_Boot`: first displays the localized health/alcohol warning overlay (`"Просьба от адского бара"` in RU), followed by optional language selection (first launch) and opening movie `T_PRERENDER_OP_{EN,JP,SC}.mp4` (`ElectraPlayer`) with bottom-right `WB_Common_SkipButton` (`"Пропустить"`).
   - Main Title (`WB_Title`): `WB_Common_Frame` gothic border, `Ver.1.0.2` top-left, `Erase Save` top-right, `BACCHUS_logo_mihon_EN` + 3 candles, center vertical menu (`New Game`, `Continue`, `Settings`, `Quit`) over fullscreen `T_PRERENDER_TITLE.mp4` door loop, plus bottom-left links (`Streaming Guidelines`, `Discord`, `X`, `Bug Report`, `Credits`).
2. **Main Bar Gameplay (`LV_Sandbox_MainGame` + Sublevels):**
   - **Real 3D Bar Geometry:** 79 static meshes in `LV_Sandbox_MainGame_Prop` / `LV_Sandbox_MainGame_Env` with per-phase lighting/fog sublevels (`Light_MainGame`, `Light_Search`, `Light_Event000`, `Fog_MainGame`, `Fog_Seach_Win`, `Fog_Seach_Lose`).
   - **Femme Soule at the Counter (`BP_MainGameFam`):** High-res pre-rendered `.mp4` plates (`T_FAM_*`) driven by `CT_MovieSource_Fam_V3` ChooserTable integrated into the 3D bar camera framing (`EBCS_MainGameCameraMode`: `Far`, `Near`, `WatchBoard`, `BeforeStart`), with camera transitions rather than arbitrary free-fly camera outside Search Mode!
   - **Search Mode (`BP_Player_Search`, `LV_Sandbox_MainGame_InteractObject`):** Controlled 1st-person bar/restroom/backroom exploration with fixed/interactive hotspots (`EBCS_SearchModeInteractPointID`: `BarEntrance`, `BackRoomDoor`, `Gramophone`, `BookPile`, `WallMirror`, `PaintingRight`, `PaintingLeft`, `Armor`, `CounterShelf`, `FamWallet`, `ToiletMirror`, `Stool`, `DoorToToilet`, `DoorToBar`, `ToiletPainting`, `KeyItemSpot00/01`).
   - **Card / Trick & Drink Subsystems:** Driven by `DA_MainGameRule`, `DT_PlayerLevelStatus` (`Lv 1..20`), `DA_GameLevel_01..05`, `DA_Drink_0010..0120`, `DA_SkillItemV2_0001..0101`, `DA_FamSkillItem_*`, `DA_Soul_*` (Unique + Common + Special), and `EventScript/**/*.json` (`ChobiScript`).

## 2. Subsystems Requiring Direct Switch Port Calibration
Audit against `src/` before v4.1 reveals critical discrepancies proven from UE5 JSONs:
1. **Numerical Scale Mismatch:** Original uses **compact integer alcohol scale** (`Player Lv1 AlcoholMax=15..Lv20 AlcoholMax=34`, `HandLimit=2..7`, `TrickCount=0..2`, `LP=0..3` in `DT_PlayerLevelStatus.json`; Femme `Lv1=6/12/18`, `Lv2=36/42/48`, `Lv3=66/72/78`, `Lv4=108/138/168`, `Lv5` Endless `6..` in `DA_GameLevel_01..05.json`), with drinks `Alcohol = 1, 5, -3, ...` (`DA_Drink_0010..0120`), whereas existing Switch `game_state.c` still used old `100..160` scale & generic `0/12/25/40/60/80` ABV!
2. **Difficulty Selection (`Normal` / `Hard`):** Original has `WB_DifficultySelect` + `HardModifiers` (`FamAlcoholMaxMultiplier=1.5`, harder XP curve in `DT_PlayerLevelStatus`).
3. **Boot Disclaimer & Authentic Title Layout:** Original starts with the "Hell's Bar Request" warning (`WB_Boot`), has ornate outer `WB_Common_Frame` on menus, `Ver` badge top-left, magenta pill button styling, and Search Mode hotspots (`Gramophone`, `Armor`, `FamWallet`, etc.) missing in Switch `BarHub`.
4. **Full Localization Tables (`DA_LocalizeTextData_*`):** 17 complete JSON tables extracted in UE5 (RU/EN/JA/etc.), currently only partially mapped in Switch `resources/`.

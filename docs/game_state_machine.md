# Game State Machine — *Drunken Goddess Reflux* (`Bacchus`)

Verified against UE5 `GA_MainGameState_*` GameplayAbilities, `WB_*` UI widgets, `EventScript/**/*.json`, and Fedora Proton live runs (`pc_observer.py`).

## 1. Top-Level Application Flow (`Map: Boot` -> `LV_Sandbox_MainGame`)
1. **`APP_STATE_BOOT` (`WB_Boot`):**
   - Step 1: Displays localized alcohol/content warning (`"Просьба от адского бара"` / `"A Request from Hell's Bar"`); advances on Confirm/Click.
   - Step 2 (first launch / toggle): Optional Language select (`WB_LanguageSelect`, 15 UE5 languages).
   - Step 3: Plays `T_PRERENDER_OP_{EN,JP,SC}.mp4` + audio with bottom-right `WB_Common_SkipButton` (`"Пропустить"` / `"Skip"`).
2. **`APP_STATE_MAIN_MENU` (`WB_Title`):**
   - Renders `WB_Common_Frame` gothic border, `Ver.1.0.2` top-left, `Delete Save` top-right, `DRUNKEN GODDESS REFLUX` logo + 3 candles, 4 centered options (`New Game`, `Continue`, `Settings`, `Quit Game`; + `99 Showdowns in Hell` once unlocked), and 5 bottom-left info/credits links (`Streaming Guidelines`, `Discord`, `X`, `Bug Report`, `CREDITS`) over looping `T_PRERENDER_TITLE.mp4`.
3. **`Difficulty Select` (`WB_DifficultySelect`, unlocked):**
   - Selects `Normal` or `Hard` (`HardModifiers`: `FamAlcoholMaxMultiplier=1.5`, stricter XP curve, aggressive Femme combo weights).
4. **Prologue (`CUTSCENE_PROLOGUE`, `CS_EVENT_000`):**
   - Plays 6-step narrative sequence on `New Game` before Round 1 begins.
5. **Battle Loop (`GA_MainGameState_*`):**
   - `Start` (`Init Drink Deck`, `Init UI`) -> `PlayDrinkToBoard` (Bottle Shelf Deck `3` bottles shown on hanging chains with spotlight + `[Change]` / `[Lock In]` + Challenge Bonus!) -> `1stCheers` (`T_FAM_CHEERS` / `T_FAM_RULE_CUTIN`) -> `ShuffleDrinksOnBoard` -> Turn loop:
     - `DrawCard` / `CustomDeck` (draw from unlocked pool `DA_SkillItemV2_0001..0010` up to `HandLimit`)
     - `SelectTrickCard` (use Drunken Deception cards if `player_intox >= RequiredAlcohol`, up to `TrickCount` / card rules)
     - `SelectGlassPlayer` -> `Drink` -> `UpdateDrunkEffect` -> `BustPlayer` / `ReduceAlcohol` / hand over to `SelectGlassBartender` (`Femme`)
     - `SelectGlassBartender` -> `SuggestChangeRules` / `Femme` drinks -> `BustBartender` / `BustBoth`
6. **Resolution (`WB_GameOver`) & Search Hub (`BP_Player_Search` / `LV_Sandbox_MainGame_InteractObject`):**
   - Win: XP award (`DT_PlayerLevelStatus`), Challenge/Overkill Coins, return to Bar Search Hub or advance Level (`DA_GameLevel_01..05`), reveal Silver/Golden Key cutscenes.
   - Loss with `LP > 0` candles: Decrement 1 candle, `TOILET_STAIRS` cutscene, enter Search Hub (Restroom & Bar).
   - Loss with `LP == 0` candles: Trigger Ending (`PERDITION` / `END_000`).
7. **Search Mode (`19 EBCS_SearchModeInteractPointID` hotspots):**
   - Navigate between Bar, Restroom (`DoorToToilet` / `DoorToBar`), and Back Room (`BackRoomDoor`); inspect paintings (`PaintingLeft`, `PaintingRight`, `ToiletPainting`), Gramophone (`BGM` switcher), BookPile, Mirrors, Armor, CounterShelf, Stool, FamWallet, KeyItemSpots; buy/absorb Souls; enter Femme Room (`Ending` branching).
8. **Endings (`APP_STATE_ENDING`, `WB_Ending`, `END_000..END_100`):**
   - Plays ending video + event comic panels + aspect-fitted `T_ENDING_000..100` illustration + localized title & voice caption (`DA_LocalizeTextData_EndingCall`), marks `unlocked_endings_mask`, unlocks `99 Showdowns` after `PARADISE LOST`.
9. **Pause (`WB_GameMenu`) & Settings (`WB_Setting`):**
   - Opened via `[+] / Menu / Esc` when not blocked (`EBCS_GameMenuBlockReason`); exposes TrickList (`WB_TrickList`), Souls list, Settings (3 tabs: Basic / Sound / Language), Return to Title, Quit.

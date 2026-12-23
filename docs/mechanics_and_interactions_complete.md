# Complete Mechanics & Interactions Specification — *Drunken Goddess Reflux* (`Bacchus`)

> **Source Basis & Verification Policy:** Every symbol, ID, table entry, condition, and number in this document was directly extracted and verified from the UE5.8 (`Bacchus`) JSON exports under `private_assets/ue5_export/json/Bacchus/` (`Gameplay/`, `EventScript/`, `Art/UI/`, `Text/`, `Maps/`) and cross-referenced with existing `docs/`. Where runtime arithmetic lives inside compiled C++ classes (`BCS_MainGameDirector`, `BCS_MainGameStateAbility_*`, `BCS_FamSkillAbility_*`) rather than JSON data assets, this document states only the exported Blueprint/DataAsset properties and localization strings without inventing unexported formulas.
>
> **Live Screenshot Status:** Verified against live PC (Proton) playthrough captures (`play_01_boot.png` through `play_27_post_bad_ending.png`) in `/tmp/dgs_play/` — see **Section 8**.

---

## 1. Application Flow, Difficulty & Controls

### 1.1 Top-Level Application Flow (`Maps/Boot` → `LV_Sandbox_MainGame`)
1. **Boot & Alcohol Disclaimer (`WB_Boot`):**
   - Displays localized warning (`DA_LocalizeTextData_UI`: `SYS_ATTENTION_010` `"A Request from Hell's Bar"` / `"Просьба от адского бара"` and `SYS_ATTENTION_020`).
   - First-launch/language prompt via `WB_LanguageSelect` (15 languages in `Languages[1]`: `ja`, `en`, `zh-hans`, `zh-hant`, `ko`, `fr`, `de`, `pl`, `ru`, `pt-br`, `es`, `es-419`, `it`, `tr`, `th`).
   - Opening movie `T_PRERENDER_OP_{EN,JP,SC}` with `WB_Common_SkipButton` (`SYS_05BTN_EVT_000`: `"Skip"` / `"Пропустить"`).
2. **Title Screen (`WB_Title`):**
   - Version (`SYS_VERSION_000`: `Ver.1.0.2`), Copyright (`SYS_COPYRIGHT`: `©Alliance Arts Inc.`), `Delete Save Data` (`SYS_05BTN_TTL_070`), `New Game` (`SYS_05BTN_TTL_000`), `Continue` (`SYS_05BTN_TTL_010`), `99 Showdowns in Hell` (`SYS_05BTN_TTL_005`, with `ChallengeNewBadge`), `Settings` (`SYS_05BTN_TTL_020`), `Quit Game` (`SYS_05BTN_TTL_030`), plus `Discord`, `X (Twitter)`, `Report a Bug`, `CREDITS`, `Merch`, `streaming guidelines`.
   - `New Game` overwrite prompt (`SYS_05BTN_TTL_080`): `"Overwrite your save data? (Your LEVEL and coins will carry over.)"`
3. **Difficulty Select (`WB_DifficultySelect` / `WB_DifficultyCard`):**
   - **`Straight` (`Normal`)** — `SYS_SELECT_DIFFICULTY_01_TITLE` (`[Straight]` / `【В чистом виде】`): `"Straightforward difficulty. Recommended for humans who want to savor Hell's liquor."`
   - **`Strong` (`Hard`)** — `SYS_SELECT_DIFFICULTY_02_TITLE` (`[Strong]` / `【Покрепче】`): `"A stronger dose of difficulty. Recommended for humans who want to puke their guts out on Hell's liquor."`
   - **`HardModifiers` (`DA_MainGameRule.json`):**
     - `FamAlcoholMaxMultiplier`: **`1.5`** (multiplies Femme's `FamAlcoholMax` cap by 1.5x).
     - `FamSkillsIgnoringFamAlcoholCondition`: **`[DA_FamSkillItem_0006]`** (*Astaquila* ignores its `RequiredFamAlcoholPercent = 50` gate on Hard).
     - `FamSkillComboWeightMultipliers`: **`DA_FamSkillItem_0006` (`Astaquila`) Multiplier = `2.0`**.
     - Stricter `XPToThisLevelHard` curve in `DT_PlayerLevelStatus` (see Section 2.1).
4. **Pause / Game Menu (`WB_GameMenu`) & Settings (`WB_Setting`):**
   - Blocked during specific states (`bBlocksGameMenu: true` on `GA_MainGameState_Cheer` and `GA_MainGameState_DrawCard`).
   - Displays current `GameLevelRoundText` (`LEVEL1 Round 1`), `CoinText`, `AlcoholMaxValueText` + `(+bonus)`, `HandLimitValueText` + `(+bonus)`, `TrickList` (`WB_TrickList` / `WB_TrickList_Card` / `WB_TrickList_RankPanel`), acquired `Souls` (`WB_GameMenu_SoulButton`), `Settings`, `Title Screen` (`SYS_05BTN_MNU_040`: current round will not be saved), `Quit Game` (`CS_Menu_Exit`).
   - `WB_Setting` has 3 tabs (`SYS_05BTN_SET_010..012`):
     1. **General Settings:** Graphics Quality (`LOW`/`MEDIUM`/`HIGH`), Display Settings (`WINDOWED`/`FULLSCREEN`/`BORDERLESS`), Resolution, Frame Rate (`30FPS`/`60FPS`/`V-Sync`), Text Speed (`Slow`/`Normal`/`Fast`/`MAX`), Camera Sensitivity, Invert Camera (`On`/`Off`), Special Effects, Exploration FOV, Movement Speed, Keyboard preset (`QWERTY`/`COLEMAK`/`DVORAK`/`AZERTY`).
     2. **Sound Settings:** Master Volume, Music, Sound Effects, Voice.
     3. **Language Settings:** 15 languages (`SYS_05BTN_LNG_000..140`).

### 1.2 Input Bindings & Controls (`Gameplay/Input/` & `BP_PlayerController_MainGame`)
Verified from `DA_SteamInputMappings_Player.json`, `IMC_Common.json`, `IMC_MainGame.json`, `IMC_Menu.json`, `IMC_SettingMenu.json`, `IMC_Debug.json`, `BP_Player_Search.json`, and `BP_PlayerController_MainGame.json`:

- **Steam Input Action Sets (`DA_SteamInputMappings_Player`):**
  - `GameControls`: `Up/Down/Left/Right` (`D-Pad`), `Interact` (`Gamepad_FaceButton_Bottom` / A), `Back` (`Gamepad_FaceButton_Right` / B), `Menu` (`Gamepad_Special_Right` / Start/`+`), `TabLeft/TabRight` (`L`/`R`), `Move` (`Left Stick`, DeadZone `0.05`), `Camera` (`Right Stick`, DeadZone `0.05`, `bInvertY: true`).
  - `SearchControls`: `Search_Up/Down/Left/Right` (`D-Pad`), `Search_Interact` (`Gamepad_FaceButton_Bottom`), `Search_Back` (`Gamepad_FaceButton_Right`), `Search_Menu` (`Gamepad_Special_Right`), `Search_TabLeft/TabRight` (`L`/`R`), `Search_Camera` (`Right Stick`, DeadZone `0.05`, `bInvertY: true`).
- **Keyboard / Mouse / Gamepad (`IMC_*` & `BP_PlayerController_MainGame`):**
  - **`IMC_Common`:** `IA_Common_Next` (`LeftMouseButton`, `Enter`, `SpaceBar`, `Gamepad_FaceButton_Bottom`), `IA_Select_Up/Down/Left/Right` (`WASD`, `Arrow Keys`, `DPad`, `LeftStick`), `IA_MouseMove` (`Mouse2D`).
  - **`IMC_MainGame`:** `IA_Interact` (`Gamepad_FaceButton_Bottom`, `SpaceBar`, `Enter`), `IA_Look` (`Mouse2D`, `Gamepad_Right2D`), `IA_LookGamepad` (`Gamepad_Right2D`, smoothed).
  - **`IMC_Menu`:** `IA_MenuUp/Down/Left/Right` (`WASD`, `DPad`), `IA_MenuSelect` (`Enter`, `SpaceBar`, `Gamepad_FaceButton_Bottom`), `IA_MenuReturn` (`Escape`, `Tab`, `Gamepad_FaceButton_Right`), `IA_MenuNext/Previous` (`E`/`Q`, `R`/`L` shoulders).
  - **`IMC_SettingMenu`:** `IA_OpenSettingMenu` (`Escape`, `Gamepad_Special_Right`, `O`, `bTriggerWhenPaused: true`).
  - **`BP_PlayerController_MainGame` Direct Key Events:** `One` (`1`), `Two` (`2`), `Three` (`3`), `Four` (`4`), `O`.
  - **`IMC_Debug`:** `IA_ToggleDebugMenu_Trigger` (`Enter`) + `IA_ToggleDebugMenu_Hold` (`LeftShift`, `RightShift`).
  - **Search Mode (`BP_Player_Search`):** `IA_Interact`, `IA_Move`, `IA_Look`; `CharMoveComp.MaxWalkSpeed = 105.0`, `bApplyGravityWhileJumping = false`, `bUseControllerDesiredRotation = true`.

---

## 2. Full State Machine & Battle Turn Loop

### 2.1 Player Progression (`DT_PlayerLevelStatus.json`) & Init Constants
- `DA_MainGameRule.InitialAlcoholMax = 14`; `Data_Initialize_Player.AlcoholMax = 13`; `Data_Initialize_Fam.AlcoholMax = 13`, `LevelUpThreshold = 4`, `LevelUpThresholdOffset = {Min: 1, Max: 2}` (`BP_BT0000.DrinkerStatus`: `AlcoholMax = 15`, `LevelUpThreshold = 5`, `LevelUpThresholdOffset = {Max: 2}`).
- **Player Level Table (`DT_PlayerLevelStatus.json`, Rows `1..20`):**

| Lv | XP Req (Normal) | XP Req (Hard) | `AlcoholMax` | `TrickCount` | `HandLimit` | `LP` (Candles) | `SoulCapacity` | `SoulVariety` |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | 0 | 0 | 15 | 0 | 2 | 0 | 3 | 7 |
| 2 | 30 | 33 | 16 | 0 | 3 | 0 | 3 | 7 |
| 3 | 33 | 38 | 17 | 0 | 3 | 1 | 3 | 7 |
| 4 | 37 | 44 | 18 | 0 | 3 | 1 | 3 | 7 |
| 5 | 41 | 50 | 19 | 0 | 3 | 1 | 4 | 7 |
| 6 | 45 | 57 | 20 | 1 | 4 | 2 | 4 | 7 |
| 7 | 50 | 64 | 21 | 1 | 4 | 2 | 4 | 7 |
| 8 | 54 | 71 | 22 | 1 | 4 | 2 | 4 | 10 |
| 9 | 59 | 79 | 23 | 1 | 4 | 2 | 4 | 10 |
| 10 | 64 | 87 | 24 | 1 | 4 | 3 | 5 | 10 |
| 11 | 69 | 96 | 25 | 1 | 5 | 3 | 5 | 10 |
| 12 | 75 | 105 | 26 | 1 | 5 | 3 | 5 | 10 |
| 13 | 80 | 114 | 27 | 1 | 5 | 3 | 5 | 10 |
| 14 | 86 | 124 | 28 | 1 | 5 | 3 | 5 | 10 |
| 15 | 92 | 134 | 29 | 2 | 5 | 3 | 6 | 13 |
| 16 | 98 | 145 | 30 | 2 | 6 | 3 | 6 | 13 |
| 17 | 105 | 156 | 31 | 2 | 6 | 3 | 6 | 13 |
| 18 | 111 | 167 | 32 | 2 | 6 | 3 | 6 | 13 |
| 19 | 118 | 179 | 33 | 2 | 6 | 3 | 6 | 13 |
| 20 | 125 | 191 | 34 | 2 | 7 | 3 | 7 | 13 |

- Note on `TrickCount` / Starting Hand (`DA_LocalizeTextData_UI` `SYS_05BTN_MNU_022`: `"Starting Hand Size"`, `WB_DifficultySelect.Text_InitialHandCount`): `TrickCount` scales `0` (Lv 1–5) → `1` (Lv 6–14) → `2` (Lv 15–20); `HandLimit` scales `2..7` (and `Silver Soul` / `Golden Soul` each grant `HandLimitBonus: +1`).
- **XP Source (`HELP_060_TEXT`):** `"The 'Intoxication' you build up from drinking is your experience! The more you drink, the higher your LEVEL climbs!"` (`WB_GameOver` / `WB_GameOver_Gauge` updates level & status ups on resolution).

### 2.2 `GA_MainGameState_*` State Machine & Turn Loop
All `NextStateAbilityClass`, `ActivationOwnedTags`, and flags observed in `Gameplay/MainGame/State/GA_MainGameState_*.json`:

```mermaid
stateDiagram-v2
    [*] --> Start : CS_Battle_Start (Search bonuses + Level intro)
    Start --> PlayDrinkToBoard : NextStateAbilityClass
    PlayDrinkToBoard --> ShuffleDrinksOnBoard : Lock In (Играть) / Reroll (Замена)
    ShuffleDrinksOnBoard --> SelectTrickCard : Glasses placed & shuffled
    SelectTrickCard --> SelectGlassPlayer : Pick a Shot (Сыграть) / bForceMoveToSelectGlass card
    SelectGlassPlayer --> SelectGlassBartender : Player picks glass (simultaneous/turn flow)
    SelectGlassBartender --> SelectedGlassBoth : Femme picks glass (GA_Fam_SelectGlass)
    SelectedGlassBoth --> Cheer : Both glasses chosen -> 1stCheers / Cheer
    Cheer --> DrawCard : Scoreboard & Intox updated (no bust)
    Cheer --> BustBartender : Femme >= FamMax -> CS_Battle_Win
    Cheer --> BustPlayer : Player >= PlayerMax -> CS_Battle_Lose / GameOver
    Cheer --> BustBoth : Both bust -> CS_Battle_Draw -> RestartMainGame
    DrawCard --> SuggestChangeRules : Draw cards from consumed drinks (bEndsFamSkillOnBegin=true)
    SuggestChangeRules --> PlayDrinkToBoard : Every 3 drinks / Triple -> Accept or Change rule
    BustPlayer --> GameOver : LP (Candles) == 0 -> END_000 Perdition
    BustPlayer --> SearchModeLose : LP > 0 -> LS_PukePlayer -> Restroom
    BustBartender --> SearchModeWin : CS_Battle_Win -> Bar Search Hub
```

Exact exported state asset details:
1. **`GA_MainGameState_Start`** (`ゲーム開始`): Runs `CS_Battle_Start` (`ApplyBattleStartBonus`, `ShowBoard`, level-advance events `EVENT_040_01` / `070_01` / `220_01` / `CHALLENGE_000_00`). `NextState = PlayDrinkToBoard`.
2. **`GA_MainGameState_PlayDrinkToBoard`** (`酒デッキを選択`, tag `Bacchus.MainGame.State.PlayDrinkToBoard`):
   - **Bottle Deck Generation (`DA_MainGameRule.DrinkDeckPatterns`):** Draws 3 bottles per shelf using pattern weights:
     - `1 Strong + 2 Weak`: weight **45**
     - `2 Strong + 1 Weak`: weight **45**
     - `0 Strong + 3 Weak`: weight **5**
     - `3 Strong + 0 Weak`: weight **5**
   - *(Legacy/alternate template assets `DA_DeckTemplate00..03` also exist for 6-bottle decks: `3S+3W` rate 60, `4S+2W` rate 40, `5S+1W`, `6S`.)*
   - **Drink Transform Rules (`DA_MainGameRule.DrinkTransformRules`):** `DA_Drink_0010` (`Hellmouth`) → `DA_Drink_0030` (`Water`) at Rate `30` (`bRequireTargetUnlocked: true`), and `DA_Drink_0010` → `DA_Drink_0040` (`Hellspirytus`) at Rate `100` (`bRequireTargetUnlocked: true`), plus active Femme Skill overrides (`AdditionalTransformRules`, `TemporarilyDrawableDrinks`, `AllowedAlcohols`).
   - **Challenge Bonus (`WB_MainGame_DrinkDeckBonus` & `DA_LocalizeTextData_UI`):**
     - Heading: `SYS_05BTN_ING_010` (`Challenge Bonus` / `Бонус за челлендж`)
     - Three component fields (`TextBlock_Basic` = `SYS_05BTN_ING_011` `Base Score`, `TextBlock_SameAlcohol` = `SYS_05BTN_ING_012` `Type Bonus`, `TextBlock_Special` = `SYS_05BTN_ING_013` `House Special`) summing to `TextBlock_CoinBonus` (default preview `+28`). Exact C++ bonus arithmetic is inside compiled `BCS_MainGameStateAbility_PlayDrinkToBoard` / `WB_MainGame_DrinkDeckBonus` bindings; each `DA_Drink_*` exports an integer `TP` (`1`, `2`, or `3`; omitted on `0080`) used for shelf/progress scoring.
   - **Reroll (`Change` / `Замена` `SYS_05BTN_ING_000`) & Confirm (`Lock In` / `Играть` `SYS_05BTN_ING_001`):**
     - Default `RerollCost = 10` on `GA_MainGameState_PlayDrinkToBoard` (and `GA_MainGameState_CustomDeck`).
     - Overridden per level by `RerollCostBase` (`Lv1`: 0/10 default, `Lv2`: **20**, `Lv3`: **30**, `Lv4`: **40**, `Lv5`: **50** for rounds 1–10 and `RerollCostBaseOverride = 60` for rounds 11–99).
     - Free rerolls granted by `Intolerant Soul` (`FreeChangeCountBonus: 1` for next round) and `Cursed Soul I/II/III` (`FreeChangeCountBonus: 1` each passive).
   - `NextState = ShuffleDrinksOnBoard`.
3. **`GA_MainGameState_ShuffleDrinksOnBoard`** (`酒をシャッフル`): Pours the 3 bottles into 3 glasses (`BP_Glass`: `PF_GLASS_A_TYPEA_START/LOOP`, blue `Minus Color` when negative ABV like Water) and shuffles them on the board. `NextState = SelectTrickCard`.
4. **`GA_MainGameState_SelectTrickCard`** (`トリックカード選択`, `StatusCheckPhase = 1`, tag `Bacchus.MainGame.State.SelectTrickCard`):
   - Player may inspect Status (`WB_MainGame_StatusCheckButton`: `View Status`) or Hand (`WB_MainGame_HandCheckButton`: `View Hand`), or play Drunken Deception cards from hand if `PlayerIntox >= RankRequiredAlcohol[rank]` (or `RankRequiredAlcoholMode == 1` for `Pukey Kiss` — see Section 3.2) and not blocked by active Femme rules (`Brain Fog +20`, `Limit`, `Prohibition`, `Trick Tax 100 coins`).
   - Clicking `Pick a Shot` (`SYS_05BTN_ING_030` `Сыграть`) or playing a card with `bForceMoveToSelectGlass: true` (`Double-Fist`, `Bell of Confusion`, `Breakthrough`, `Pukey Kiss`) advances to `SelectGlassPlayer`.
   - Using `Cool Off` (`DA_SkillItemV2_0003`) `3` times (`DA_MainGameRule.SelfDestructUseCount = 3`) before glass selection triggers `CS_EVENT_END06_00` (**END_050 `SELF-POLLUTION`**).
5. **`GA_MainGameState_SelectGlassPlayer`** (`グラス選択 PL`, `StatusCheckPhase = 2`, tags `PlayerSelectGlass`, `Camera.Mode.Near`):
   - `WB_MainGame_SelectGlassGuide` displays `SYS_BATTLE_GRASSCHOSEN` (`"Choose"` / `"Выбирай"`).
   - Note: `BP_Board.StatusCheckOffset = {X: -65.0, Y: 0, Z: 0}`; `WB_MainGame_Rope` triggers Status/Hand check pull.
6. **`GA_MainGameState_SelectGlassBartender`** (`グラス選択 BT`, tag `Camera.Mode.Near`):
   - Femme picks her glass via `GA_Fam_SelectGlass` (`DA_Fam_SelectGrassAlgorithm`). Note: `DA_LocalizeTextData_Battle` (`BATTLE_BOTTLE_PHASE020_*`) & `SelectedGlassBoth` confirm both player and Femme select from the 3 glasses before resolving simultaneously.
7. **`GA_MainGameState_SelectedGlassBoth`** (`両グラス選択後`, tag `Camera.Mode.Near`) & **`GA_MainGameState_Cheer`** (`乾杯`, `bBlocksGameMenu = true`):
   - Simultaneous toast (`CS_Battle_Cheers`), reveal & drink (`WB_MainGame_DrinkResult`), `BP_Board` liquid/eye/score count-up, `GA_MainGame_UpdateDrunkEffect` (`BP_DrunkEffectPostProcess` levels `0..4`), and `BP_DrinkResultEffect_*`.
   - **Bust Resolution:**
     - Femme `Intox >= FamAlcoholMax` only → **`GA_MainGameState_BustBartender`** (`AchievementStatOnActivate = FAM_WIN`) → `CS_Battle_Win`. (Unless `Last Call` `DA_FamSkillItem_0014` is active: requires Overkill `+10`, else resets Femme to `Max - 6`). **Overkill** (`SYS_05BTN_ING_070`) triggers `TiltBoard` + `WB_OverkillBonus` + `DA_FamAnim_Puke_03/05`!
     - Player `Intox >= PlayerAlcoholMax` only → **`GA_MainGameState_BustPlayer`** (`AchievementStatOnActivate = FAM_LOSE`): if `LP > 0` candles, `CS_Battle_Lose` decrements 1 candle and enters Restroom Search Mode (`Lose`); if `LP == 0`, **`GA_MainGameState_GameOver`** → `CS_Battle_GameOver` (**END_000 `PERDITION`**).
     - Both bust simultaneously → **`GA_MainGameState_BustBoth`** → `CS_Battle_Draw` → `AddCoinBattleWin` → `RestartMainGame`.
   - **Special State:** **`GA_MainGameState_CoinFlip`** (`コインフリップ`, tag `Bacchus.MainGame.State.CoinFlip`, `WB_CoinFlip` / `WB_CoinFlipResult`) is used for coin-flip card effects (`Heaven or Hell` `DA_SkillItemV2_0008` and coin-flip skill effects).
   - **Legacy / Auxiliary States:** `GA_MainGameState_1stCheers`, `GA_MainGameState_CustomDeck`, `GA_MainGameState_ChoiseSkillItem`, `GA_MainGameState_ReduceAlcohol` exist in `Gameplay/MainGame/State/`.
8. **`GA_MainGameState_DrawCard`** (`ドローカード`, `bBlocksGameMenu = true`, `bEndsFamSkillOnBegin = true`, `NextState = SuggestChangeRules`):
   - **When you draw cards:** After both sides drink (`SelectedGlassBoth` → `DrawCard`), you draw Drunken Deception cards based on the drinks consumed (`DA_Drink_*.AdditionalSkills`: 70% `Check`, 20% `Double-Fist`, 10% `Cool Off`, plus `AdditionalSpecialSkill` if a House Special drink was consumed!).
   - If hand size exceeds `HandLimit`, `WB_MainGame_BeforeStart_V2` prompts `DiscardMessage` (`SYS_05BTN_ING_080`: `"Hand Size Limit Exceeded"` / `SYS_05BTN_ING_081`: `"Discard"`).
   - Note `bEndsFamSkillOnBegin = true`: active turn-based Femme tricks end when `DrawCard` begins.
9. **`GA_MainGameState_SuggestChangeRules`** (`Fam ルール提案`, tag `SuggestChangeRules`, `NextState = PlayDrinkToBoard`):
   - **Every-3-Drinks Femme Trick Trigger (`HELP_040_TEXT`):** `"Femme changes the rules every 3 glasses she drinks. Check the effect, and if you don't like it, spend coins to change it!"` (`Double` doubles progress toward triggering Femme's Deception; `Triple` forces Femme's Deception to trigger next turn).
   - Player sees `WB_MainGame_SuggestFamRule` with `Accept` (`SYS_05BTN_ING_051`) or `Change` (`SYS_05BTN_ING_050`, costs `ChangeCost` coins defined per skill/combo in `DA_GameLevel_01..05`).
   - Cut-in animation comes from `DA_FamTrickCutIn` (`Bottle`, `Rule`, `Card`, and combo pairs `BottleBottle`, `BottleRule`, `BottleCard`, `RuleRule`, `RuleCard`, `CardCard`, etc.).

---

## 3. Complete Item, Card, Skill & Soul Tables

### 3.1 All 12 Drinks (`DA_Drink_0010..0120`)
All 12 drinks export `AdditionalSkills`: `70% Check (0001)`, `20% Double-Fist (0002)`, `10% Cool Off (0003)` on normal draw, plus `AdditionalSpecialSkill` when `bIsSpecial: true`:

| ID | Asset | Name (EN / RU) | `Alcohol` | `TP` | Flags & Unlock Condition | `AdditionalSpecialSkill` |
|---:|---|---|---:|---:|---|---|
| `10` | `DA_Drink_0010` | **Hellmouth** / Хеллмот | `+1` | `1` | `InitialUnlockedDrinks` (`DA_MainGameRule`) | — |
| `20` | `DA_Drink_0020` | **Hellquila** / Хеллтекила | `+5` | `1` | `InitialUnlockedDrinks` (`DA_MainGameRule`) | — |
| `30` | `DA_Drink_0030` | **Water** / Вода | `-3` | `1` | `bDrawOnlyByTransform`, `bIgnorePerGlassAlcoholEffects`; via `Water Chaser`, `Armageddon`, `Heaven or Hell`, or `DrinkTransformRules` (Rate 30 from `0010` if unlocked) | — |
| `40` | `DA_Drink_0040` | **Hellspirytus** / Хеллспиритус | `+9` | `2` | `bDrawOnlyByTransform`; via `Hellspirytus` rule, `Armageddon`, `Sudden Death`, `Heaven or Hell`, or `DrinkTransformRules` (Rate 100 from `0010` if unlocked) | — |
| `50` | `DA_Drink_0050` | **Lucifabsinthe** / Люцифабсент | `+1` | `2` | `bIsSpecial`; Unlocked by **Prideful Soul I** (`DA_Soul_Unique_Pride01`) | `DA_SkillItemV2_0008` (*Heaven or Hell*) |
| `60` | `DA_Drink_0060` | **Belphemead** / Бельфемёд | `+1` | `2` | `bIsSpecial`; Unlocked by **Slothful Soul I** (`DA_Soul_Unique_Sloth01`) | `DA_SkillItemV2_0005` (*Bell of Confusion*) |
| `70` | `DA_Drink_0070` | **Asmoretto** / Асморетто | `+1` | `3` | `bIsSpecial`; Unlocked by **Lustful Soul I** (`DA_Soul_Unique_Lust01`, requires `LustSoul` tip) | `DA_SkillItemV2_0009` (*Pukey Kiss*) |
| `80` | `DA_Drink_0080` | **Satavodka** / Сатаводка | `+5` | `—` | `bIsSpecial` (`TP` property omitted/0); Unlocked by **Wrathful Soul I** (`DA_Soul_Unique_Wrath01`) | `DA_SkillItemV2_0006` (*Breakthrough*) |
| `90` | `DA_Drink_0090` | **Mammotreau** / Мамонтро | `+5` | `2` | `bIsSpecial`; Unlocked by **Greedy Soul I** (`DA_Soul_Unique_Greed01`) | `DA_SkillItemV2_0004` (*Demon's Blessing*) |
| `100` | `DA_Drink_0100` | **Leviavit** / Левиавит | `+5` | `3` | `bIsSpecial`; Unlocked by **Envious Soul I** (`DA_Soul_Unique_Envy01`, requires `4` unlocked specials) | `DA_SkillItemV2_0010` (*Resetting Shot*) |
| `110` | `DA_Drink_0110` | **Beelzebourbon** / Вельзебурбон | `+5` | `3` | `bIsSpecial`; Unlocked by **Gluttonous Soul I** (`DA_Soul_Unique_Gluttony01`) | `DA_SkillItemV2_0007` (*Doping*) |
| `120` | `DA_Drink_0120` | **Astaquila** / Астакила | `1` (override) | `3` | `bIsSpecial`, `bDrawOnlyByTransform`, `bAlcoholFollowsBartender` (ABV = Femme's halved intox); Unlocked on first grant of **Goddess Fragment** (`DA_KeyItem_GoddessFragment`), transforms from `Hellquila` (`0020`) via Femme Skill `Astaquila` | — |

### 3.2 All 10 Player Drunken Deception Cards + Buff/Debuff Cards (`DA_SkillItemV2_*`)
*(Note: legacy prototype items `DA_SkillItem_0006..0008` have `bIsEnabled: false`.)*

| ID | Name (EN / RU) | Pool / Draw | `RankRequiredAlcohol` `[R0,R1,R2,R3]` | Flags | Rank 0..3 Exact Effects (`RankDataMap`) |
|---:|---|---|---|---|---|
| `0001` | **Check** / Проверка | Base (`Weight=70`) | `[1, 13, 25, 37]` | `bRequiresUnopenedGlass: true` | Inspect 1 unopened glass (`BP_SkillEffect_SelectGlass_CheckGlassAlcohol`). `RandomAdditionlalChance`: R0 `0%`, R1 **`30%`**, R2 **`60%`**, R3 **`90%`** to check another random glass. |
| `0002` | **Double-Fist** / Две руки | Base (`Weight=20`, `HandCountDrawDecay=0.7`) | `[2, 14, 26, 38]` | `bForceMoveToSelectGlass: true` | Choose 2 glasses (`SelectGlassTwice`), immediately starts glass selection. `ReduceAlcoholResultRandom` (`AlcoholMultiplier=0.5`): R0 `0%`, R1 **`10%`**, R2 **`25%`**, R3 **`50%`** chance to halve gain. |
| `0003` | **Cool Off** / Охлаждение | Base (`Weight=10`, `HandCountDrawDecay=0.7`) | `[2, 14, 26, 38]` | `SelfDestructTrick` (3x → `END_050`) | `AddAlcoholToPlayer` + `AddAlcoholMax`: R0 **`-8` / `-3`**, R1 **`-8` / `-2`**, R2 **`-8` / `-1`**, R3 **`-10` / `-1`**. |
| `0004` | **Demon's Blessing** / Благословение демона | Special (`Mammotreau`) | `[10, 22, 34, 46]` | `bIsSpecial: true` | Multiply 1 chosen glass ABV (`SelectGlass_MultiplyAlcohol`): R0 **`2x`**, R1 **`3x`**, R2 **`4x`**, R3 **`5x`**. |
| `0005` | **Bell of Confusion** / Колокол безумия | Special (`Belphemead`) | `[10, 22, 34, 46]` | `bIsSpecial`, `bForceMoveToSelectGlass` | Femme drinks 2 glasses (`SelectGlassTwice_Fam`). `RandomPercent` success (fail chance): R0 **`50%`** (`50%` fail), R1 **`70%`** (`30%` fail), R2 **`90%`** (`10%` fail), R3 **`100%`** (`0%` fail). |
| `0006` | **Breakthrough** / Прорыв | Special (`Satavodka`) | `[2, 14, 26, 38]` | `bIsSpecial`, `bForceMoveToSelectGlass` | Smash 1 glass (`RemoveGlass`) & skip player pick. `AddDrawCard` (`Check`): R0 none, R1 **`50%` → 1 Check**, R2 **`100%` → 1 Check**, R3 **`100%` → 2 Checks**. |
| `0007` | **Doping** / Допинг | Special (`Beelzebourbon`) | `[1, 13, 25, 37]` | `bIsSpecial: true` | `AddDrawCardByAlcoh`: draw 1 `Demon's Liver` per glass already drunk: R0 `0101` (**`-1`**), R1 `0102` (**`-2`**), R2 `0103` (**`-3`**), R3 `0104` (**`-4`**). |
| `0008` | **Heaven or Hell** / Рай и ад | Special (`Lucifabsinthe`) | `[2, 14, 26, 38]` | `bIsSpecial: true` | `SelectGlass_ChangeDrink_CoinFlip` transforms 1 glass into `Water (-3)` or `Hellspirytus (+9)`. Coin `RotateSpeedPercent`: R0 **`100%`**, R1 **`50%`**, R2 **`25%`**, R3 **`10%`**. |
| `0009` | **Pukey Kiss** / Рвотный поцелуй | Special (`Asmoretto`) | `[-4, -3, -2, -1]` (`RankRequiredAlcoholMode: 1`) | `bIsSpecial`, `bForceMoveToSelectGlass` | `GiveDeltaAlcohol` (transfers turn's player intox gain to Femme) + `ClearCards` after next draw keeping `Check` cards: R0 **`0`**, R1 **`1`**, R2 **`2`**, R3 **`3` Checks**. Grants `KEY_GODDESS_FRAGMENT` if Femme is defeated by it. *(Threshold mode `1` evaluates relative to `PlayerAlcoholMax`, i.e., within `4/3/2/1` of Max.)* |
| `0010` | **Resetting Shot** / Сброс-шот | Special (`Leviavit`) | `[2, 14, 26, 38]` | `bIsSpecial: true` | `ChangeOtherCardRandom` replaces hand cards from pool + `AddDrawCard` (`Check`): R0 `0%`, R1 **`25%`**, R2 **`50%`**, R3 **`100%`**. |

- **Passive Buff Cards — `Demon's Liver` (`DA_SkillItemV2_0101..0104`):** `SkillType: BuffDebuff`, `bCanSelect: false`, `bAutoRemove: true`, `AutoRemoveRemainTurn: 2`, `OffsetAlcoholResult.Value`: **`-1`** (`0101` Lv.1), **`-2`** (`0102` Lv.2), **`-3`** (`0103` Lv.3), **`-4`** (`0104` Lv.MAX).
- **Passive Debuff Cards — `Bad Buzz` (`DA_SkillItemV2_0201..0204`):** `SkillType: BuffDebuff`, `bCanSelect: false`, `bAutoRemove: true`, `AutoRemoveRemainTurn: 2`, `OffsetAlcoholResult.Value`: **`+1`** (`0201` Lv.1), **`+2`** (`0202` Lv.2), **`+3`** (`0203` Lv.3), **`+4`** (`0204` Lv.MAX). Inflicted by Femme's `Hangover` (`0015`).

### 3.3 All 19 Femme Skills (`DA_FamSkillItem_0001..0019`) & Story Level Scaling
`DA_MainGameRule.FamSkillItemDataAssets` registers 18 entries (`0001..0009` and `0011..0019`; `DA_FamSkillItem_0010` is an empty disabled placeholder with `bIsEnabled: false`). Note `0005` (`Inferno Seven`) and `0016` (`Blind Shuffle`) also carry `bIsEnabled: false` in their DataAssets while still referenced in `DA_GameLevel_*`.

| ID | Name (EN / RU) | CutIn Cat | Exact Effect / Ability Parameters | Level Appearance & `ChangeCost` (`Lv1..Lv5`) |
|---:|---|---:|---|---|
| `0001` | **Double** / Дабл | `2` | `MultiplyGlassAlcohol(2.0)`, `MultiplyCostCoin(2.0)`, doubles Femme Trick progress | Lv1 (w=2.0, c=100), Lv2 (w=1.0, c=100) |
| `0002` | **Triple** / Трипл | `2` | `MultiplyGlassAlcohol(3.0)`, `MultiplyCostCoin(3.0)`, triggers Femme's Deception next turn | Lv3–5 (w=1.0, c=100) |
| `0003` | **Water Chaser** / Запивка | `1` | `GA_FamSkillEffect_Chaser`: adds `Water (-3)` to `TemporarilyDrawableDrinks`, Rate `30` transform | Lv1–2 (w=0.5, c=50) |
| `0004` | **Hellspirytus** / Хеллспиритус | `1` | `GA_FamSkillEffect_HellSpiritus`: `0010`→`0040` Rate `100`, Strong→`0040` Rate `20` | Lv1 (w=2.0, c=100) |
| `0005` | **Inferno Seven** / Адская семёрка | `—` | `bIsEnabled: false`, `RequiredUnlockedSpecialDrinkCount: 1`; `SpecialDrinkRateMultiplier = 2.0`, `bIgnoreBaseDrinkMinRate: true` | Lv1–5 (w=1.0, c=50) |
| `0006` | **Astaquila** / Астакила | `1` | Requires `DA_Drink_0120` unlocked & `RequiredFamAlcoholPercent: 50` (ignored on Hard!); halves Femme's intox & transforms `0020`→`0120` (Rate `100`) | Lv3–5 (w=2.0, c=200; Hard weight x2) |
| `0007` | **Chaos Trick** / Трюк хаоса | `3` | `RequiredUnlockedSpecialDrinkCount: 2`; `ChangeAllTricksRandom` (excludes `Demon's Liver` & `Bad Buzz`) | Lv1–5 (w=1.0, c=100) |
| `0008` | **Sudden Death** / Внезапная смерть | `1` | `GA_FamSkillEffect_SuddenDeath`: `AllowedAlcohols = [5, 9]`, `TemporarilyDrawableDrinks = [DA_Drink_0040]` | Lv2 (w=1.5, c=100), Lv3–5 (w=1.0, c=100) |
| `0009` | **Brain Fog** / Туман в голове | `3` | `GA_FamSkillEffect_BrainFog`: `RequiredAlcoholAddition = +20` on player cards | Lv2 (w=1.5, c=200), Lv3–5 (w=1.0, c=200) |
| `0010` | *(Unused)* | `—` | `bIsEnabled: false`, empty `SkillEffects` | Not in `DA_MainGameRule` |
| `0011` | **Armageddon** / Армагеддон | `1` | `GA_FamSkillEffect_Armageddon`: Strong→`0040` (Rate `100`), Weak→`0030` (Rate `100`) | Lv3 (w=1.5, c=200), Lv4–5 (w=1.0, c=200) |
| `0012` | **Limit** / Ограничение | `3` | `LockRandomTrickType`: only 1 random card type usable this turn | Lv3 (w=1.5, c=200), Lv4–5 (w=1.0, c=200) |
| `0013` | **Demon's Decree** / Указ демона | `2` | `FamDrinkReducesAlcohol`: Femme's intox decreases by ABV of drink she consumes | Lv3–5 (w=1.5, c=200) |
| `0014` | **Last Call** / Финальный приговор | `2` | `OverkillOnlyFinish`: Femme can only be defeated by Overkill (`>= Max + 10`), else resets to `Max - 6` | Lv3–5 (w=1.0, `WeightScaling=2`, c=300) |
| `0015` | **Hangover** / Похмелье | `3` | `GA_FamSkillEffect_Hangover`: replaces 1 hand card with `DA_SkillItemV2_0201` (`Bad Buzz Lv.1`) | Lv4–5 (w=1.5, c=200) |
| `0016` | **Blind Shuffle** / Слепая тасовка | `3` | `bIsEnabled: false`; `BlindShuffleTricks`: usable cards turned face down and shuffled | Lv4–5 (w=1.5, c=200) |
| `0017` | **Femme's Blessing** / Благословение Фамм | `2` | `PlayerMaxDownUnlessStronger`: unless player drinks stronger ABV than Femme, `Player Max -10` | Lv4–5 (w=1.5, c=300) |
| `0018` | **Prohibition** / Запрет | `—` | `SealRandomTricks`: random hand cards locked for 1 turn | In `DA_MainGameRule` only |
| `0019` | **Trick Tax** / Налог на трюки | `2` | `GA_FamSkillEffect_TrickTax`: `TrickUseCoinCost = 100` coins per card | Lv2–5 (w=1.5, c=200) |

- **Story Level Progression (`DA_GameLevel_01..05`):**
  - **Lv1 (`DA_GameLevel_01`):** 3 rounds (`FamAlcoholMax = 6, 12, 18`), BGM `bgm020-1/2/4` (at `0/7/14`), Search `bgm070`, `AdvanceCondition`: `KEY_SILVER`.
  - **Lv2 (`DA_GameLevel_02`):** 3 rounds (`FamAlcoholMax = 36, 42, 48`), `RerollCostBase = 20`, `FamSkillComboBaseChance = 0.4`, 6 combo entries, BGM `bgm030-1/2/4` (`0/14/27`), Search `bgm080`, `AdvanceCondition`: `KEY_GOLD`.
  - **Lv3 (`DA_GameLevel_03`):** 3 rounds (`FamAlcoholMax = 66, 72, 78`), `RerollCostBase = 30`, `FamSkillComboBaseChance = 0.7`, 9 combo entries, `KeyItemsLostOnLevelStart: [Silver, Gold]`, `KeyItemsReturnedOnWin (LevelWinCount=3): [Silver, Gold]`, `AdvanceCondition`: `RequiredLevelWinCount = 3` + `KEY_GODDESS_FRAGMENT` + `bRequireScriptApproval: true`, BGM `bgm040-1/2/4` (`0/21/41`), Search `bgm090`.
  - **Lv4 (`DA_GameLevel_04`):** 3 rounds (`FamAlcoholMax = 108, 138, 168`), `RerollCostBase = 40`, `FamSkillComboBaseChance = 1.0`, 15 combo entries, `AdvanceCondition`: `RequiredLevelWinCount = 3`, BGM `bgm050-1/2/4` (`0/27/54`), Search `bgm100`.
  - **Lv5 (`DA_GameLevel_05` — 99 Showdowns in Hell):** 99 rounds (`FamAlcoholMax`: R1–8 `6..13`, R9–17 `23..31`, R18–26 `42..50`, R27–35 `62..70`, R36–44 `83..91`, R45–53 `105..113`, R54–62 `128..136`, R63–71 `152..160`, R72–80 `177..185`, R81–89 `203..211`, R90–98 `230..238`, R99 `258`), `RerollCostBase = 50` (R11–99 `RerollCostBaseOverride = 60`), `AdvanceCondition`: `RequiredLevelWinCount = 99`, BGM `bgm060_1/2/4` (`0/28/55`), Search `bgm140`. Tip skips in Bar Talk: `+5 rounds` (`400 coins`), `+10 rounds` (`800 coins`).

### 3.4 All 54 Souls (`DA_Soul_*.json`)
Spawn formula in `DA_MainGameRule`: `MaxSearchAvailableCount = 4`, `SearchAvailableCountDenominator = 5`.
- **11 Common Souls (50 coins each, Next-Round-Only Effects):**
  - `SOULS_COMMON_BLESSED01` (**Blessed Soul**): `DrawSkillItemCount: 1` (random `Check`/`Double-Fist`/`Cool Off`), `RequiredAlcoholOffset: -3`.
  - `SOULS_COMMON_DRUNKARD01` (**Drunkard's Soul**): `AlcoholMaxBonus: +6`.
  - `SOULS_COMMON_MISER01` (**Miser's Soul**): `CoinGainedMultiplier: 2.0`.
  - `SOULS_COMMON_REJECTION01` (**Intolerant Soul**): `FreeChangeCountBonus: +1`.
  - `SOULS_COMMON_PRIDE05` (**Prideful Soul V**): `Lucifabsinthe` (`0050`) rate x`2.0` (req `PRIDE04`).
  - `SOULS_COMMON_SLOTH05` (**Slothful Soul V**): `Belphemead` (`0060`) rate x`2.0` (req `SLOTH04`).
  - `SOULS_COMMON_LUST05` (**Lustful Soul V**): `Asmoretto` (`0070`) rate x`2.0` (req `LUST04` + `LustSoul` tip).
  - `SOULS_COMMON_WRATH05` (**Wrathful Soul V**): `Satavodka` (`0080`) rate x`2.0` (req `WRATH04`).
  - `SOULS_COMMON_GREED05` (**Greedy Soul V**): `Mammotreau` (`0090`) rate x`2.0` (req `GREED04`).
  - `SOULS_COMMON_ENVY05` (**Envious Soul V**): `Leviavit` (`0100`) rate x`2.0` (req `ENVY04`).
  - `SOULS_COMMON_GLUTTONY05` (**Gluttonous Soul V**): `Beelzebourbon` (`0110`) rate x`2.0` (req `GLUTTONY04`).
- **2 Special Key Souls (Free, `WallMirror` fixed spot, `Swallow` / `Don't swallow`):**
  - `SOULS_SPECIAL_SILVER01` (**Silver Soul**): `AllowedGameLevels: [1]`, `RequiredLevelWinCount: 3`; grants `KEY_SILVER` + passive `HandLimitBonus: +1`.
  - `SOULS_SPECIAL_GOLD01` (**Golden Soul**): `MinGameLevel: 2`, `AllowedGameLevels: [2]`, `RequiredLevelWinCount: 3`; grants `KEY_GOLD` + passive `HandLimitBonus: +1`.
- **3 Cursed Escape Souls (`Ice01..03`, 10 coins each, `AppearOn: 1` = Lose Search, `ToiletMirror` fixed spot):**
  - `SOULS_UNIQUE_ICE01` (**Cursed Soul I**): passive `AlcoholMaxBonus: +5`, `FreeChangeCountBonus: +1`.
  - `SOULS_UNIQUE_ICE02` (**Cursed Soul II**, req `ICE01`): passive `AlcoholMaxBonus: +8`, `FreeChangeCountBonus: +1`.
  - `SOULS_UNIQUE_ICE03` (**Cursed Soul III**, req `ICE02`): passive `AlcoholMaxBonus: +12`, `FreeChangeCountBonus: +1`.
  - *(All 3 are listed in `DA_MainGameRule.EscapeSpecialSouls` and cause `END_030` **COCYTUS** when attempting `END_020`.)*
- **38 Unique Virtue, Lost & Sin Souls (50 coins each, Permanent Passive / Card-Unlock Effects):**
  - **5 Virtue Souls (`DrawWeight=10`, `AlcoholMaxBonus: +5` each):** `Charity01` (**Benevolent Soul**), `Hope01` (**Hopeful Soul**, `MinGameLevel: 2`), `Faith01` (**Faithful Soul**, `MinGameLevel: 3`), `Justice01` (**Just Soul**, `MinGameLevel: 4`), `Prudence01` (**Prudent Soul**, `MinGameLevel: 4`), `Courage01` (**Courageous Soul**, `MinGameLevel: 5`), `Order01` (**Disciplined Soul**, `MinGameLevel: 5`) — *7 Virtue Souls total (`+35` max intox combined).*
  - **3 Lost Souls (`Dareka01..03`, `DrawWeight=10`):** Rank up base cards (`0001` Check, `0002` Double-Fist, `0003` Cool Off) to Rank `1`, `2`, `3` sequentially.
  - **28 Seven-Deadly-Sins Souls (`I..IV` × 7 sins):**
    - `Pride01..04` (`DrawWeight=15`): Unlocks `Lucifabsinthe` (`0050`) → Ranks up `Heaven or Hell` (`0008`) to `1..3`.
    - `Sloth01..04` (`DrawWeight=10`): Unlocks `Belphemead` (`0060`) → Ranks up `Bell of Confusion` (`0005`) to `1..3`.
    - `Lust01..04` (`DrawWeight=5`, req `TipID: "LustSoul"`): Unlocks `Asmoretto` (`0070`) → Ranks up `Pukey Kiss` (`0009`) to `1..3`.
    - `Wrath01..04` (`DrawWeight=20`): Unlocks `Satavodka` (`0080`) → Ranks up `Breakthrough` (`0006`) to `1..3`.
    - `Greed01..04` (`DrawWeight=15`): Unlocks `Mammotreau` (`0090`) → Ranks up `Demon's Blessing` (`0004`) to `1..3`.
    - `Envy01..04` (`DrawWeight=5`, `Envy01` req `RequiredUnlockedSpecialDrinkCount: 4`): Unlocks `Leviavit` (`0100`) → Ranks up `Resetting Shot` (`0010`) to `1..3`.
    - `Gluttony01..04` (`DrawWeight=10`): Unlocks `Beelzebourbon` (`0110`) → Ranks up `Doping` (`0007`) to `1..3`.

### 3.5 Search Mode Spots (`DA_InteractPoint_*` & `LV_Sandbox_MainGame_InteractObject.json`)
There are **14 `DA_InteractPoint_*` assets** (`SpotID` `2, 5, 13..19, 26, 27, 29, 31, 32`) and **21 placed `BP_InteractObjectReward_C` actors** (`SpotID` `2..19, 26, 31, 32`) plus **8 `BP_InteractObject_Rabbit_C` spots** (`CS_Search_Rabbit`: `TROPHY_32`, `+50 coins`, plus optional Rabbit Memo):

| `SpotID` | Asset / Actor | Location `(X, Y, Z)` | Function / Script |
|---:|---|---|---|
| `2` | `DA_InteractPoint_BackRoomDoor` | `(-222.8, -298.7, 117.0)` | `CS_Search_FamRoomDoor` (locked unless `FamInRoom`; enter room → `CS_EVENT_090_00`) |
| `3` | `BP_InteractObjectReward_C_2` | `(-283.3, -100.1, 200.0)` | Soul spawn spot (Bar) |
| `4` | `BP_InteractObjectReward_C_4` | `(-283.1, -99.8, 55.3)` | Soul spawn spot (Bar) |
| `5` | `DA_InteractPoint_BookPile` | `(305.1, -112.4, 179.0)` | `CS_Search_Tips` (`WB_TipsList`, `AppearOn: 0`) |
| `6` | `BP_InteractObjectReward_C_6` | `(-8.0, 120.0, 230.0)` | `WallMirror` (`Silver Soul` / `Golden Soul` fixed spot) |
| `7` | `BP_InteractObjectReward_C_7` | `(-260.0, 200.0, 240.0)` | Soul spawn spot (Bar) |
| `8` | `BP_InteractObjectReward_C_8` | `(347.0, 170.0, 187.6)` | Soul spawn spot (Bar) |
| `9` | `BP_InteractObjectReward_C_9` | `(274.2, -398.6, 190.0)` | Soul spawn spot (Bar) |
| `10` | `BP_InteractObjectReward_C_11` | `(0.0, -400.0, 210.0)` | Soul spawn spot (Bar) |
| `11` | `BP_InteractObjectReward_C_12` | `(250.0, -180.0, 100.0)` | Soul spawn spot (Bar) |
| `12` | `BP_InteractObjectReward_C_14` | `(-1492.9, -618.5, -425.0)` | `ToiletMirror` (`bCanInteractWhenLose`, `Cursed Soul I..III` fixed spot) |
| `13` | `DA_InteractPoint_Stool` | `(7.0, -150.0, 153.0)` | `CS_Serach_ConfirmFinishSearch` (`Talk` / `Where's Femme?` → `EVENT_040/070/120` or `CS_Search_FamTalk_Normal`) |
| `14` | `DA_InteractPoint_DoorToToilet` | `(-425.3, 25.1, 117.0)` | `CS_Search_DoorToToilet` (`bIsEnabled: false`, locked message) |
| `15` | `DA_InteractPoint_DoorToBar` | `(-1360.3, -504.8, -435.0)` | `CS_Search_DoorToBar` (`Back to the Bar`, `bCanInteractWhenLose`; triggers `END_040` if `TripDeath`) |
| `16` | `DA_InteractPoint_KeySilver` | `(-96.7, -128.6, 128.3)` | `CS_Search_KeyItem_Silver` |
| `17` | `DA_InteractPoint_KeyGold` | `(-80.0, -155.0, 142.8)` | `CS_Search_KeyItem_Gold` |
| `18` | `DA_InteractPoint_KeyGoddessFragment` | `(91.5, -136.4, 129.8)` | `CS_Search_KeyItem_GoddessFragment` |
| `19` | `DA_InteractPoint_ToiletPainting` | `(-1326.1, -620.6, -432.0)` | `CS_Search_Painting_Toilet` (`bCanInteractWhenLose`, Painting 2 `"Decay"`) |
| `26` | `DA_InteractPoint_FamRoomDoorInside` | `(-279.0, -331.6, 117.0)` | `CS_Search_FamRoomExit` (`bInsideFamRoom`, exit choice + morning talk `EVENT_090_01`) |
| `27` | `DA_InteractPoint_FamRoomDocuments` | *(DataAsset only)* | `CS_Search_FamRoomDocuments` (`bIsEnabled: false` in DA; sets `FamRoomDocumentsRead`) |
| `29` | `DA_InteractPoint_FamRoomMemo` | *(DataAsset only)* | `CS_Search_FamRoomMemo` (`bIsEnabled: false` in DA; shows `SYS_MEMO_130`) |
| `31` | `DA_InteractPoint_BarPainting` | `(355.7, -460.5, 215.5)` | `CS_Search_Painting_Bar` (Painting 3 `"Goddess of Fertility"` → triggers `END_060`) |
| `32` | `DA_InteractPoint_FamRoomPainting` | `(-763.3, -425.4, 189.0)` | `CS_Search_Painting_FamRoom` (`bInsideFamRoom`, Painting 1 `"The Demon of Drink"`) |

---

## 4. All 11 Endings (`END_000..END_100` — Exact UE5 Script Conditions)

*(Note: `BCS_ChobiCommand_AchieveEnding` uses 1-based `EndingID` `1..11`, mapping to localization keys `END_000` through `END_100`.)*

| `EndingID` | Key | Title (EN / RU) | Type (`Heading`) | Exact UE5 Trigger Path & Condition |
|---:|---|---|---|---|
| `1` | `END_000` | **PERDITION** / ПОГИБЕЛЬ | `BAD END` | `CS_Battle_GameOver`: Lose a round with `LP (Candles) == 0`. |
| `2` | `END_010` | **LUSSURIA** / ПОХОТЬ | `BAD END` | `CS_EVENT_090_00` → `CS_EVENT_100_00`: Enter Femme's back room (`SpotID 2`) when `BCS_ChobiCondition_OneNightEnding` is true (`3` nights). |
| `3` | `END_020` | **RIVEDER LE STELLE** / УЗРЕТЬ СВЕТИЛА | `TRUE END?` | `CS_EVENT_120_00` (`Lv3`, `KEY_SILVER` + `KEY_GOLD`) → choose `"I want to open the door."` → `CS_EVENT_END02_00` when `HasEscapeSpecialSoul == false`. |
| `4` | `END_030` | **COCYTUS** / КОЦИТ | `BAD END` | Same path (`CS_EVENT_END02_00`) → branches to `CS_EVENT_END03_00` when `HasEscapeSpecialSoul == true` (possesses `Cursed Soul I/II/III` `Ice01..03`). |
| `5` | `END_040` | **DARLING DIED** / ЛЮБВИ БОЛЬШЕ НЕТ | `BAD END` | `CS_Search_DoorToBar` (`SpotID 15`) → `CS_EVENT_END05_00` when `BCS_ChobiCondition_TripDeath == true` on restroom stairs. |
| `6` | `END_050` | **SELF-POLLUTION** / САМООСКВЕРНЕНИЕ | `BAD END` | `CS_EVENT_END06_00`: Use `DA_SkillItemV2_0003` (*Cool Off*) `SelfDestructUseCount = 3` times before glass selection. |
| `7` | `END_060` | **PANDORA'S BOX** / ЯЩИК ПАНДОРЫ | `BAD END` | `CS_Search_Painting_Bar` (`SpotID 31`) → `CS_EVENT_END07_01` after viewing `BarPainting` (3rd panel of triptych) in non-Challenge mode (`EndingID 7` not yet achieved). |
| `8` | `END_070` | **BEHOLD, HELL IS WITHIN YOU** / УЗРИ: АД ВНУТРИ ТЕБЯ | `BAD END` | `CS_EVENT_120_00` → `"I want to close Hell."` → `CS_EVENT_200_00` → `CS_EVENT_END08_00` if `SoulEnduresRecall == false` OR player chooses `"Fear the pain of reality"` in `CS_EVENT_220_00`. |
| `9` | `END_080` | **GODDESS REGAINED** / ВОЗВРАЩЕНИЕ БОГИНИ | `TRUE END` | `CS_Battle_Win` (`Lv4`, 3 wins) → `CS_EVENT_230_00` → drink `Water (30)` (`"Close Hell"`) & confirm → `CS_EVENT_END09_00`. |
| `10` | `END_090` | **PARADISE LOST** / ПОТЕРЯННЫЙ РАЙ | `HAPPY END` | `CS_Battle_Win` (`Lv4`, 3 wins) → `CS_EVENT_230_00` → drink `Hellspirytus (40)` (`"Keep Toasting"`) & confirm → `CS_EVENT_END10_00` (unlocks *99 Showdowns in Hell*). |
| `11` | `END_100` | **A TOAST TO HELL** / ТОСТ ЗА АД | `HAPPY END` | `CS_Battle_Win` (`Lv5`, `AdvanceConditionMetOnWin` = 99 wins) → `CS_EVENT_CHALLENGE_100_00`. |

---

## 8. Live PC Playthrough Observations & Visual Verification (`/tmp/dgs_play/`)

All observations below are directly verified from live Windows/Proton runtime screenshots (`1280×720` windowed, Russian localization) covering Boot → Main Menu → Round 1 Victory → Level/XP → Search Mode → Round 2 → Player Bust (`ПОГИБЕЛЬ`) → Post-Defeat carry-over.

### 8.1 Boot, Title Screen & Localization (`play_01_boot.png`, `play_02_main_menu.png`)
- **Boot Disclaimer (`play_01_boot.png`):** Full-black screen displaying `"Просьба от адского бара"` in magenta heading font and white body copy (`SYS_ATTENTION_020`), advancing on click/confirm before the opening movie & Title Screen.
- **Title Screen (`play_02_main_menu.png`):** Surrounded by the ornate gothic `WB_Common_Frame`, displaying `Ver.1.0.2` top-left, `Удалить сохранение` top-right, centered `DRUNKEN GODDESS REFLUX` logo with 3 flickering candles above 4 menu entries (`Новая игра` highlighted in a torn magenta pill, `Продолжить`, `Настройки`, `Выход из игры`), 5 bottom-left pill buttons (`правила стриминга`, `Discord`, `X (Twitter)`, `Сообщить об ошибке`, `АВТОРЫ`), and `©Alliance Arts Inc.` bottom-right.

### 8.2 Bottle Shelf, Challenge Bonus Formula & Reroll Escalation (`play_04_intro.png`, `play_08_reroll_bottles2.png`, `play_14_turn2_shelf.png`, `play_17_turn3_shelf.png`, `play_24_round2_*`)
- **Shelf Presentation & Bottle Hover (`play_24_round2_start.png`):** 3 bottles hang on a chained wooden shelf under a central spotlight with glowing ABV numerals (`5` / `1`) floating above each bottle. Hovering a bottle previews it inside the ScoreBoard's black square display with its localized name (`Хеллмот` for `+1` ABV `Hellmouth`).
- **Exact Challenge Bonus (`Бонус за челлендж`) Formula Verified Live:**
  - `Базовые очки` (`Base Score`) = sum of the 3 bottles' ABV on the shelf.
  - `Одного типа` (`Type Bonus`) = **`* 1.5`** when 2 bottles share the same type (`5, 1, 1` → `floor(7 × 1.5) = +10`; `5, 5, 1` → `floor(11 × 1.5) = +16`), and **`* 2`** when all 3 bottles match (`1, 1, 1` → `3 × 2 = +6` in `play_24_round2_turn2_reroll2.png`; `5, 5, 5` → `15 × 2 = +30` in `play_24_round2_turn2_reroll3.png`).
  - `Особый напиток` (`House Special`) = `0` when only base drinks (`Hellmouth`/`Hellquila`) are present.
- **Per-Turn Coin Payouts & `Замена` (Reroll) Cost Escalation:**
  - Confirming `Играть` (`Lock In`) immediately awards the Challenge Bonus coins at the start of the turn:
    - **Round 1:** `116` (Turn 1 start, `+10` pending) → `126` (Turn 2 start, `+16` pending) → `142` (Turn 3 start, `+10` pending) → **`186`** upon Round 1 Victory (`142 + 10 + 34` win/overkill coin payout, `play_19_round1_victory.png`).
    - **Round 2:** `186` (Turn 1 start) → `206` (Turn 2 start) → rerolls deduct coins immediately (`206 → 196 → 176`), then `Играть` on `+30` restores to `206` at Turn 3 start (`play_24_round2_turn3_shelf.png`).
  - **Reroll (`Замена`) Cost Escalation on Level 1:** The first reroll of every turn costs **`0`** (free), then increments by **`+10`** per reroll within that turn: **`0` → `10` → `20` → `30`** (`play_04_intro.png` → `play_08_reroll_bottles2.png` → `play_24_round2_turn2_reroll2.png` → `play_24_round2_turn2_reroll3.png`), resetting back to `0` on the next turn.
- **UI Chrome During Shelf Phase:** Top-left `[≡] ESC` pause menu button, right-edge `Проверить руку` (`View Hand`) button, top-right `Уровень 1 Раунд X / Ход Y` banner with `?` help icon, and left/right hand-held torn banners (`Замена` left, `Играть` right).

### 8.3 ScoreBoard Gauges, Simultaneous 3-Shot Loop & Trick Cards (`play_13_after_drink1.png`, `play_15_*`, `play_19_round1_victory.png`, `play_24_*`)
- **ScoreBoard (`BP_Board`) Visuals:** Mounted right-of-center with `Фамм` (left) and `Ты` (right) counters (`current` large over `max` small), flanked by **dual vertical liquid tubes** — **pink** on the left (Femme) and **cyan** on the right (Player) — plus a small Bunny/No-vomit sticker pinned bottom-left and a horned skull perched on top whose **3 eyes glow pink** as intoxication / Femme-trick progress builds (1 eye glowing in `play_13`, 2+ / all 3 eyes glowing pink at `7 / 6` bust in `play_19_round1_victory.png`).
- **Trick Card Phase (`GA_MainGameState_SelectTrickCard`):**
  - 3 identical pink-liquid shot glasses sit on a rune-bordered mat with `?` above each glass; `Проверить состояние` (`View Status`) sits on the right and `Сыграть` (`Pick a Shot`) on the bottom-right hand.
  - Hovering a card in the bottom fan displays its green-header tooltip (`Хмельной трюк`, card name + rank, effect description, and `Требуемый уровень опьянения`):
    - **`Проверка ур. 1`** (`Check Lv.1`, req `1`, `play_15_trick_card_hover.png`): Lighting a glass reveals its ABV (`5`) and illuminates a glowing white magic circle beneath that glass while the remaining 2 stay `?` (`play_15_trick_revealed.png`).
    - **`Охлаждение ур. 1`** (`Cool Off Lv.1`, req `2`, `play_24_new_trick_card.png`): `"Охлаждение ледорубом: Своё опьянение -8, предел опьянения -3"`.
    - **`Две руки ур. 1`** (`Double-Fist Lv.1`, req `2`, `play_24_card2_hover.png`): `"Выбрать и выпить две рюмки. При использовании сразу начинается фаза выбора рюмок."` Playing it enters `Выбирай` immediately (`play_24_two_hands_select.png`); picking the 1st glass moves it into the player's left hand while the remaining 2 `?` glasses stay on the mat awaiting the 2nd pick (`play_24_two_hands_pick1.png`).
- **Simultaneous Drink Resolution (`play_13_after_drink1.png`, `play_19_round1_victory.png`):**
  - Player and Femme both pick from the 3 glasses (`Выбирай`); consumed bottles appear at bottom-left (Femme's pick) and bottom-right (Player's pick) with floating ABV deltas (`1` / `1`), and the ScoreBoard updates simultaneously (`1/6 | 1/15` → `2/6 | 6/15` → `7/6 | 7/15`).
  - When Femme exceeds her cap (`7 / 6` in `play_19_round1_victory.png`), her pink tube overflows, all 3 skull eyes glow pink, spiral-eyed dizzy defeat portrait appears, and coin count jumps to `186`.

### 8.4 Level / XP Screen, Pause Menu & Settings (`play_20_postwin_11.png`, `play_21_level_xp.png`, `play_23_pause_menu.png`, `play_23_settings_open.png`)
- **Level / XP Resolution (`play_20_postwin_11.png`, `play_21_level_xp.png`):**
  - First victory shows the `Уровень` help popup (`HELP_060_TEXT`: `"«Опьянение» от выпитого алкоголя — это твой опыт!"`) alongside `Автосохранение завершено` toast bottom-left.
  - Dismissing the popup reveals `Уровень 1/20` with green progress bar **`12/30`** (matching the `12` total player intoxication drunk across Round 1 or retained XP — `1+5+1+5` / Round 1 total; see also `28/30` after Round 2!) and stat rows (`Предел опьянения 15`, `Карт в начальной руке 00`, `Лимит руки 02`, `Жизни (свечей) 00`) with a magenta `OK` button.
- **Pause Menu (`play_23_pause_menu.png`, `play_23_trick_deck.png`) & Settings (`play_23_settings_open.png`):**
  - Pause Menu (`Меню`) shows Coins (`186`), `Уровень 1 Раунд 2`, `Уровень 1/20 (12/30)`, stats, and 4 actions (`Хмельной трюк`, `Настройки`, `Главное меню`, `Выход из игры`) + `Назад`.
  - `Настройки` opens the 3-tab panel (`Основные настройки`, `Настройки звука`, `Настройки языка`) with `НИЗКОЕ`, `БЕЗ РАМОК`, `1280×720`, `30FPS`, `Специальные эффекты: Вкл.`, `Скорость текста: Нормально`, `Чувствительность камеры: 30`, `Инверсия камеры`, `Клавиатура: QWERTY`, `По умолчанию`, `Подтвердить`, `Назад`.

### 8.5 Search Mode 3D Exploration (`play_22_femme_round2_talk.png`, `play_23_bookpile_click.png`, `play_23_room_view.png`, `play_24_after_door_text.png`, `play_24_femme_click.png`)
- **Bar Environment & Hotspots:** Free 1st-person exploration inside the 3D bar (`LV_Sandbox_MainGame`) with `[≡] ESC` top-left.
- **Interactable Highlighting (`MI_PP_SRSOutline`):** Aiming at interactable props applies a crisp glowing outline — blue-white on the armor (`play_22`, `play_24_femme_click`) and bright white on the `BookPile` (`play_23_bookpile_click.png`).
- **Observed Spots:**
  - **Femme at Counter (`play_22_femme_round2_talk.png`, `play_24_femme_click.png`):** Prompts **`[E] Поговорить`** (`SYS_BAR_FEMME`), offering 3 choices (`Сыграть с Фамм`, `Продолжить исследование`, `Выпей со мной` — `SYS_05BTN_CHO_000..020`) to enter Round 2 (`Фамм` cap `6 → 12`).
  - **Iron Entrance Door (`play_24_after_door_text.png`):** Displays `"Заперто. Отсюда уже не выйти."` (`SYS_BAR_DOOR`).
  - **Rabbit Plushie (`play_23_room_view.png`):** Visible sitting atop a red barstool in the back corner beside stacked trunks, a wall sconce candle, and a blank framed canvas.

### 8.6 Player Bust Defeat, `ПОГИБЕЛЬ` Bad Ending & Post-Defeat Carry-Over (`play_25_defeat_bust.png` → `play_27_post_bad_ending.png`)
- **Defeat Sequence (Round 2, `LP == 0` candles):**
  1. `play_25_defeat_bust.png`: Crimson splatter screen with `"Скончайся! Скончайся!"` + `[Пропустить]` button bottom-right.
  2. `play_26_defeat_step2.png`: Comic/CG panel of Femme cradling a blue soul flame (`"А-ах, любовь моя. Любовь моя. Любовь моя. Теперь ты принадлежишь мне."`) + `[Пропустить]`.
  3. `play_27_after_defeat.png`: Ending card with **`ПЛОХОЙ ФИНАЛ`** banner, voice caption **`«Теперь мы вместе навеки, да?»`**, monochrome `T_ENDING_000` illustration, and green **`ПОГИБЕЛЬ`** title (`END_000`).
  4. `play_27_post_bad_ending.png`: Returns to `WB_GameOver` showing retained XP **`28/30`** on `Уровень 1/20` (carrying forward Round 1's `12` + Round 2's `16` XP!) with left-hand **`Главное меню`** (`Main Menu`) and right-hand **`Новая игра`** (`New Game`, preserving Level and Coins per `SYS_05BTN_TTL_080`).


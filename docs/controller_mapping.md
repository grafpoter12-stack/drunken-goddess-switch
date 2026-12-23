# Controller Mapping (`Joy-Con` / `Pro Controller` / `Touch`)

Derived directly from Steam Input VDFs (`switch_pro_controller.vdf`, `switch_joycon_pair_controller.vdf`, `switch2_pro_controller.vdf`) and PC observation (`ESC`, left-click, Enter, WASD).

| Switch Input | `GameControls` (Menus / Bottle Deck / Battle) | `SearchControls` (Bar / Restroom Hub) |
|---|---|---|
| **D-Pad / Left Stick** | Move focus between bottles, cards, menu rows | Walk forward/back/strafe (`MoveKeyPreset=WASD`) |
| **Right Stick** | Virtual cursor / slight duel camera look | Smooth camera yaw/pitch look |
| **A** | Confirm / Advance dialogue / Drink selected glass / Lock In | Interact with highlighted hotspot (`EBCS_SearchModeInteractPointID`) |
| **B** | Cancel card selection / Skip cutscene (`[Пропустить]`) / Back | Back / Close dialog |
| **X** | Open/Inspect View Hand / Card details / Replay Ending cutscene | Inspect secondary cue / Bag |
| **Y** | Change / Reroll Bottles (`Замена`) or Rule Shift | Toggle Walk/Interact / Search info |
| **L / R** | Prev/Next tab (Settings: Basic/Sound/Language) or card page | Prev/Next hotspot |
| **+** (Plus) | Pause (`WB_GameMenu` — matches `ESC` icon top-left on PC) / Skip | Pause (`WB_GameMenu`) |
| **-** (Minus) | Toggle clean Developer Diagnostic Telemetry (`DGS_GIT_SHA`, GLES3, Audio self-test) | Toggle Diagnostic Telemetry |
| **Touchscreen** | Direct tap on Menu buttons, Bottle Deck `[Lock In]`/`[Change]`, Glasses, Card Tray, Dialogue/Skip | Tap interact prompt / HUD menu icon |

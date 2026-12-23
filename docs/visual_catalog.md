# Visual Catalog (`Bacchus/Art/` & `Movie/`)

1. **Full-Screen Pre-rendered Movies (`Movie/` — 85 `.mp4`, H.264 Baseline `640x360`/`720p`):**
   - `T_PRERENDER_OP_{EN,JP,SC}.mp4` (Opening), `T_PRERENDER_TITLE.mp4` (Pandemonium door loop)
   - `T_FAM_*` (`STANDBY_A_TYPEA_01..15`, `STANDBY_TYPEB`, `STANDBY_TYPEC_*`, `CHEERS`, `DRINK`, `DRINK_A_KEY`, `SUGGEST`, `RULE_CUTIN`, `PUKE_*`, `RESULT`, `WIN`) with green-screen chroma-key despill onto 3D bar
   - `T_PLAYER_*` (12 foreground trick clips: `BELL`, `BLOODVOMIT`, `COINTOSS`, `DOPING`, `HAMMER`, `ICEPICK`, `LIGHTER`, `PRAY`, `PRAY_SOUL`, `PUKEYKISS`, `RESETSHOT`, `TWOHAND`)
   - Ending & Narrative sequences: `T_PRERENDER_{CORRIDO,DOOR_OPEN,TOILET_STAIRS,TOILET_STAIRS_DEATH,CRIME,PAINFUL,PUKEY,PUKEY_CORRIDO,PUNISHMENT,SPECIALART_000..030}.mp4`
2. **UI & Illustration Textures (`Textures/` — 1,531 `.png` up to `1024px`):**
   - Frame & Menus (`WB_Boot`, `WB_Title`): `BACCHUS_logo_mihon_EN`, `Bacchus_GUI_16_Title_NEWGAME_Button_*`, `title03_Button_*`, ornate border frame
   - Battle HUD (`WB_MainGame`, `BP_Board`): `POSEMENU`, `Bacchus_GUI_09_BOARDlayout_02_rule01`, `Bacchus_GUI_08_Money_Money_obi`, `EXPbar_{Negative,Positive}`, `Bacchus_GUI_01_DaialogueBASE-01_DialogueBox`, Challenge Bonus ribbon, View Hand & Reroll ribbons
   - Drink & Trick Artwork (`DA_Drink_*`, `DA_SkillItemV2_*`): 12 Bottle icons (`T_BOTTLE_I_*`) + 10 Card art icons (`T_CARD_I_*_LEVEL1..4`)
   - Story & Ending Art: `T_EVENT_*` (49 storyboard cards), `T_SPECIALART_000..020`, `T_ENDING_000..100` (incl. `T_ENDING_050` portrait `448x800` & `T_ENDING_020` `780x560` rendered aspect-fitted)
3. **3D Scene Geometry (`world/`):** `bar_world.dscene` + `79` `.dmesh` static meshes (`239,690` decimated triangles) from `LV_Sandbox_MainGame_Prop`/`Env`.

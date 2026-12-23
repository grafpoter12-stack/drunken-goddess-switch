# Gameplay Rules & Balance Tables (UE5 `Bacchus` Exact Data)

All values extracted directly from `DA_MainGameRule.json`, `DT_PlayerLevelStatus.json`, `DA_GameLevel_01..05.json`, `DA_Drink_0010..0120.json`, `DA_SkillItemV2_0001..0104.json`, `DA_FamSkillItem_0001..0019.json`.

## 1. Player Progression (`DT_PlayerLevelStatus`)
| Level | XP Req (Normal / Hard) | Player AlcoholMax | TrickCount | HandLimit | LP (Candles) | SoulCapacity | SoulVariety |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | 0 / 0 | 15 | 0 | 2 | 0 | 3 | 7 |
| 2 | 30 / 33 | 16 | 0 | 3 | 0 | 3 | 7 |
| 3 | 33 / 38 | 17 | 0 | 3 | 1 | 3 | 7 |
| 4 | 37 / 44 | 18 | 0 | 3 | 1 | 3 | 7 |
| 5 | 41 / 50 | 19 | 0 | 3 | 1 | 4 | 7 |
| 6 | 45 / 57 | 20 | 1 | 4 | 2 | 4 | 7 |
| 8 | 54 / 71 | 22 | 1 | 4 | 2 | 4 | 10 |
| 10 | 64 / 87 | 24 | 1 | 4 | 3 | 5 | 10 |
| 15 | 92 / 134 | 29 | 2 | 5 | 3 | 6 | 13 |
| 20 | 125 / 191 | 34 | 2 | 7 | 3 | 7 | 13 |

## 2. Story Levels & Femme Alcohol Caps (`DA_GameLevel_01..05`)
- **Level 1 (`DA_GameLevel_01`):** 3 rounds (`FamAlcoholMax = 6, 12, 18`); Advance requires `DA_KeyItem_Silver`; BGM `bgm020-1/2/4` -> Search `bgm070`.
- **Level 2 (`DA_GameLevel_02`):** 3 rounds (`FamAlcoholMax = 36, 42, 48`, `RerollCostBase = 20`); Advance requires `DA_KeyItem_Gold`; BGM `bgm030-1/2/4` -> Search `bgm080`.
- **Level 3 (`DA_GameLevel_03`):** 3 rounds (`FamAlcoholMax = 66, 72, 78`, `RerollCostBase = 30`); `Silver` & `Gold` keys lost on start, returned after 3 wins; `FamSkillComboBaseChance = 0.70`; BGM `bgm040-1/2/4` -> Search `bgm090`.
- **Level 4 (`DA_GameLevel_04`):** 3 rounds (`FamAlcoholMax = 108, 138, 168`, `RerollCostBase = 40`); Advance requires 3 wins; BGM `bgm050-1/2/4` -> Search `bgm100`.
- **Level 5 (`DA_GameLevel_05` — 99 Showdowns / Endless):** `99` rounds scaling `FamAlcoholMax` from `6` upwards (`6..13` -> `23..31` -> `42+`); BGM `bgm060_1/2/4`.
- **Hard Mode Modifier (`DA_MainGameRule`):** `FamAlcoholMaxMultiplier = 1.5`, double weight on high-pressure tricks.

## 3. Bottle Deck & Drinks (`DA_Drink_0010..0120`)
Bottle deck selects 3 drinks per shelf (`DrinkDeckPatterns`: 45% `1 Strong + 2 Weak`, 45% `2 Strong + 1 Weak`, 5% `0 Strong + 3 Weak`, 5% `3 Strong + 0 Weak`), with Challenge Bonus (base points + Same-Type ×1.5 + House Special) + `[Change]` reroll button:
- **Weak (`+1` alc):** `Hellmouth` (10), `Lucifabsinthe` (50), `Belphemead` (60), `Asmoretto` (70)
- **Strong (`+5` alc):** `Hellquila` (20), `Satavodka` (80), `Mammotreau` (90), `Leviavit` (100), `Beelzebourbon` (110)
- **Transform Specials:** `Water` (30, `-3` alc), `Hellspirytus` (40, `+9` alc), `Astaquila` (120, `= Fam intox/2`).

## 4. 10 Player Drunken Deception Cards (`DA_SkillItemV2_0001..0010`) + Passives
1. **Check (`0001`, reqAlc=1):** Inspect 1 unopened glass (Ranks 1–3: 30/60/90% chance to peek another random glass).
2. **Double-Fist (`0002`, reqAlc=2):** Drink 2 glasses immediately (Ranks 1–3: 10/25/50% chance to halve gain).
3. **Cool Off (`0003`, reqAlc=2):** Reduce own intox by `8` (`10` at Rank 3), reduce own max intox by `3/2/1/1`; 3x before glass pick -> **Self-Pollution (`END_050`)**.
4. **Demon's Blessing (`0004`, reqAlc=10):** Multiply chosen glass ABV by `2x / 3x / 4x / 5x`.
5. **Bell of Confusion (`0005`, reqAlc=10):** Force Femme to drink 2 glasses (`50% / 30% / 10% / 0%` failure chance).
6. **Breakthrough (`0006`, reqAlc=2):** Shatter 1 glass and skip pick (`+50% / 1 Check / 2 Checks` on next draw at Ranks 1–3).
7. **Doping (`0007`, reqAlc=1):** Draw `Demon's Liver` buff card (`-1/-2/-3/-4` alc per drink for 2 turns) per glass already consumed.
8. **Heaven or Hell (`0008`, reqAlc=2):** Coin flip transforms 1 glass into `Water (-3)` or `Hellspirytus (+9)`.
9. **Pukey Kiss (`0009`, reqAlc=0):** Transfers this turn's player alcohol gain to Femme; clears hand on next draw (`0/1/2/3 Checks` kept at Ranks 0–3).
10. **Resetting Shot (`0010`, reqAlc=2):** Replace all cards in hand from pool (`0/25%/50%/100% Check` bonus).
- **Debuff (`0201..0204`):** `Bad Buzz Lv.1..MAX` increases intoxication gain (from Femme's `Hangover` trick).

## 5. 18 Active Femme Rules/Tricks (`DA_FamSkillItem_0001..0019`)
`Double` (x2 coin/ABV), `Triple` (x3 coin/ABV + trick next turn), `Water Chaser` (+Water `-3`), `Hellspirytus` (+`+9`), `Inferno Seven` (2x House Special), `Astaquila` (halve Femme + Astaquila), `Chaos Trick` (reroll hand), `Sudden Death` (only `>=5` ABV), `Brain Fog` (`+20` reqAlc), `Armageddon` (only Water `-3` & Hellspirytus `+9`), `Limit` (1 random card type only), `Demon's Decree` (Femme heals by drunk ABV), `Last Call` (Femme only dies by Overkill `+10`, else resets to `Max-6`), `Hangover` (corrupts 1 hand card to `Bad Buzz`), `Blind Shuffle` (cards face down), `Femme's Blessing` (`Player Max -10` unless beating Femme ABV), `Prohibition` (random hand cards locked 1 turn), `Trick Tax` (cards cost coins).

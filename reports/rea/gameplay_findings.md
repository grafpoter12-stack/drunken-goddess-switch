# REA Gameplay Findings — Обновлено по локальному `.pak`

## Реальные анимационные триггеры игрока (`Content/Bacchus/Movie/Player/`)
Из незашифрованного индекса `.pak` извлечены **точные названия 12 видеоклипов действий игрока** (настоящие трюки/предметы оригинала!):
1. `T_PLAYER_BELL_A.mp4` — Bell (колокольчик)
2. `T_PLAYER_BLOODVOMIT_A.mp4` — Blood Vomit
3. `T_PLAYER_COINTOSS_A_01.mp4` — Coin Toss (подбрасывание монеты)
4. `T_PLAYER_DOPING_A.mp4` — Doping
5. `T_PLAYER_HAMMER_A.mp4` — Hammer (молоток)
6. `T_PLAYER_ICEPICK_A.mp4` — Ice Pick (колка для льда)
7. `T_PLAYER_LIGHTER_A.mp4` — Lighter (зажигалка / свечи)
8. `T_PLAYER_PRAY_A.mp4` — Pray (молитва)
9. `T_PLAYER_PRAY_SOUL_A.mp4` — Pray Soul
10. `T_PLAYER_PUKEYKISS_A.mp4` — Pukey Kiss
11. `T_PLAYER_RESETSHOT_A.mp4` — Reset Shot (перелив/сброс)
12. `T_PLAYER_TWOHAND_A.mp4` — Two Hand

## Реальные состояния Femme Soule (`Content/Bacchus/Movie/Fam/`)
- `STANDBY` (`TYPEA_01..15`, `CLOSED`, `MABATAKI`, `TYPEB`, `TYPEB_02`, `TYPEC_01..07`) — стадии опьянения/настроения A/B/C!
- `CHEERS`, `DRINK` (`DRINK_A_KEY` — проглатывание ключа!), `SUGGEST`, `YES`, `BOW`, `SHUFFLE`, `RULE_CUTIN`, `PUKE_03..06`, `RESULT`, `WIN`.

## Сцены и концовки (`T_PRERENDER_*`, `T_SPECIALART_*`, `T_EVENT_*`)
- `TITLE`, `OP_EN`/`OP_JP`/`OP_SC`, `CORRIDO`, `DOOR_OPEN`, `TOILET_STAIRS`, `TOILET_STAIRS_DEATH`, `CRIME`, `PAINFUL`, `PUKEY`, `PUKEY_CORRIDO`, `PUNISHMENT`, `SPECIALART_000..030`, `EVENT_010_090`, `EVENT_030_030`.

- **Уверенность:** ВЫСОКАЯ (прямой индекс `.pak`).
- **Ограничение:** Точные числовые формулы и логика `ChobiScript` находятся внутри `.ucas`/PE и требуют Ghidra (`BLK-003`) для 1:1 сверки.

# Event & Interactable Catalog (`EventScript/` & `SearchMode`)

Verified against `Bacchus/EventScript/**/*.json`, `DA_InteractPoint_*.json`, and `EBCS_SearchModeInteractPointID`.

## 1. Story & Progression EventScripts
- `CS_Event_000` (`Event/000`): Opening arrival & pact prologue (`6` steps, key intro, special art)
- `CS_Event_010` (`Event/010`): Story Level 1–2 progression / Silver & Golden Key events (`T_EVENT_010_090`)
- `CS_Event_020` (`Event/020`): Defeat with remaining LP (`TOILET_STAIRS`, `T_EVENT_020_001..003` restroom recovery)
- `CS_Event_030` (`Event/030`): Late Story Level 3 & Femme Room key/truth climax (`T_EVENT_030_030`)

## 2. Search Mode Hotspots (`EBCS_SearchModeInteractPointID` — 19 Points)
1. `BarEntrance` — Entrance door back / exit check
2. `BackRoomDoor` (`DA_InteractPoint_BackRoomDoor`) — Door to Femme's back room (Ending branching!)
3. `Gramophone` / `GramophoneBox` — Interactive BGM / ambient vinyl switch
4. `BookPile` — Bar lore documents
5. `WallMirror` — Intoxication/corruption state inspection
6. `PaintingLeft` & `PaintingRight` (`DA_InteractPoint_BarPainting`) — 3-painting puzzle tracking (`Pandora's Box` / `Goddess Regained`)
7. `Armor` — Demon armor prop inspection
8. `CounterShelf` — Bottles / collection inspection
9. `FamWallet` — Femme's belongings / clue trigger
10. `DoorToToilet` / `DoorToBar` — Restroom transition
11. `ToiletMirror` / `ToiletPainting` / `Stool` — Restroom inspection & Cool-Off / recovery clues
12. `KeyItemSpot00`, `KeyItemSpot01`, `SpecialPoint00` — Hidden key/document unlocks (`SilverKey`, `GoldKey`, `GoddessFragment`)

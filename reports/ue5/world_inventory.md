# UE5 World & Asset Inventory (`Bacchus` — `APPID 4150720`)

- **Baked Scene:** `scenes/bar_world.dscene` (`79` unique meshes, `26` override textures, `263` instances, `27` world-space lights, `13` interactables)
- **Total Instanced Triangles (after LOD decimation):** `239,690` tris
- **Skeletal Meshes / AnimSequences in PAK:** `0` (`SK_*` / `AS_*` / `ABP_*` absent; characters use 2D `PaperFlipbook` + pre-rendered `.mp4` on `PlaneMovie` / `WB_MainGame`).
- **Key Placement Verification:**
  - `BP_BT0000_C_1` (`MainGameFam`): UE `(0, -200, 0.1) cm` -> GL `(0, 0.001, -2.00) m`, `PlaneMovie` scale `2.816 x 1.584 m` (exact 16:9).
  - `BP_Drinker_Player_C`: UE `(0, -20, 170) cm` -> GL `(0, 1.70, -0.20) m`, `FOV 62..68`.
  - `BP_Glass_C_0`: UE `(0, -140, 141) cm` -> GL `(0, 1.26..1.41, -1.40) m`.

## Export Class Coverage Matrix
| UE Class | Discovered / Exported | Converted for Switch | Loaded in Runtime | Notes |
|---|---|---|---|---|
| `UStaticMesh` | 89 GLB (+ Plane/Cube) | 90 `.dmesh` (36 LOD-decimated) | 79 in `bar_world.dscene` | Zero load errors |
| `UTexture2D` / `UPaperSprite` | 1520+ PNG | 1531 PNG (`<=1024px` UI, `<=512px` 3D) | Scene + UE5 UMG HUD | `BACCHUS_logo`, `Bacchus_GUI_*`, `T_CARD_I_*` |
| `USoundWave` | 890 `.binka` | 890 `.ogg` (Vorbis) | 46 mapped in `audio_mixer.c` | BGM/ME/SE/Voice |
| `Movie/*.mp4` | 85 MP4 | 85 MP4 (`512x288` / `854x480`) | `vp_femme` + `vp_overlay` | `T_FAM_*` & `T_PLAYER_*` use GPU GLSL chromakey |
| `WidgetBlueprint` (`WB_*`) | Exported to JSON (`1931` total) | Anchors & brushes mapped in `ui_screens_3d.c` | `Title/MainGame/Pause/Settings/Result/Ending` | Native UMG scripts replaced cleanly by `ui_screens_3d.c` |
| `LocalizeTextData` | 15 languages JSON | `loc/ru.tsv` + `loc/en.tsv` | Loaded in `DgsLocBank` | RU/EN runtime toggle |

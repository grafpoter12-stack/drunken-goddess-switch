# REA Input & Audio Findings — ПОДТВЕРЖДЕНО

## Официальный ввод (из `Config/SteamInput/*.vdf`)
Игра официально содержит профили **`switch_pro_controller.vdf`** и **`switch_joycon_pair_controller.vdf`** с двумя action set:
1. **`GameControls`**: `A` = `Interact / Confirm`, `B` = `Back`, `D-Pad` + `Left Stick` = навигация (`Up/Down/Left/Right`), `Right Stick` = `Camera`, `L` / `R` = `TabLeft` / `TabRight`, `Plus`/`Escape` = `Menu`.
2. **`SearchControls` (Exploration)**: `Left Stick` = `Move`, `Right Stick` = `Search_Camera`, `A`/`B`/`D-Pad`/`L`/`R`/`Menu` аналогично.

## Аудио
- В PE подтверждены **`XAudio2`** (3), **`DSOUND.dll`**, **`OggVorbis`** (1). Сторонние движки Wwise и FMOD **отсутствуют**.
- В `pak` видеоклипы хранятся как `.mp4` (Bink2 отсутствует).

- **Уверенность:** ВЫСОКАЯ (прямые VDF-конфиги и PE-маркеры).

# REA Evidence Index — Обновлено 2026-12-21

| ID | Утверждение | Метод | Источник | Уверенность | Влияние |
|---|---|---|---|---|---|
| EV-001 | Легальная копия установлена в Steam (`appid 4150720`, 26 файлов, 1.09 GiB) | `inspect_and_pack.py` + `appmanifest_4150720.acf` | `reports/source_hashes.sha256` | Высокая | **BLK-001 RESOLVED** |
| EV-002 | Node `24.22.3`, JDK `25.0.5.1`, Fedora 44 готовы для REA | `rea-agents@7.1.0 doctor --json` | `reports/rea/doctor_output.json` | Высокая | Готово к Ghidra |
| EV-003 | Ghidra / Hopper / IDA не настроены | `rea-agents@7.1.0 doctor --json` | `reports/rea/doctor_output.json` | Высокая | BLK-003 |
| EV-004 | PortHub UUID `0530ebad-...` отсутствует среди 586 записей | Public REST query | `porthub.fun` | Высокая | BLK-002 (смягчён) |
| EV-005 | Точная версия движка: **Unreal Engine 5.8** (`++UE5+Release-5.8-CL-58902052`) | UTF-16LE scan PE32+ | `PUKEY_GODDESS_SHOT_TRICK-Win64-Shipping.exe` | Высокая | Подтверждён ADR-002 |
| EV-006 | Архивы `.pak` v12 и `.utoc` v8 **не зашифрованы** (`bEncryptedIndex=0`, `container_flags=0x00`) | Header/footer parser | `Content/Paks/` | Высокая | Возможен BYO asset pipeline |
| EV-007 | В игре **85 пререндеренных `.mp4` роликов** (`T_FAM_*`, `T_PLAYER_*`, `T_PRERENDER_*`) | Read-only index scan | `PUKEY_GODDESS_SHOT_TRICK-Windows.pak` | Высокая | Реалистичен видео-порт на Switch |
| EV-008 | Официальные раскладки Switch Pro / Joy-Con VDF (два набора `GameControls` / `SearchControls`) | Direct file read | `Config/SteamInput/*.vdf` | Высокая | Выровнены контроли порта |
| EV-009 | `devkitpro/devkita64`: devkitA64 r29.2, libnx 4.12.0, SDL2 2.28.5, deko3d 0.5.0 | `podman run dkp-pacman -Q` | Локальный образ | Высокая | Подтверждён toolchain |

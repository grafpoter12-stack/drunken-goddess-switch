# Track A — Autorun Compatibility Research (`autorunhq/autorun`)

- **Target repository inspected:** `https://github.com/autorunhq/autorun` (commit `19945cb65bf28a13173b7db3564eafbe00f47c9d`, inspected `documentation/technical.md`, `README.md`, `build.sh`, `horizon-wine/README.md`).
- **PC Binary Tested:** `PUKEY_GODDESS_SHOT_TRICK.exe` (`736,048` B, SHA-256 `dfbaba080d024d80800c4b28fb36b13369e474a72083ab16439cbe0223a7c41a`) -> `PUKEY_GODDESS_SHOT_TRICK-Win64-Shipping.exe` (`151,393,064` B, SHA-256 `9c657b7870bdf0cb08d55b69c1507cf6adcf12938b225bd1109d7616cc5aa082`).

## 1. Autorun Architecture vs Target Game Profile
| Component | Autorun (`19945cb`) | Target Game Requirement (`Bacchus` / UE5.8) |
|---|---|---|
| CPU Translation | **FEX-2612.1** (`horizon-wine/fex/horizon.patch`) / Box64 (`v0.4.5-2`) under Wine ARM64EC | PE32+ x86-64, `.text = 109.9 MiB`, `458,625` `.pdata` SEH/unwind entries, `tbb12.dll` + `tbbmalloc.dll` |
| OS & Process Model | Single-process in-memory Wine server (`dlls/ntdll/unix/horizon*.c`); Horizon forbids spawning a second persistent store client beside the app | Two-process hop: `PUKEY_GODDESS_SHOT_TRICK.exe` spawns `PUKEY_GODDESS_SHOT_TRICK-Win64-Shipping.exe`, which delay-loads `steam_api64.dll` (`SteamAPI_Init`) & `EOSSDK-Win64-Shipping.dll` |
| Graphics Layer | Mesa 26 (`mesa-switch`: nvc0 GL / NVK Vulkan) + DXVK (D3D8–11) + VKD3D-Proton (D3D12) | Unreal Engine 5.8 (`D3D12`, fallback `D3D11` + `DXVK` shader LUT observed under Proton Experimental) |
| Media Pipeline | `winegstreamer` splitters & decoders built on FFmpeg 7.1 (`source/media_parser.c`, `media_unix.c`) | UE5 `ElectraPlayer` (`ISOBMFF`) + `MFPlat.DLL`/`MFReadWrite.dll` playing 85 H.264/AAC `.mp4` assets |
| Memory & OS Prereqs | Requires **39-bit** HOME application forwarder (`documentation/technical.md`); stock Mesosphere address limits require custom Atmosphere boot payloads (`setup_boot_manifest.h`, TZ §4 forbids sysmodule/firmware changes for QA!) | Observed on Fedora 44 Proton Experimental: **`673.2 MB` RSS / `54.6 GB` virtual reservation** at Main Menu/Disclaimer *before* loading 3D/main bar maps |

## 2. Empirical PC Run Findings (Fedora 44 + Proton Experimental)
Running the unmodified Steam binary via `Proton - Experimental` (`experimental-11.0-20261209-x86_64`) on Mesa Intel HD 620 produced:
1. Launching `PUKEY_GODDESS_SHOT_TRICK.exe -windowed -ResX=1280 -ResY=720` performs a two-process handoff to `PUKEY_GODDESS_SHOT_TRICK-Win64-Shipping.exe`.
2. Direct `PROTON_LOG=1` traces confirm heavy Windows SEH `RtlUnwindEx` traffic (`.pdata`), `Electra ISOBMFF loader` / `ElectraPlayer::Video decoder` / `ElectraPlayer::Audio decoder` threads, DXVK shader cache generation (`e238c1ace678e9a4.dxvk.bin`), and `GameUserSettings.ini` creation (`FrameRateLimit=30.000000`, `sg.ResolutionQuality=66.67%`).
3. On Wayland headless `mutter` capture (`1280x720`), the executable renders `WB_Boot` (`"Просьба от адского бара"`), `WB_Common_SkipButton` (`"Пропустить"`), and `WB_Title` (`Ver.1.0.2`, `"Новая игра" / "Продолжить" / "Настройки" / "Выход из игры"`).

## 3. Switch Horizon Blockers for Autorun Track
1. **RAM & Virtual Address Budget:** Switch retail hardware exposes ~3.2–3.5 GiB usable game RAM even under full application takeover. Running Wine + FEX code cache (`code_mb`) + NVK/DXVK shader translation + a `151 MiB` UE5.8 binary (`673+ MiB` base RSS before textures/movies) exhausts memory headroom and triggers single-thread JIT translation stalls.
2. **Firmware/Payload Requirement:** Autorun's `Quick setup` installs custom Atmosphère Mesosphere/loader boot changes (`documentation/technical.md`), which conflicts with TZ v4.1 strict non-invasive Switch acceptance rules and user ease of installation.
3. **Store Client Restriction:** As explicitly stated in `autorun/README.md`, Autorun cannot run Steam beside a game nor emulate store answers; only clean-room or native execution using the user's extracted assets runs without Steam IPC coupling.
4. **H.264/Audio & 30+ FPS Parity:** Even with `d3d=dxvk`, `FEX` translation of a UE5.8 deferred/post-process scene plus `Electra` MP4 playback on 1 GHz Cortex-A57 cannot reliably hold 30 FPS without custom native asset/shader adaptation.

## 4. Track A Decision
Autorun is **rejected as primary Switch delivery vehicle** due to Horizon custom-payload dependencies, `673 MiB+` baseline UE5 memory footprint, and two-process Steam/launcher constraints. It remains documented with a reproducible PC/Proton baseline profile inside `qa/tools/pc_observer.py`.

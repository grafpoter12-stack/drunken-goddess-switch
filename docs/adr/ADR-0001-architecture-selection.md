# ADR-0001: Multi-Track Evaluation & Full-Fidelity Native Runtime Architecture

- **Date:** 2026-12-23
- **Status:** Accepted
- **Supersedes:** Preliminary clean-room decision in `reports/architecture_decision.md`

## Context
TZ v4.1 requires empirical evaluation of four candidate tracks before finalizing full-fidelity parity work for *Drunken Goddess Reflux* (`PUKEY_GODDESS_SHOT_TRICK`, UE5.8.0 CL-58902052):
- **Track A (`autorunhq/autorun` `19945cb`):** Windows Wine + FEX/Box64 + Mesa 26 + DXVK/VKD3D on Horizon.
- **Track B (`x86-64 -> AArch64` Static Recompilation):** AOT translation of PE32+ code to native ARM64 ELF.
- **Track C (`REA` & UE5 Reverse Engineering):** Extraction & structural decoding of Zen IoStore (`.utoc`/`.ucas`/`.pak`), Blueprints, DataTables, EventScripts, localization, movies, audio.
- **Track D (Native Switch Runtime + Differential QA):** Clean C11/libnx/GLES3/FFmpeg runtime verified against real Fedora Proton PC captures (`pc_observer.py`).

## Decision
Select **Track C + Track D**, rejecting Track A as primary runtime and bounding Track B to isolated utility inspection:
1. **Track A (`docs/autorun_compatibility.md`):** Measured `673 MiB+` RSS before 3D level load, 2-process launcher handoff, SteamAPI delay-load, `DXVK`/`VKD3D-Proton` translation weight, and custom Atmosphere Mesosphere boot payload dependencies conflict with Switch hardware stability and non-invasive QA rules.
2. **Track B (`docs/static_recompilation_research.md`):** Demonstrated real leaf extraction + ARM64 compilation (`tools/research/static_recomp_proto.py` -> `RVA 0x11560e0`), but `104.9 MiB` `.text` with `458,625` SEH unwind entries and 54 Win32/UE5 DLL contracts cannot be cleanly re-hosted via AOT recompilation alone.
3. **Track C + D:** Gives native ARM64 execution at 30–60 FPS, `<350 MiB` asset footprint (`sd_ready/`), zero Atmosphere kernel modifications, full access to all 85 `.mp4`, 892 `.ogg`, 17 localization JSONs, 79 `.dmesh`, and exact DataAssets — verified end-to-end against live PC runs via `qa/tools/`.

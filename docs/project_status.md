# Project Status — `drunken-goddess-switch` (TZ v4.1)

- **Baseline Backup Branch:** `pre-v4-recovery` (`bc774ae2b14c3ce56a7290436c4277419cb26e8f`)
- **Active Branch:** `port/full-fidelity-v2`
- **Target Version:** `v2.0.0-3d-ue5` -> upgrading to **v4.1 Full-Fidelity Parity**

| Track / Phase | Status | Evidence / Output |
|---|---|---|
| §1.1 Baseline Audit & Backup Branch | **DONE** | `pre-v4-recovery` at `bc774ae`; baseline NRO built (`3fa224c...`) |
| §2.A Autorun (`19945cb`) Compatibility | **DONE (Rejected for primary Switch)** | `docs/autorun_compatibility.md` (measured `673 MiB+` RSS, two-process hop, boot payload & Steam blockers) |
| §2.B Static Recompilation `x64 -> ARM64` | **DONE (Scoped utility only)** | `docs/static_recompilation_research.md` + `tools/research/static_recomp_proto.py` -> `artifacts/prototypes/static_recomp_x64_arm64/` |
| §2.C REA & UE5.8 (`Bacchus`) Analysis | **DONE (Active data extraction)** | `docs/rea_methodology.md`, `docs/ue5_build_analysis.md`, `private_assets/ue5_export/json/` |
| §3 Buckshot Roulette NX Reference | **DONE** | `docs/buckshot_nx_reference.md` (`HolyJoey/buckshot-roulette-nx` `216acb8`, `r4lix` `fd6822e`) |
| §4.1 Fedora PC Reference Observer | **IN PROGRESS** | Mutter `--headless` ScreenCast/RemoteDesktop + Proton Experimental verified visually (`frame_06`, `nav_08`, `main_21`); building `qa/tools/pc_observer.py` |
| §4.2–4.7 Switch Evidence Intake & Diff | **PENDING** | `qa/tools/switch_intake.py`, `qa/tools/diff_analyzer.py`, `artifacts/qa/` |
| §5–§8 Full Content Manifest, Parity Fixes & Switch NRO | **PENDING** | Calibrating gameplay numbers, Disclaimer/Title/Difficulty/Cards/Search/Cutscenes/Endings to real PC + UE5 ground truth |
| §13 Real Switch Hardware Acceptance | **NOT TESTED (`BLK-004`)** | Awaits Fyodor's video/photo verification pack after v4.1 build |

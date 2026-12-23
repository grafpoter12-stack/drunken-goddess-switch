# Troubleshooting (`drunken-goddess-switch` & Fedora QA Harness)

| Symptom | Root Cause | Fix |
|---|---|---|
| DBI says `"Недопустим объект"` during `MicroSD Install` | `.nro` homebrew is not an `.nsp` title package | Copy `drunken-goddess-switch/` via **DBI -> External SD Card** into `sdmc:/switch/drunken-goddess-switch/`. |
| Title doesn't appear on Switch HOME screen | Homebrew `.nro` lives inside Homebrew Menu; `.nsp` forwarders require owner `prod.keys` | Hold **R** while launching any game to enter Homebrew Menu in full-RAM Application Mode. |
| Missing opening cutscene audio or textures | Only `.nro` was replaced on SD card without updating `audio/BGM/opening_*.ogg` or `textures/` | Copy the complete `sd_ready/switch/drunken-goddess-switch/` folder (`320 MiB`). |
| Crash or black 3D render inside Applet Mode | Launching HBMenu via Album restricts RAM & GPU context | Always launch via Title Takeover (hold **R** on a game). |
| PC Reference Observer shows black pre-rendered movie frame under Proton | Proton Experimental `libgstlibav.so` omits patented H.264/AAC software decoders | Expected (`ASM-01`): click `[Пропустить]` / `Skip` to observe live menus/3D bar; compare `.mp4` frames against extracted assets. |
| Wayland `x11grab` captures black XWayland window | GNOME/Mutter isolates window pixel buffers on main session | Always run `qa/tools/pc_observer.py`, which uses isolated `mutter --headless --virtual-monitor 1280x720` + PipeWire ScreenCast. |

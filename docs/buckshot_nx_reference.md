# Section 3 — Reference Study: Buckshot Roulette NX

- **Repositories Studied Directly:**
  - `https://github.com/HolyJoey/buckshot-roulette-nx` (commit `216acb802821f96a00dfb5db77edc71824338ddd`, tag `v1.0.1`)
  - `https://github.com/r4lix/buckshot_roulette-nx` (commit `fd6822e4a336beba0c2bf8eea7ac722d7d198585`)

## 1. Key Engineering Patterns in `HolyJoey/buckshot-roulette-nx`
1. **Clean Separation of Legal PC Pack & Public Repo (`tools/make_switch_pck.py`, `release_assets/build_pack.sh`):**
   Public repository contains **zero proprietary assets**; packaging scripts read the user's Steam installation locally and assemble the SD card bundle (`sdmc:/switch/.../`). This matches our `private_assets/` + `sd_ready/` boundary identically.
2. **Original NRO Icon Injection (`tools/nro_icon.py`):**
   `make_switch_pck.py` extracts the game's real icon (`res://misc/icon1.png`), scales it to `256x256` baseline JPEG, and embeds it into the NRO `ASET` metadata block so Homebrew Menu & forwarders show the real game icon rather than a generic devkitPro/AI placeholder.
   - **Actionable Win for Our Port:** Extract UE5's official icon/cover art from `PUKEY_GODDESS_SHOT_TRICK` and embed it cleanly into our `.nro` `ASET` (`--icon=` in `elf2nro` or `tools/nro_icon.py` at packaging time without committing copyrighted icon PNGs to Git!).
3. **Shader & GPU Warm-up (`patch/nx/NxWarmup.gd`, `docs/ADVANCED.md`):**
   Cold first-frame shader compilation causes severe hitching on Switch (`88–98 s` once vs runtime stalls); offscreen warmup caches compiled shaders before gameplay. Our `renderer_gles3.c` `dgs_r3d_warmup()` follows this principle, and should pre-warm ALL active shaders & UI textures cleanly.
4. **Compatibility Renderer Fidelity Fixes (`patch/nx/NxCompat.gd`, `make_switch_pck.py` lines 65–120):**
   - Switch Tegra X1 GLSL drivers return `NaN` on `pow(negative, float)` and integer overflow noise hashes, whereas PC drivers return values; all custom shaders must sanitize `pow()` inputs (`max(x, 0.0)`) and avoid integer-overflow GLSL hacks.
   - `NxCompat.gd` tracks per-object fade (`alpha`) and hides lights at `energy == 0` so Switch fragment shaders don't burn cycles shading invisible lights (`+13%` FPS measured in corridor).
5. **Preloading Scene Transitions (`patch/nx/NxPreload.gd`):**
   Asynchronous preloading during non-critical frames avoids black SD-card I/O freezes on scene transitions.
6. **Non-Invasive SD Structure & Optional Debug Switches (`docs/ADVANCED.md`):**
   Clean layout under `sdmc:/switch/<app>/` (`<app>.nro`, saves in `userdata/`, logs cleanly toggleable without altering Atmosphère). Note `HolyJoey` also documents `dkgl` (`deko3d` OpenGL shim via `uam`), confirming why Godot 4.1 needed custom Switch engine patches, whereas our UE5 native C11+GLES3 runtime directly controls shaders, textures, and memory without needing Godot engine patches.

## 2. Why Godot Architecture Is NOT Transferred Mechanically
Buckshot Roulette was built on **Godot 4.1.1 with plaintext GDScript**. *Drunken Goddess Reflux* is compiled **UE5.8 (`++UE5+Release-5.8`) C++ + cooked `UAsset`/Zen IoStore + H.264 `ElectraPlayer`**, so Godot `.pck` injection does not apply to UE5. Only the packaging, icon-injection, shader-safety, scene-preload, input/HUD conventions, and SD-layout lessons transfer cleanly.

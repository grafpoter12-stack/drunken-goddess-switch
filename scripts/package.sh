#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
REL="$ROOT/release"
NRO="$ROOT/build/drunken-goddess-switch.nro"

if [[ ! -f "$NRO" ]]; then
    echo "ERROR: missing $NRO" >&2
    exit 1
fi

rm -rf "$REL"
mkdir -p "$REL/LICENSES"

cp "$NRO" "$REL/drunken-goddess-switch.nro"
cp "$ROOT/CHANGELOG.md" "$REL/CHANGELOG.md"
cp "$ROOT/NOTICE" "$REL/NOTICE"
cp "$ROOT/LICENSES/"* "$REL/LICENSES/"
cp "$ROOT/docs/install.md" "$REL/README-INSTALL-RU.md"

cat > "$REL/README-INSTALL-EN.md" <<'EOF'
# Installation on Nintendo Switch (Atmosphère)

> **Status:** Preliminary clean-room prototype NRO. Real Switch hardware and emulator tests are marked `NOT TESTED` (see `FINAL_REPORT.md` / `BLK-004`).

1. Copy `drunken-goddess-switch.nro` to:
   `sdmc:/switch/drunken-goddess-switch/drunken-goddess-switch.nro`
2. Boot Atmosphère and open the **Homebrew Menu** (recommended: Title Takeover by holding **R** while launching a game).
3. Launch **Drunken Goddess Switch**.

No commercial game files, keys, or internet connection are required for the procedural prototype mode.
Save files are written atomically to `sdmc:/switch/drunken-goddess-switch/save.dat` with backup `.bak`.
EOF

python3 - "$ROOT" <<'PY'
import hashlib, json, sys
from pathlib import Path

root = Path(sys.argv[1])
rel = root / "release"
nro = rel / "drunken-goddess-switch.nro"
sha = hashlib.sha256(nro.read_bytes()).hexdigest()

manifest = {
    "project": "drunken-goddess-switch",
    "version": "2.0.0-3d-ue5",
    "target": "Nintendo Switch (Atmosphere homebrew)",
    "artifact": "drunken-goddess-switch.nro",
    "size_bytes": nro.stat().st_size,
    "sha256": sha,
    "mode": "external_assets_gles3_ue5",
    "external_game_assets_bundled": False,
    "hardware_tested": False,
    "emulator_tested": False,
}
(rel / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")

sums = []
for p in sorted(rel.rglob("*")):
    if p.is_file() and p.name != "SHA256SUMS":
        h = hashlib.sha256(p.read_bytes()).hexdigest()
        sums.append(f"{h}  {p.relative_to(rel).as_posix()}")
(rel / "SHA256SUMS").write_text("\n".join(sums) + "\n", encoding="utf-8")
PY

echo "=== [package.sh] Release directory ready at $REL ==="
ls -la "$REL"

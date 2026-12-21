#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
REL="$ROOT/release"

REQUIRED=(
    "drunken-goddess-switch.nro"
    "README-INSTALL-RU.md"
    "README-INSTALL-EN.md"
    "CHANGELOG.md"
    "NOTICE"
    "manifest.json"
    "SHA256SUMS"
)

for f in "${REQUIRED[@]}"; do
    if [[ ! -f "$REL/$f" ]]; then
        echo "VERIFY FAIL: missing $REL/$f" >&2
        exit 1
    fi
done

echo "=== [verify_release.sh] Checking SHA256SUMS ==="
(cd "$REL" && sha256sum -c SHA256SUMS)

echo "=== [verify_release.sh] Checking NRO0 binary header ==="
python3 - "$REL/drunken-goddess-switch.nro" <<'PY'
import struct, sys
from pathlib import Path

data = Path(sys.argv[1]).read_bytes()
assert len(data) > 0x80, f"NRO too small: {len(data)}"
magic = data[0x10:0x14]
assert magic == b"NRO0", f"Invalid NRO magic at 0x10: {magic!r}"
nro_size = struct.unpack_from("<I", data, 0x18)[0]
print(f"NRO0 magic OK! file_size={len(data)} bytes, nro_size_field={nro_size} bytes")
if len(data) > nro_size and data[nro_size:nro_size+4] == b"ASET":
    print("ASET header present (contains NACP metadata)!")
PY

echo "=== [verify_release.sh] PASS ==="

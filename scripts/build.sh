#!/usr/bin/env bash
set -euo pipefail

MODE="${1:-release}"
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
IMAGE="docker.io/devkitpro/devkita64:latest"

echo "=== [build.sh] mode=${MODE} ==="
if ! command -v podman >/dev/null 2>&1; then
    echo "ERROR: podman not found. Install podman or devkitPro locally." >&2
    exit 1
fi
if ! podman image exists "$IMAGE"; then
    echo "ERROR: container image $IMAGE not found. Run: podman pull $IMAGE" >&2
    exit 1
fi

"$ROOT/scripts/test.sh"

echo "=== [build.sh] Compiling Nintendo Switch NRO inside devkitA64 container ==="
podman run --rm -v "$ROOT:/work:Z" -w /work "$IMAGE" \
    bash -lc 'export PATH=/opt/devkitpro/devkitA64/bin:/opt/devkitpro/tools/bin:$PATH && make switch'

if [[ "$MODE" == "release" ]]; then
    "$ROOT/scripts/package.sh"
    "$ROOT/scripts/verify_release.sh"
fi

echo "=== [build.sh] DONE ==="

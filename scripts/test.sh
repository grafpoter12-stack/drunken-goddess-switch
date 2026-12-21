#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
IMAGE="docker.io/devkitpro/devkita64:latest"

echo "=== [test.sh] Running Python asset pipeline tests ==="
python3 "$ROOT/tools/asset_pipeline/test_inspect_and_pack.py"

echo "=== [test.sh] Compiling & running C core/gameplay/save/audio/stress tests ==="
podman run --rm -v "$ROOT:/work:Z" -w /work "$IMAGE" bash -lc 'make test'

echo "=== [test.sh] ALL HOST TESTS PASSED ==="

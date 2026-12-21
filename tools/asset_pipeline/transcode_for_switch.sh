#!/usr/bin/env bash
set -euo pipefail

SRC="/home/magister_fyoda/drunken-goddess-switch/private_assets/sd_bundle/switch/drunken-goddess-switch/movies"
DST="/home/magister_fyoda/drunken-goddess-switch/private_assets/sd_ready/switch/drunken-goddess-switch/movies"
mkdir -p "$DST"

JOBS="$(nproc 2>/dev/null || echo 4)"
echo "Transcoding 85 MP4 clips to Switch-ready 1280x720 H.264 Baseline (no B-frames) + AAC 48kHz stereo using $JOBS jobs..."

transcode_one() {
    local in="$1"
    local base
    base="$(basename "$in")"
    local out="$DST/$base"
    if [[ -f "$out" && -s "$out" ]]; then
        return 0
    fi
    local has_audio
    has_audio="$(ffprobe -v error -select_streams a -show_entries stream=codec_type -of csv=p=0 "$in" | head -n1 || true)"
    if [[ -n "$has_audio" ]]; then
        ffmpeg -y -v error -i "$in" \
            -vf "scale=1280:720:force_original_aspect_ratio=decrease,pad=1280:720:(ow-iw)/2:(oh-ih)/2,format=yuv420p" \
            -c:v libopenh264 -profile:v constrained_baseline -b:v 2200k -g 24 -movflags +faststart \
            -c:a aac -ar 48000 -ac 2 -b:a 128k \
            "$out"
    else
        ffmpeg -y -v error -i "$in" \
            -vf "scale=1280:720:force_original_aspect_ratio=decrease,pad=1280:720:(ow-iw)/2:(oh-ih)/2,format=yuv420p" \
            -c:v libopenh264 -profile:v constrained_baseline -b:v 2200k -g 24 -movflags +faststart \
            -an \
            "$out"
    fi
}
export -f transcode_one
export DST

ls "$SRC"/*.mp4 | xargs -P "$JOBS" -I {} bash -c 'transcode_one "$@"' _ {}
echo "DONE!"
du -sh "$SRC" "$DST"
ls "$DST"/*.mp4 | wc -l

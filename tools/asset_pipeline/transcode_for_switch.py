#!/usr/bin/env python3
"""
Parallel Switch video transcoder for locally extracted PUKEY GODDESS SHOT TRICK clips.
Auto-detects pure #00FF00 chroma-key green-screen clips (T_FAM_*, T_PLAYER_*, etc.)
and composites them cleanly onto the darkened Pandemonium tavern backdrop using
ffmpeg colorkey + despill, outputting Switch-optimized 1280x720 H.264 Baseline + AAC 48kHz.
"""
from __future__ import annotations

import concurrent.futures
import json
import os
import subprocess
import sys
from pathlib import Path

from PIL import Image

SRC_DIR = Path("/home/magister_fyoda/drunken-goddess-switch/private_assets/sd_bundle/switch/drunken-goddess-switch/movies")
BG_PATH = Path("/home/magister_fyoda/drunken-goddess-switch/private_assets/sd_bundle/pandemonium_bg.png")
DST_DIR = Path("/home/magister_fyoda/drunken-goddess-switch/private_assets/sd_ready/switch/drunken-goddess-switch/movies")
TMP_DIR = Path("/home/magister_fyoda/drunken-goddess-switch/private_assets/sd_bundle/probe_tmp")


def is_green_screen(video: Path) -> bool:
    name = video.name.upper()
    # Prerendered scenes & opening logos are full-frame scenes (never chroma-key)
    if name.startswith(("T_PRERENDER_", "T_SPECIALART_", "T_EVENT_")):
        return False
    probe_png = TMP_DIR / (video.stem + ".png")
    try:
        subprocess.run(
            ["ffmpeg", "-y", "-v", "error", "-ss", "0.3", "-i", str(video),
             "-vf", "scale=160:90", "-frames:v", "1", str(probe_png)],
            check=True,
        )
        im = Image.open(probe_png).convert("RGB")
        # Check outer edge band + inner frame band (handles ornate black frame of T_PLAYER_*)
        pts = [(10, 10), (150, 10), (10, 80), (150, 80), (30, 30), (130, 30), (30, 60), (130, 60)]
        green_hits = 0
        for x, y in pts:
            r, g, b = im.getpixel((x, y))
            if g > 170 and r < 90 and b < 90:
                green_hits += 1
        return green_hits >= 2
    except Exception:
        return name.startswith(("T_FAM_", "T_PLAYER_"))
    finally:
        if probe_png.exists():
            probe_png.unlink(missing_ok=True)


def has_audio(video: Path) -> bool:
    res = subprocess.run(
        ["ffprobe", "-v", "error", "-select_streams", "a", "-show_entries", "stream=codec_type", "-of", "csv=p=0", str(video)],
        capture_output=True, text=True,
    )
    return bool(res.stdout.strip())


def transcode_one(video: Path) -> dict:
    out = DST_DIR / video.name
    green = is_green_screen(video)
    audio = has_audio(video)

    if green:
        cmd = [
            "ffmpeg", "-y", "-v", "error",
            "-loop", "1", "-i", str(BG_PATH),
            "-i", str(video),
            "-filter_complex",
            "[1:v]scale=1280:720:force_original_aspect_ratio=decrease,pad=1280:720:(ow-iw)/2:(oh-ih)/2,"
            "colorkey=0x00FF00:0.32:0.12,despill=green[fg];"
            "[0:v][fg]overlay=0:0:shortest=1,format=yuv420p[v]",
            "-map", "[v]",
        ]
        if audio:
            cmd += ["-map", "1:a:0?"]
    else:
        cmd = [
            "ffmpeg", "-y", "-v", "error",
            "-i", str(video),
            "-vf", "scale=1280:720:force_original_aspect_ratio=decrease,pad=1280:720:(ow-iw)/2:(oh-ih)/2,format=yuv420p",
        ]

    cmd += [
        "-c:v", "libopenh264", "-profile:v", "constrained_baseline",
        "-b:v", "2200k", "-g", "24", "-movflags", "+faststart",
    ]
    if audio:
        cmd += ["-c:a", "aac", "-ar", "48000", "-ac", "2", "-b:a", "128k"]
    else:
        cmd += ["-an"]
    cmd.append(str(out))

    subprocess.run(cmd, check=True)
    return {
        "name": video.name,
        "chroma_keyed": green,
        "has_audio": audio,
        "size": out.stat().st_size,
    }


def main() -> int:
    TMP_DIR.mkdir(parents=True, exist_ok=True)
    DST_DIR.mkdir(parents=True, exist_ok=True)
    # Clean any partial clips from previous run
    for old in DST_DIR.glob("*.mp4"):
        old.unlink()

    videos = sorted(SRC_DIR.glob("*.mp4"))
    workers = max(1, os.cpu_count() or 4)
    print(f"Transcoding {len(videos)} videos with {workers} workers (auto chroma-key + Pandemonium backdrop)...", flush=True)

    results = []
    with concurrent.futures.ThreadPoolExecutor(max_workers=workers) as ex:
        futs = {ex.submit(transcode_one, v): v for v in videos}
        done = 0
        for fut in concurrent.futures.as_completed(futs):
            r = fut.result()
            results.append(r)
            done += 1
            if done % 10 == 0 or done == len(videos):
                print(f"  [{done}/{len(videos)}] last={r['name']} keyed={r['chroma_keyed']} sz={r['size']}", flush=True)

    total = sum(r["size"] for r in results)
    keyed = sum(1 for r in results if r["chroma_keyed"])
    manifest = {
        "manifest_version": 1,
        "mode": "external_assets",
        "engine_hint": "unreal_engine_5_8_bacchus",
        "asset_count": len(results),
        "chroma_keyed_count": keyed,
        "total_bytes": total,
        "movies": sorted(results, key=lambda x: x["name"]),
    }
    (DST_DIR.parent / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    print(f"DONE: {len(results)} videos ({keyed} chroma-keyed), total {total / (1024*1024):.1f} MiB", flush=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

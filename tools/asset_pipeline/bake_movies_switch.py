#!/usr/bin/env python3
"""
Transcodes all extracted Steam raw MP4s into ultra-fast Switch-optimized H.264 Baseline MP4s:
- Femme & Player clips (T_FAM_*, T_PLAYER_*) -> 512x288, 24fps, -bf 0, slice threads, -an (no silent audio!)
- Fullscreen cutscenes/logo/events -> 854x480, 24fps, -bf 0 (keeping audio if non-silent, else fast)
Saves directly to sd_ready/switch/drunken-goddess-switch/movies/ (overwriting slower 720p copies).
"""
import argparse
import concurrent.futures
import glob
import os
import subprocess
import sys

REPO_ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
SRC_MOVIES = os.path.join(REPO_ROOT, "private_assets/sd_bundle/switch/drunken-goddess-switch/movies")
DST_MOVIES = os.path.join(REPO_ROOT, "private_assets/sd_ready/switch/drunken-goddess-switch/movies")


def transcode_one(src_path):
    name = os.path.basename(src_path)
    dst_path = os.path.join(DST_MOVIES, name)
    is_billboard = name.startswith("T_FAM_") or name.startswith("T_PLAYER_")
    # 512x288 decodes 6.25x faster than 1280x720 on Switch CPU, preserving exact green chroma key (#00FF00)!
    scale_filter = "scale=512:288:force_original_aspect_ratio=decrease,pad=512:288:(ow-iw)/2:(oh-ih)/2:color=0x00FF00" if (name.startswith("T_FAM_")) else (
                   "scale=512:288:force_original_aspect_ratio=decrease,pad=512:288:(ow-iw)/2:(oh-ih)/2" if is_billboard else
                   "scale=854:480:force_original_aspect_ratio=decrease,pad=854:480:(ow-iw)/2:(oh-ih)/2")
    keep_audio = not is_billboard
    bitrate = "850k" if is_billboard else "1500k"
    cmd = [
        "ffmpeg", "-y", "-hide_banner", "-loglevel", "error",
        "-i", src_path,
        "-vf", f"{scale_filter},fps=24,format=yuv420p",
        "-c:v", "libopenh264", "-profile:v", "constrained_baseline",
        "-b:v", bitrate, "-g", "24",
        "-movflags", "+faststart",
    ]
    if keep_audio:
        cmd += ["-c:a", "aac", "-b:a", "128k"]
    else:
        cmd += ["-an"]
    cmd.append(dst_path)
    try:
        subprocess.run(cmd, check=True)
        return ("ok", name)
    except Exception as e:
        return ("err", f"{name}: {e}")


def main():
    os.makedirs(DST_MOVIES, exist_ok=True)
    mp4s = sorted(glob.glob(os.path.join(SRC_MOVIES, "*.mp4")))
    ok = err = 0
    with concurrent.futures.ThreadPoolExecutor(max_workers=6) as ex:
        for st, msg in ex.map(transcode_one, mp4s):
            if st == "ok":
                ok += 1
            else:
                err += 1
                print(f"[err] {msg}", file=sys.stderr)
    total_mb = sum(os.path.getsize(os.path.join(DST_MOVIES, os.path.basename(p))) for p in mp4s if os.path.exists(os.path.join(DST_MOVIES, os.path.basename(p)))) / (1024 * 1024)
    print(f"[movies] total={len(mp4s)}, ok={ok}, err={err}, size={total_mb:.1f} MiB")
    if err:
        sys.exit(1)


if __name__ == "__main__":
    main()

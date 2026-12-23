#!/usr/bin/env python3
"""
Convert all extracted UE5 Bink Audio (.binka) files to Switch-ready .ogg
using vgmstream-cli + ffmpeg (libvorbis), preserving Bacchus/Audio/... paths.
"""
import argparse
import concurrent.futures
import os
import subprocess
import sys

REPO_ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
VGMSTREAM = os.path.join(REPO_ROOT, "private_assets/tools/vgmstream/vgmstream-cli")
RAW_ROOT = os.path.join(REPO_ROOT, "private_assets/ue5_export/audio_raw/Bacchus/Audio")
OUT_ROOT = os.path.join(REPO_ROOT, "private_assets/ue5_export/audio_ogg")


def convert_one(src_path):
    rel = os.path.relpath(src_path, RAW_ROOT)
    dst_path = os.path.join(OUT_ROOT, os.path.splitext(rel)[0] + ".ogg")
    if os.path.exists(dst_path) and os.path.getsize(dst_path) > 0:
        return ("skip", rel)
    os.makedirs(os.path.dirname(dst_path), exist_ok=True)
    tmp_wav = dst_path + ".tmp.wav"
    try:
        subprocess.run([VGMSTREAM, "-o", tmp_wav, src_path], check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        # BGM gets q4 stereo; SE/Voice get q3 (smaller & ultra-fast decode on Switch)
        q = "4" if rel.startswith("BGM" + os.sep) or rel.startswith("ME" + os.sep) else "3"
        subprocess.run(
            ["ffmpeg", "-y", "-hide_banner", "-loglevel", "error", "-i", tmp_wav, "-c:a", "libvorbis", "-q:a", q, dst_path],
            check=True,
        )
        return ("ok", rel)
    except Exception as e:
        return ("err", f"{rel}: {e}")
    finally:
        if os.path.exists(tmp_wav):
            os.remove(tmp_wav)


def main():
    os.makedirs(OUT_ROOT, exist_ok=True)
    files = []
    for dirpath, _, filenames in os.walk(RAW_ROOT):
        for fn in filenames:
            if fn.lower().endswith(".binka"):
                files.append(os.path.join(dirpath, fn))
    files.sort()
    ok = skip = err = 0
    with concurrent.futures.ThreadPoolExecutor(max_workers=8) as ex:
        for status, msg in ex.map(convert_one, files):
            if status == "ok":
                ok += 1
            elif status == "skip":
                skip += 1
            else:
                err += 1
                print(f"[err] {msg}", file=sys.stderr)
    print(f"[audio] total={len(files)}, ok={ok}, skip={skip}, err={err}")
    if err:
        sys.exit(1)


if __name__ == "__main__":
    main()

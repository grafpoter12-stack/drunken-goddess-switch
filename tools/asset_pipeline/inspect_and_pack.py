#!/usr/bin/env python3
"""
Safe offline asset inspector & manifest generator for drunken-goddess-switch.

Scans a locally supplied, legally obtained directory (e.g. ./input/original_game),
computes SHA-256 checksums, detects common binary/archive/media signatures without
bypassing encryption or DRM, and optionally emits a runtime manifest.json.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import sys
from pathlib import Path
from typing import Dict, List, Optional

SIGNATURES: List[tuple[bytes, str]] = [
    (b"MZ", "pe_executable_or_dll"),
    (b"\x7fELF", "elf_binary"),
    (b"\x89PNG\r\n\x1a\n", "png_image"),
    (b"\xff\xd8\xff", "jpeg_image"),
    (b"RIFF", "riff_wav_or_avi_or_webp"),
    (b"OggS", "ogg_container"),
    (b"ID3", "mp3_audio"),
    (b"fLaC", "flac_audio"),
    (b"FSB5", "fmod_sound_bank"),
    (b"BKHD", "wwise_sound_bank"),
    (b"PK\x03\x04", "zip_archive"),
    (b"UnityFS", "unity_asset_bundle"),
    (b"GDPC", "godot_pck_archive"),
    (b"-==--==--==--==-", "ue_iostore_toc"),
]

UE_PAK_FOOTER_MAGIC = b"\xe1\x12\x6f\x5a"

EXT_HINTS: Dict[str, str] = {
    ".exe": "pe_executable",
    ".dll": "pe_library",
    ".pak": "archive_pak",
    ".utoc": "ue_iostore_toc",
    ".ucas": "ue_iostore_cas",
    ".uasset": "ue_uasset",
    ".umap": "ue_umap",
    ".pck": "godot_pck",
    ".png": "image_png",
    ".jpg": "image_jpeg",
    ".jpeg": "image_jpeg",
    ".webp": "image_webp",
    ".wav": "audio_wav",
    ".ogg": "audio_ogg",
    ".mp3": "audio_mp3",
    ".opus": "audio_opus",
    ".mp4": "video_mp4",
    ".webm": "video_webm",
    ".bk2": "video_bink2",
    ".ttf": "font_ttf",
    ".otf": "font_otf",
    ".json": "data_json",
    ".ini": "config_ini",
    ".cfg": "config_cfg",
    ".locres": "ue_localization",
}


def sha256_file(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        while True:
            chunk = f.read(1024 * 1024)
            if not chunk:
                break
            h.update(chunk)
    return h.hexdigest()


def detect_format(path: Path) -> str:
    ext = path.suffix.lower()
    size = path.stat().st_size
    if size == 0:
        return "empty_file"

    try:
        with path.open("rb") as f:
            head = f.read(64)
            for magic, label in SIGNATURES:
                if head.startswith(magic):
                    if label == "riff_wav_or_avi_or_webp" and len(head) >= 12:
                        subtype = head[8:12]
                        if subtype == b"WAVE":
                            return "wav_audio"
                        if subtype == b"WEBP":
                            return "webp_image"
                        if subtype == b"AVI ":
                            return "avi_video"
                    if label == "pe_executable_or_dll":
                        return "pe_dll" if ext == ".dll" else "pe_exe"
                    return label

            if len(head) >= 12 and head[4:8] == b"ftyp":
                return "mp4_or_m4a_media"

            # Unreal Engine .pak footer magic appears near EOF (last 256 bytes)
            if ext == ".pak" and size >= 44:
                f.seek(max(0, size - 256))
                tail = f.read(256)
                if UE_PAK_FOOTER_MAGIC in tail:
                    return "ue_pak_archive"
    except OSError:
        return "unreadable"

    return EXT_HINTS.get(ext, "unknown")


def detect_engine_hypothesis(entries: List[Dict[str, object]]) -> Dict[str, object]:
    rels = [str(e["path"]).replace("\\", "/").lower() for e in entries]
    fmts = {str(e["format"]) for e in entries}

    scores = {
        "unreal_engine": 0,
        "unity": 0,
        "godot": 0,
        "renpy": 0,
    }
    evidence: List[str] = []

    if any("engine/binaries/win64" in r for r in rels):
        scores["unreal_engine"] += 3
        evidence.append("Found Engine/Binaries/Win64 path")
    if "ue_pak_archive" in fmts or any(r.endswith(".pak") and "content/paks" in r for r in rels):
        scores["unreal_engine"] += 3
        evidence.append("Found UE Content/Paks archive")
    if any(r.endswith((".utoc", ".ucas")) for r in rels):
        scores["unreal_engine"] += 3
        evidence.append("Found UE5 IoStore (.utoc/.ucas) files")
    if any("unityplayer.dll" in r or r.endswith("_data/globalgamemanagers") for r in rels):
        scores["unity"] += 5
        evidence.append("Found Unity runtime markers")
    if "godot_pck_archive" in fmts or any(r.endswith(".pck") for r in rels):
        scores["godot"] += 4
        evidence.append("Found Godot PCK archive")
    if any(r.endswith(".rpa") or "/renpy/" in r for r in rels):
        scores["renpy"] += 4
        evidence.append("Found Ren'Py markers")

    best_engine = max(scores, key=lambda k: scores[k])
    best_score = scores[best_engine]
    return {
        "detected": best_engine if best_score > 0 else "unknown",
        "confidence_score": best_score,
        "evidence": evidence,
        "scores": scores,
    }


def scan_directory(source_dir: Path) -> Dict[str, object]:
    entries: List[Dict[str, object]] = []
    total_bytes = 0
    for p in sorted(source_dir.rglob("*")):
        if not p.is_file():
            continue
        rel = p.relative_to(source_dir).as_posix()
        size = p.stat().st_size
        total_bytes += size
        entries.append(
            {
                "path": rel,
                "size": size,
                "sha256": sha256_file(p),
                "format": detect_format(p),
            }
        )

    return {
        "schema_version": 1,
        "source_dir": str(source_dir),
        "file_count": len(entries),
        "total_bytes": total_bytes,
        "engine_detection": detect_engine_hypothesis(entries),
        "files": entries,
    }


def write_sha256_file(inventory: Dict[str, object], out_path: Path) -> None:
    out_path.parent.mkdir(parents=True, exist_ok=True)
    with out_path.open("w", encoding="utf-8") as f:
        for item in inventory["files"]:  # type: ignore[index]
            f.write(f"{item['sha256']}  {item['path']}\n")


def write_runtime_manifest(inventory: Dict[str, object], out_path: Path) -> None:
    """Emit a compact line-oriented manifest readable by the C runtime without JSON deps."""
    out_path.parent.mkdir(parents=True, exist_ok=True)
    data = {
        "manifest_version": 1,
        "mode": "external_assets" if inventory["file_count"] else "procedural_fallback",
        "asset_count": inventory["file_count"],
        "engine_hint": inventory["engine_detection"]["detected"],  # type: ignore[index]
        "entries": [
            {
                "path": e["path"],
                "format": e["format"],
                "size": e["size"],
                "sha256": e["sha256"],
            }
            for e in inventory["files"]  # type: ignore[index]
            if e["format"] in {
                "png_image", "jpeg_image", "webp_image", "wav_audio",
                "ogg_container", "mp3_audio", "font_ttf", "font_otf",
                "image_png", "audio_wav", "audio_ogg",
            }
        ],
    }
    out_path.write_text(json.dumps(data, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")


def main(argv: Optional[List[str]] = None) -> int:
    parser = argparse.ArgumentParser(description="Inspect local game files and emit SHA-256 + manifest.")
    parser.add_argument("source_dir", type=Path, help="Path to local legal game directory")
    parser.add_argument("--out", type=Path, default=None, help="Write JSON inventory report")
    parser.add_argument("--sha256", type=Path, default=None, help="Write SHA-256 checksums file")
    parser.add_argument("--manifest", type=Path, default=None, help="Write runtime manifest.json")
    args = parser.parse_args(argv)

    if not args.source_dir.exists() or not args.source_dir.is_dir():
        print(f"ERROR: directory not found: {args.source_dir}", file=sys.stderr)
        return 2

    inventory = scan_directory(args.source_dir)
    if args.out:
        args.out.parent.mkdir(parents=True, exist_ok=True)
        args.out.write_text(json.dumps(inventory, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    if args.sha256:
        write_sha256_file(inventory, args.sha256)
    if args.manifest:
        write_runtime_manifest(inventory, args.manifest)

    print(json.dumps({
        "file_count": inventory["file_count"],
        "total_bytes": inventory["total_bytes"],
        "engine_detection": inventory["engine_detection"],
    }, ensure_ascii=False, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

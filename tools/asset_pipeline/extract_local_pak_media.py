#!/usr/bin/env python3
"""
Local BYO extractor for legally owned PUKEY GODDESS SHOT TRICK (Steam AppID 4150720).
Reads ONLY unencrypted, uncompressed entries (e.g. all 85 .mp4 movies + uncompressed .ini/.png)
from PUKEY_GODDESS_SHOT_TRICK-Windows.pak into a local private directory (never committed to Git).
"""
from __future__ import annotations

import argparse
import json
import struct
import sys
from pathlib import Path
from typing import List, Tuple

PAK_FOOTER_MAGIC = b"\xe1\x12\x6f\x5a"


def read_fstring(buf: bytes, off: int) -> Tuple[str, int]:
    ln = struct.unpack_from("<i", buf, off)[0]
    off += 4
    if ln == 0:
        return "", off
    if ln < 0:
        n = -ln
        return buf[off : off + n * 2].decode("utf-16le", "replace").rstrip("\x00"), off + n * 2
    return buf[off : off + ln].decode("utf-8", "replace").rstrip("\x00"), off + ln


def decode_encoded_entry(buf: bytes, eoff: int):
    flags = struct.unpack_from("<I", buf, eoff)[0]
    p = eoff + 4
    comp_method_idx = (flags >> 23) & 0x3F
    b_encrypted = (flags >> 22) & 1
    comp_block_cnt = (flags >> 6) & 0xFFFF
    b_offset_32 = (flags >> 31) & 1
    b_uncomp_32 = (flags >> 30) & 1
    b_size_32 = (flags >> 29) & 1
    if (flags & 0x3F) == 0x3F:
        p += 4

    if b_offset_32:
        offset = struct.unpack_from("<I", buf, p)[0]
        p += 4
    else:
        offset = struct.unpack_from("<Q", buf, p)[0]
        p += 8
    if b_uncomp_32:
        uncomp_sz = struct.unpack_from("<I", buf, p)[0]
        p += 4
    else:
        uncomp_sz = struct.unpack_from("<Q", buf, p)[0]
        p += 8
    if comp_method_idx != 0:
        if b_size_32:
            comp_sz = struct.unpack_from("<I", buf, p)[0]
            p += 4
        else:
            comp_sz = struct.unpack_from("<Q", buf, p)[0]
            p += 8
    else:
        comp_sz = uncomp_sz
    return offset, uncomp_sz, comp_sz, comp_method_idx, b_encrypted, comp_block_cnt


def header_size_uncompressed(ver: int) -> int:
    # FPakEntry serialized before raw payload (no compression blocks, no compression_size):
    # Offset(8) + Size(8) + UncompressedSize(8) + CompressionMethodIndex(4) + Hash(20) + Flags(1) + CompressionBlockSize(4) = 53
    return 53 if ver >= 8 else 53


def extract_movies(pak_path: Path, out_dir: Path) -> dict:
    psize = pak_path.stat().st_size
    with pak_path.open("rb") as f:
        f.seek(psize - 221)
        tail = f.read(221)
        idx_magic_pos = tail.find(PAK_FOOTER_MAGIC)
        if idx_magic_pos < 0:
            raise RuntimeError("PAK footer magic not found")
        enc_idx = tail[idx_magic_pos - 1]
        if enc_idx != 0:
            raise RuntimeError("PAK index is encrypted; aborting per policy.")
        _magic, ver, idx_off, idx_sz = struct.unpack_from("<IIQQ", tail, idx_magic_pos)

        f.seek(idx_off)
        pidx = f.read(idx_sz)
        _mount, o = read_fstring(pidx, 0)
        _num_entries = struct.unpack_from("<i", pidx, o)[0]
        o += 4 + 8  # num_entries + path_hash_seed
        has_phi = struct.unpack_from("<i", pidx, o)[0]
        o += 4
        if has_phi:
            o += 16 + 20
        has_fdi = struct.unpack_from("<i", pidx, o)[0]
        o += 4
        if not has_fdi:
            raise RuntimeError("FullDirectoryIndex missing")
        fdi_off, fdi_sz = struct.unpack_from("<QQ", pidx, o)
        o += 16 + 20
        enc_entries_sz = struct.unpack_from("<i", pidx, o)[0]
        o += 4
        enc_entries = pidx[o : o + enc_entries_sz]

        f.seek(fdi_off)
        fdi = f.read(fdi_sz)
        dir_count = struct.unpack_from("<i", fdi, 0)[0]
        o = 4
        entries: List[Tuple[str, int]] = []
        for _ in range(dir_count):
            dname, o = read_fstring(fdi, o)
            fcnt = struct.unpack_from("<i", fdi, o)[0]
            o += 4
            for _ in range(fcnt):
                fname, o = read_fstring(fdi, o)
                eoff = struct.unpack_from("<i", fdi, o)[0]
                o += 4
                entries.append((dname + fname, eoff))

        movies_dir = out_dir / "movies"
        movies_dir.mkdir(parents=True, exist_ok=True)
        extracted = []
        total_bytes = 0
        hdr_sz = header_size_uncompressed(ver)

        for path, eoff in sorted(entries):
            if not path.lower().endswith(".mp4"):
                continue
            off, usz, _csz, cm, enc, _blk = decode_encoded_entry(enc_entries, eoff)
            if cm != 0 or enc != 0:
                continue
            # Read FPakEntry header right before payload to verify ftyp magic!
            f.seek(off)
            hdr = f.read(hdr_sz)
            payload = f.read(usz)
            if payload[4:8] != b"ftyp":
                # Probe small offset delta if struct layout differs slightly
                f.seek(off + 44)
                probe = f.read(32)
                ftyp_pos = probe.find(b"ftyp")
                if ftyp_pos >= 4:
                    real_hdr = 44 + (ftyp_pos - 4)
                    f.seek(off + real_hdr)
                    payload = f.read(usz)
                else:
                    raise RuntimeError(f"Could not locate MP4 ftyp header for {path}")
            name = Path(path).name
            dest = movies_dir / name
            dest.write_bytes(payload)
            extracted.append({"name": name, "source": path, "size": len(payload)})
            total_bytes += len(payload)

    manifest = {
        "manifest_version": 1,
        "mode": "external_assets",
        "engine_hint": "unreal_engine_5_8_bacchus",
        "asset_count": len(extracted),
        "total_bytes": total_bytes,
        "movies": extracted,
    }
    (out_dir / "media_manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    return manifest


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("pak", type=Path)
    parser.add_argument("out_dir", type=Path)
    args = parser.parse_args()
    m = extract_movies(args.pak, args.out_dir)
    print(f"Extracted {m['asset_count']} MP4 movies ({m['total_bytes'] / (1024*1024):.1f} MiB) to {args.out_dir}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

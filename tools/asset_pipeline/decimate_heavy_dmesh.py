#!/usr/bin/env python3
"""
Applies clean spatial vertex-clustering LOD simplification to decorative
.dmesh files exceeding 4000 triangles so the entire 3D bar world renders
at locked 60 FPS on Nintendo Switch handheld GPU (~280K total scene tris).
"""
import glob
import os
import struct

MESH_DIR = "/home/magister_fyoda/drunken-goddess-switch/private_assets/sd_ready/switch/drunken-goddess-switch/meshes"
TARGET_MAX_TRIS = 3800


def load_dmesh(path):
    raw = open(path, "rb").read()
    magic, ver, nv, ni, ns, *bbox = struct.unpack_from("<4sIIII6f", raw, 0)
    assert magic == b"DMSH" and ver == 1
    off = 44
    verts = [struct.unpack_from("<8f", raw, off + i * 32) for i in range(nv)]
    off += nv * 32
    indices = list(struct.unpack_from(f"<{ni}I", raw, off)) if ni else []
    off += ni * 4
    subs = []
    for i in range(ns):
        ioff, icnt, tname, *tint = struct.unpack_from("<II64s4f", raw, off + i * 88)
        subs.append((ioff, icnt, tname.split(b"\x00")[0].decode("utf-8", errors="ignore"), tuple(tint)))
    return verts, indices, subs, bbox[:3], bbox[3:]


def write_dmesh(path, verts, indices, subs, bmin, bmax):
    with open(path, "wb") as fp:
        fp.write(struct.pack("<4sIIII3f3f", b"DMSH", 1, len(verts), len(indices), len(subs), *bmin, *bmax))
        for v in verts:
            fp.write(struct.pack("<8f", *v))
        if indices:
            fp.write(struct.pack(f"<{len(indices)}I", *indices))
        for off, cnt, tex, tint in subs:
            fp.write(struct.pack("<II64s4f", off, cnt, tex.encode("utf-8")[:63].ljust(64, b"\x00"), *tint))


def simplify_dmesh(path):
    verts, indices, subs, bmin, bmax = load_dmesh(path)
    orig_tris = len(indices) // 3
    if orig_tris <= TARGET_MAX_TRIS:
        return orig_tris, orig_tris

    extent = max(bmax[0] - bmin[0], bmax[1] - bmin[1], bmax[2] - bmin[2], 1e-3)
    # Choose grid resolution targeting ~TARGET_MAX_TRIS
    grid = 28 if orig_tris < 15000 else (24 if orig_tris < 30000 else 20)
    cell = extent / grid

    new_verts = []
    new_indices = []
    new_subs = []

    # Simplify per submesh so material splits stay exact
    for ioff, icnt, tex, tint in subs:
        cell_map = {}
        local_idx = []
        sub_out_off = len(new_indices)

        def get_rep(vi):
            v = verts[vi]
            key = (
                int(math.floor((v[0] - bmin[0]) / cell)) if cell > 0 else 0,
                int(math.floor((v[1] - bmin[1]) / cell)) if cell > 0 else 0,
                int(math.floor((v[2] - bmin[2]) / cell)) if cell > 0 else 0,
            )
            if key not in cell_map:
                cell_map[key] = len(new_verts)
                new_verts.append(v)
            return cell_map[key]

        for k in range(ioff, ioff + icnt, 3):
            a = get_rep(indices[k])
            b = get_rep(indices[k + 1])
            c = get_rep(indices[k + 2])
            if a != b and b != c and a != c:
                new_indices.extend((a, b, c))
                local_idx.append(a)
        new_subs.append((sub_out_off, len(new_indices) - sub_out_off, tex, tint))

    write_dmesh(path, new_verts, new_indices, new_subs, bmin, bmax)
    return orig_tris, len(new_indices) // 3


import math


def main():
    reduced = 0
    before_tot = 0
    after_tot = 0
    for p in sorted(glob.glob(os.path.join(MESH_DIR, "*.dmesh"))):
        b, a = simplify_dmesh(p)
        before_tot += b
        after_tot += a
        if a < b:
            reduced += 1
            print(f"  {os.path.basename(p):28s}: {b:6d} -> {a:5d} tris")
    print(f"[lod] Simplified {reduced} heavy meshes: unique tris {before_tot} -> {after_tot}")


if __name__ == "__main__":
    main()

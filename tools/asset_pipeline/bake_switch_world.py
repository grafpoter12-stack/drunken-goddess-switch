#!/usr/bin/env python3
"""
Bakes UE5-exported GLBs, UMap level JSONs, Material JSONs, and PNG textures into
Switch-ready binary meshes (.dmesh), unified 3D world scene (.dscene), and
memory-budgeted PNG textures (<512px 3D / <1024px sprites/UI).
"""
import argparse
import glob
import hashlib
import json
import math
import os
import re
import shutil
import struct
import sys
from PIL import Image

REPO_ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
DEFAULT_EXPORT_ROOT = os.path.join(REPO_ROOT, "private_assets", "ue5_export")
DEFAULT_SD_ROOT = os.path.join(REPO_ROOT, "private_assets", "sd_ready", "switch", "drunken-goddess-switch")

EXPORT_ROOT = DEFAULT_EXPORT_ROOT
SD_ROOT = DEFAULT_SD_ROOT
MAP_DIR = os.path.join(EXPORT_ROOT, "json/Bacchus/Maps/Sandbox/MainGame")
GLTF_ROOT = os.path.join(EXPORT_ROOT, "gltf")
TEX_ROOT = os.path.join(EXPORT_ROOT, "textures")
JSON_ROOT = os.path.join(EXPORT_ROOT, "json")

OUT_MESH_DIR = os.path.join(SD_ROOT, "meshes")
OUT_SCENE_DIR = os.path.join(SD_ROOT, "scenes")
OUT_TEX_DIR = os.path.join(SD_ROOT, "textures")


def ue_rot_to_quat_gl(pitch, yaw, roll):
    d2r = math.pi / 360.0
    sp, cp = math.sin(pitch * d2r), math.cos(pitch * d2r)
    sy, cy = math.sin(yaw * d2r), math.cos(yaw * d2r)
    sr, cr = math.sin(roll * d2r), math.cos(roll * d2r)
    qx = cr * sp * sy - sr * cp * cy
    qy = -cr * sp * cy - sr * cp * sy
    qz = cr * cp * sy - sr * sp * cy
    qw = cr * cp * cy + sr * sp * sy
    # SwapYZ(FQuat): (x, z, y, -w)
    return (qx, qz, qy, -qw)


def mat4_identity():
    return [
        1.0, 0.0, 0.0, 0.0,
        0.0, 1.0, 0.0, 0.0,
        0.0, 0.0, 1.0, 0.0,
        0.0, 0.0, 0.0, 1.0,
    ]


def mat4_mul(a, b):
    # Column-major 4x4: c[col*4 + row]
    c = [0.0] * 16
    for col in range(4):
        for row in range(4):
            c[col * 4 + row] = sum(a[k * 4 + row] * b[col * 4 + k] for k in range(4))
    return c


def mat4_trs_ue(loc, rot, scl):
    tx = (loc.get("X", 0.0) if loc else 0.0) * 0.01
    ty = (loc.get("Z", 0.0) if loc else 0.0) * 0.01
    tz = (loc.get("Y", 0.0) if loc else 0.0) * 0.01

    sx = scl.get("X", 1.0) if scl else 1.0
    sy = scl.get("Z", 1.0) if scl else 1.0
    sz = scl.get("Y", 1.0) if scl else 1.0

    p = rot.get("Pitch", 0.0) if rot else 0.0
    y = rot.get("Yaw", 0.0) if rot else 0.0
    r = rot.get("Roll", 0.0) if rot else 0.0
    qx, qy, qz, qw = ue_rot_to_quat_gl(p, y, r)

    xx, yy, zz = qx * qx, qy * qy, qz * qz
    xy, xz, yz = qx * qy, qx * qz, qy * qz
    wx, wy, wz = qw * qx, qw * qy, qw * qz

    m = [0.0] * 16
    # Column 0 * sx
    m[0] = (1.0 - 2.0 * (yy + zz)) * sx
    m[1] = (2.0 * (xy + wz)) * sx
    m[2] = (2.0 * (xz - wy)) * sx
    m[3] = 0.0
    # Column 1 * sy
    m[4] = (2.0 * (xy - wz)) * sy
    m[5] = (1.0 - 2.0 * (xx + zz)) * sy
    m[6] = (2.0 * (yz + wx)) * sy
    m[7] = 0.0
    # Column 2 * sz
    m[8] = (2.0 * (xz + wy)) * sz
    m[9] = (2.0 * (yz - wx)) * sz
    m[10] = (1.0 - 2.0 * (xx + yy)) * sz
    m[11] = 0.0
    # Column 3 (translation)
    m[12] = tx
    m[13] = ty
    m[14] = tz
    m[15] = 1.0
    return m


def get_prop(props, prefix, default=None):
    if prefix in props:
        return props[prefix]
    for k, v in props.items():
        if k.startswith(prefix + "["):
            return v
    return default


def obj_stem(obj_ref):
    if not isinstance(obj_ref, dict):
        return None
    nm = obj_ref.get("ObjectName", "")
    if "'" in nm:
        return nm.split("'")[1]
    return nm or None


def read_accessor(j, bin_buf, acc_idx):
    acc = j["accessors"][acc_idx]
    bv = j["bufferViews"][acc["bufferView"]]
    base = bv.get("byteOffset", 0) + acc.get("byteOffset", 0)
    count = acc["count"]
    ctype = acc["componentType"]
    tname = acc["type"]
    ncomp = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4}[tname]
    fmt_map = {5120: "b", 5121: "B", 5122: "h", 5123: "H", 5125: "I", 5126: "f"}
    ch = fmt_map[ctype]
    elem_sz = struct.calcsize("<" + ch)
    stride = bv.get("byteStride", elem_sz * ncomp)
    out = []
    for i in range(count):
        vals = struct.unpack_from("<" + ch * ncomp, bin_buf, base + i * stride)
        if acc.get("normalized") and ctype in (5121, 5123):
            scale = 255.0 if ctype == 5121 else 65535.0
            vals = tuple(v / scale for v in vals)
        out.append(vals[0] if ncomp == 1 else vals)
    return out


def bake_glb_to_dmesh(glb_path, out_dmesh_path, extracted_tex_cache):
    data = open(glb_path, "rb").read()
    magic, ver, _ = struct.unpack_from("<III", data, 0)
    assert magic == 0x46546C67
    c0_len, _ = struct.unpack_from("<II", data, 12)
    j = json.loads(data[20 : 20 + c0_len].decode("utf-8"))
    c1_off = 20 + c0_len
    c1_len, c1_type = struct.unpack_from("<II", data, c1_off)
    assert c1_type == 0x004E4942
    bin_buf = data[c1_off + 8 : c1_off + 8 + c1_len]

    # Extract embedded PNG images if not already cached
    img_names = []
    for img in j.get("images", []):
        iname = img.get("name") or f"img_{len(img_names)}"
        bv_idx = img.get("bufferView")
        if bv_idx is not None and iname not in extracted_tex_cache:
            bv = j["bufferViews"][bv_idx]
            img_bytes = bin_buf[bv.get("byteOffset", 0) : bv.get("byteOffset", 0) + bv["byteLength"]]
            extracted_tex_cache[iname] = img_bytes
        img_names.append(iname)

    tex_to_img = []
    for tex in j.get("textures", []):
        src = tex.get("source")
        tex_to_img.append(img_names[src] if src is not None and src < len(img_names) else "")

    verts = []
    indices = []
    submeshes = []
    bmin = [1e9, 1e9, 1e9]
    bmax = [-1e9, -1e9, -1e9]

    for mesh in j.get("meshes", []):
        for prim in mesh.get("primitives", []):
            attrs = prim["attributes"]
            if "POSITION" not in attrs:
                continue
            pos = read_accessor(j, bin_buf, attrs["POSITION"])
            nrm = read_accessor(j, bin_buf, attrs["NORMAL"]) if "NORMAL" in attrs else [(0.0, 1.0, 0.0)] * len(pos)
            uv0 = read_accessor(j, bin_buf, attrs["TEXCOORD_0"]) if "TEXCOORD_0" in attrs else [(0.0, 0.0)] * len(pos)
            idx_list = read_accessor(j, bin_buf, prim["indices"]) if "indices" in prim else list(range(len(pos)))

            vbase = len(verts)
            for k in range(len(pos)):
                px, py, pz = pos[k]
                nx, ny, nz = nrm[k]
                u, v = uv0[k]
                bmin[0], bmin[1], bmin[2] = min(bmin[0], px), min(bmin[1], py), min(bmin[2], pz)
                bmax[0], bmax[1], bmax[2] = max(bmax[0], px), max(bmax[1], py), max(bmax[2], pz)
                verts.append((px, py, pz, nx, ny, nz, u, v))

            idx_off = len(indices)
            for ix in idx_list:
                indices.append(vbase + ix)

            tex_stem = ""
            tint = (1.0, 1.0, 1.0, 1.0)
            mat_idx = prim.get("material")
            if mat_idx is not None and mat_idx < len(j.get("materials", [])):
                mat = j["materials"][mat_idx]
                pbr = mat.get("pbrMetallicRoughness", {})
                if "baseColorFactor" in pbr:
                    cf = pbr["baseColorFactor"]
                    tint = (cf[0], cf[1], cf[2], cf[3] if len(cf) > 3 else 1.0)
                bct = pbr.get("baseColorTexture")
                if bct is not None and bct.get("index", 999) < len(tex_to_img):
                    tex_stem = tex_to_img[bct["index"]]
                if not tex_stem:
                    tex_stem = mat.get("name", "")

            submeshes.append((idx_off, len(idx_list), tex_stem, tint))

    if bmin[0] > bmax[0]:
        bmin = [0.0, 0.0, 0.0]
        bmax = [0.0, 0.0, 0.0]

    write_dmesh(out_dmesh_path, verts, indices, submeshes, bmin, bmax)
    return len(verts), len(indices) // 3


def write_dmesh(path, verts, indices, submeshes, bmin, bmax):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as fp:
        fp.write(struct.pack("<4sIIII3f3f", b"DMSH", 1, len(verts), len(indices), len(submeshes), *bmin, *bmax))
        for v in verts:
            fp.write(struct.pack("<8f", *v))
        if indices:
            fp.write(struct.pack(f"<{len(indices)}I", *indices))
        for off, cnt, tex_stem, tint in submeshes:
            tb = tex_stem.encode("utf-8")[:63]
            fp.write(struct.pack("<II64s4f", off, cnt, tb.ljust(64, b"\x00"), *tint))


def write_builtin_shapes():
    # UE /Engine/BasicShapes/Plane: [-0.5..+0.5] in X,Z, Y=0, normal=(0,1,0)
    pv = [
        (-0.5, 0.0, -0.5, 0.0, 1.0, 0.0, 0.0, 0.0),
        ( 0.5, 0.0, -0.5, 0.0, 1.0, 0.0, 1.0, 0.0),
        ( 0.5, 0.0,  0.5, 0.0, 1.0, 0.0, 1.0, 1.0),
        (-0.5, 0.0,  0.5, 0.0, 1.0, 0.0, 0.0, 1.0),
    ]
    pi = [0, 1, 2, 0, 2, 3]
    write_dmesh(os.path.join(OUT_MESH_DIR, "Plane.dmesh"), pv, pi, [(0, 6, "", (1, 1, 1, 1))], [-0.5, 0, -0.5], [0.5, 0, 0.5])

    # Cube [-0.5..+0.5]^3
    faces = [
        ((0, 0, 1),  [(-0.5,-0.5, 0.5), ( 0.5,-0.5, 0.5), ( 0.5, 0.5, 0.5), (-0.5, 0.5, 0.5)]),
        ((0, 0,-1),  [( 0.5,-0.5,-0.5), (-0.5,-0.5,-0.5), (-0.5, 0.5,-0.5), ( 0.5, 0.5,-0.5)]),
        ((1, 0, 0),  [( 0.5,-0.5, 0.5), ( 0.5,-0.5,-0.5), ( 0.5, 0.5,-0.5), ( 0.5, 0.5, 0.5)]),
        ((-1,0, 0),  [(-0.5,-0.5,-0.5), (-0.5,-0.5, 0.5), (-0.5, 0.5, 0.5), (-0.5, 0.5,-0.5)]),
        ((0, 1, 0),  [(-0.5, 0.5, 0.5), ( 0.5, 0.5, 0.5), ( 0.5, 0.5,-0.5), (-0.5, 0.5,-0.5)]),
        ((0,-1, 0),  [(-0.5,-0.5,-0.5), ( 0.5,-0.5,-0.5), ( 0.5,-0.5, 0.5), (-0.5,-0.5, 0.5)]),
    ]
    cv, ci = [], []
    uvs = [(0, 1), (1, 1), (1, 0), (0, 0)]
    for n, pts in faces:
        vb = len(cv)
        for p, uv in zip(pts, uvs):
            cv.append((*p, *n, *uv))
        ci.extend([vb, vb + 1, vb + 2, vb, vb + 2, vb + 3])
    write_dmesh(os.path.join(OUT_MESH_DIR, "Cube.dmesh"), cv, ci, [(0, 36, "", (1, 1, 1, 1))], [-0.5]*3, [0.5]*3)


def build_material_lookup():
    mat_tex = {}   # material_stem -> tex_stem
    mat_tint = {}  # material_stem -> (r,g,b,a)
    mat_json = {}
    for p in glob.glob(os.path.join(JSON_ROOT, "**/*.json"), recursive=True):
        try:
            objs = json.load(open(p))
        except Exception:
            continue
        for o in objs:
            if o.get("Type") in ("MaterialInstanceConstant", "MaterialInstanceDynamic", "Material"):
                mat_json[o.get("Name")] = o

    def resolve_mat(name, depth=0):
        if name in mat_tex:
            return mat_tex[name], mat_tint.get(name, (1, 1, 1, 1))
        if depth > 4 or name not in mat_json:
            return "", (1.0, 1.0, 1.0, 1.0)
        o = mat_json[name]
        props = o.get("Properties", {})
        best_tex = ""
        tint = (1.0, 1.0, 1.0, 1.0)
        tpvs = get_prop(props, "TextureParameterValues", [])
        if isinstance(tpvs, list):
            # Prioritize BaseColor / Diffuse / Texture / Albedo
            ranked = []
            for entry in tpvs:
                pinfo = entry.get("ParameterInfo", {})
                pname = str(pinfo.get("Name", "")).lower()
                pval = get_prop(entry, "ParameterValue")
                tname = obj_stem(pval)
                if not tname:
                    continue
                if "normal" in pname or "_n" in tname.lower() or "_orm" in tname.lower() or "rough" in pname:
                    continue
                score = 10 if any(k in pname for k in ("basecolor", "diffuse", "albedo", "texture", "color", "maintex")) else 1
                if "_c" in tname.lower() or "_bc" in tname.lower():
                    score += 5
                ranked.append((score, tname))
            if ranked:
                ranked.sort(key=lambda x: -x[0])
                best_tex = ranked[0][1]
        vpvs = get_prop(props, "VectorParameterValues", [])
        if isinstance(vpvs, list):
            for entry in vpvs:
                pinfo = entry.get("ParameterInfo", {})
                pname = str(pinfo.get("Name", "")).lower()
                pval = get_prop(entry, "ParameterValue")
                if isinstance(pval, dict) and any(k in pname for k in ("color", "tint", "base")):
                    tint = (
                        float(pval.get("R", 1.0)),
                        float(pval.get("G", 1.0)),
                        float(pval.get("B", 1.0)),
                        float(pval.get("A", 1.0)),
                    )
                    break
        if not best_tex:
            parent = obj_stem(get_prop(props, "Parent"))
            if parent:
                pt, ptint = resolve_mat(parent, depth + 1)
                best_tex = pt
                if tint == (1.0, 1.0, 1.0, 1.0):
                    tint = ptint
        mat_tex[name] = best_tex
        mat_tint[name] = tint
        return best_tex, tint

    for nm in list(mat_json.keys()):
        resolve_mat(nm)
    return mat_tex, mat_tint


def parse_inline_mat_map(objs, mat_tex, mat_tint):
    by_path = {}
    for o in objs:
        t = o.get("Type")
        if t in ("MaterialInstanceDynamic", "MaterialInstanceConstant"):
            props = o.get("Properties", {})
            tpvs = get_prop(props, "TextureParameterValues", [])
            tname = ""
            if isinstance(tpvs, list):
                for entry in tpvs:
                    pval = get_prop(entry, "ParameterValue")
                    s = obj_stem(pval)
                    if s and "_n" not in s.lower() and "_orm" not in s.lower():
                        tname = s
                        break
            if not tname:
                par = obj_stem(get_prop(props, "Parent"))
                if par and par in mat_tex:
                    tname = mat_tex[par]
            by_path[o.get("Name")] = (tname, mat_tint.get(o.get("Name"), (1.0, 1.0, 1.0, 1.0)))
    return by_path


def main():
    global EXPORT_ROOT, SD_ROOT, MAP_DIR, GLTF_ROOT, TEX_ROOT, JSON_ROOT, OUT_MESH_DIR, OUT_SCENE_DIR, OUT_TEX_DIR
    ap = argparse.ArgumentParser(description="Bake UE5 exports into Switch .dmesh / .dscene / PNG assets")
    ap.add_argument("--export-root", default=DEFAULT_EXPORT_ROOT)
    ap.add_argument("--sd-root", default=DEFAULT_SD_ROOT)
    ap.add_argument("--refresh-ui-tex", action="store_true", help="Re-bake UI textures up to 1024px")
    args = ap.parse_args()

    EXPORT_ROOT = os.path.abspath(args.export_root)
    SD_ROOT = os.path.abspath(args.sd_root)
    MAP_DIR = os.path.join(EXPORT_ROOT, "json/Bacchus/Maps/Sandbox/MainGame")
    GLTF_ROOT = os.path.join(EXPORT_ROOT, "gltf")
    TEX_ROOT = os.path.join(EXPORT_ROOT, "textures")
    JSON_ROOT = os.path.join(EXPORT_ROOT, "json")
    OUT_MESH_DIR = os.path.join(SD_ROOT, "meshes")
    OUT_SCENE_DIR = os.path.join(SD_ROOT, "scenes")
    OUT_TEX_DIR = os.path.join(SD_ROOT, "textures")

    os.makedirs(OUT_MESH_DIR, exist_ok=True)
    os.makedirs(OUT_SCENE_DIR, exist_ok=True)
    os.makedirs(OUT_TEX_DIR, exist_ok=True)

    # 1. Bake all GLBs into .dmesh
    extracted_tex_cache = {}
    mesh_tris = {}
    glbs = sorted(glob.glob(os.path.join(GLTF_ROOT, "**/*.glb"), recursive=True))
    for g in glbs:
        stem = os.path.splitext(os.path.basename(g))[0]
        if stem == "StaticMesh":
            continue
        nv, nt = bake_glb_to_dmesh(g, os.path.join(OUT_MESH_DIR, stem + ".dmesh"), extracted_tex_cache)
        mesh_tris[stem] = nt
    write_builtin_shapes()
    mesh_tris["Plane"] = 2
    mesh_tris["Cube"] = 12
    print(f"[bake] Baked {len(mesh_tris)} unique .dmesh files (including Plane & Cube).")

    # 2. Index & optimize all textures (UE5 exported PNGs + embedded GLB PNGs)
    src_tex = {}
    for p in sorted(glob.glob(os.path.join(TEX_ROOT, "**/*.png"), recursive=True)):
        stem = os.path.splitext(os.path.basename(p))[0]
        src_tex[stem] = p

    def ensure_tex(args):
        stem, max_dim, force_refresh = args
        if not stem:
            return False
        dst = os.path.join(OUT_TEX_DIR, stem + ".png")
        if not force_refresh and os.path.exists(dst) and os.path.getsize(dst) > 0:
            return True
        if stem in src_tex:
            im = Image.open(src_tex[stem]).convert("RGBA")
        elif stem in extracted_tex_cache:
            from io import BytesIO
            im = Image.open(BytesIO(extracted_tex_cache[stem])).convert("RGBA")
        else:
            return False
        w, h = im.size
        if w > max_dim or h > max_dim:
            im.thumbnail((max_dim, max_dim), Image.Resampling.BILINEAR)
        im.save(dst, "PNG", compress_level=6)
        return True

    # Bake ALL PNG textures in parallel so UI, icons, drinks, cards, ghost flipbooks, effects are ready cleanly
    import concurrent.futures
    tex_jobs = []
    hi_ui_keys = ("T_FAM_", "PF_", "WB_", "COMIC", "ENDING", "BACCHUS_logo", "Bacchus_GUI",
                  "Base_Button", "title03_Button", "DialogueBox", "T_MainGame", "POSEMENU",
                  "EXPbar", "zabuton", "AA_logo")
    for stem in sorted(set(src_tex.keys()) | set(extracted_tex_cache.keys())):
        is_hi = any(k in stem for k in hi_ui_keys)
        max_dim = 1024 if is_hi else 512
        tex_jobs.append((stem, max_dim, bool(args.refresh_ui_tex and is_hi)))
    with concurrent.futures.ThreadPoolExecutor(max_workers=8) as ex:
        list(ex.map(ensure_tex, tex_jobs))
    print(f"[bake] Resized/saved {len(os.listdir(OUT_TEX_DIR))} PNG textures to {OUT_TEX_DIR}")

    # 3. Parse Scene UMap JSONs into bar_world.dscene
    mat_tex, mat_tint = build_material_lookup()

    sublevels = [
        ("LV_Sandbox_MainGame_Env.json", 0),
        ("LV_Sandbox_MainGame_Prop.json", 0),
        ("LV_Sandbox_MainGame_GamePlay.json", 0),
        ("LV_Sandbox_MainGame_InteractObject.json", 0),
        ("LV_Sandbox_MainGame_Light_MainGame.json", 1),
        ("LV_Sandbox_MainGame_Light_Search.json", 2),
    ]

    instances = []  # (mesh_stem, ov_tex_stem, flags, mat4, tint)
    lights = []     # (ltype, mode, pos, dir, col, intensity, radius)
    total_scene_tris = 0

    for fname, mode in sublevels:
        fpath = os.path.join(MAP_DIR, fname)
        if not os.path.exists(fpath):
            continue
        objs = json.load(open(fpath))
        inline_mats = parse_inline_mat_map(objs, mat_tex, mat_tint)

        # Build exact Outer.Name lookup for AttachParent resolution
        by_objpath = {}
        for o in objs:
            outer = obj_stem(o.get("Outer"))
            if outer:
                key = f"{outer}.{o.get('Name')}"
                by_objpath[key] = o

        def world_matrix(o, depth=0):
            p = o.get("Properties", {})
            loc = get_prop(p, "RelativeLocation")
            rot = get_prop(p, "RelativeRotation")
            scl = get_prop(p, "RelativeScale3D")
            m = mat4_trs_ue(loc, rot, scl)
            ap = get_prop(p, "AttachParent")
            if depth < 6 and isinstance(ap, dict):
                ap_name = ap.get("ObjectName", "")
                if "'" in ap_name:
                    inner = ap_name.split("'")[1]
                    parts = inner.split(":")[-1]
                    if parts.startswith("PersistentLevel."):
                        parts = parts[len("PersistentLevel."):]
                    parent_obj = by_objpath.get(parts)
                    if parent_obj is None:
                        for k, po in by_objpath.items():
                            if k == parts or k.endswith("." + parts):
                                parent_obj = po
                                break
                    if parent_obj is not None:
                        pm = world_matrix(parent_obj, depth + 1)
                        m = mat4_mul(pm, m)
            return m

        for o in objs:
            t = o.get("Type", "")
            p = o.get("Properties", {})
            if t == "StaticMeshComponent":
                if get_prop(p, "bHiddenInGame", False) or not get_prop(p, "bVisible", True):
                    continue
                sm = get_prop(p, "StaticMesh")
                mstem = obj_stem(sm)
                if not mstem or mstem not in mesh_tris:
                    continue
                if "Box" in mstem or "Collision" in mstem:
                    continue
                m = world_matrix(o)
                ov_tex = ""
                tint = (1.0, 1.0, 1.0, 1.0)
                ov = get_prop(p, "OverrideMaterials", [])
                if isinstance(ov, list) and ov:
                    mref = obj_stem(ov[0])
                    if mref:
                        if mref in inline_mats:
                            ov_tex, tint = inline_mats[mref]
                        elif mref in mat_tex:
                            ov_tex, tint = mat_tex[mref], mat_tint.get(mref, (1, 1, 1, 1))
                        else:
                            # MID naming ends with MID_... or Actor.MID_...
                            short = mref.split(".")[-1]
                            if short in inline_mats:
                                ov_tex, tint = inline_mats[short]
                flags = 0
                if mode == 1:
                    flags |= 0x04  # main game only
                elif mode == 2:
                    flags |= 0x08  # search only
                instances.append((mstem, ov_tex, flags, m, tint))
                total_scene_tris += mesh_tris[mstem]

            elif "LightComponent" in t:
                ltype = 0 if "Directional" in t else (1 if "Point" in t else (2 if "Spot" in t else 255))
                if ltype == 255:
                    continue
                wm = world_matrix(o)
                rot = get_prop(p, "RelativeRotation") or {}
                col = get_prop(p, "LightColor") or {"R": 255, "G": 225, "B": 195}
                inten = float(get_prop(p, "Intensity", 1.0))
                rad = float(get_prop(p, "AttenuationRadius", 600.0)) * 0.01
                pos = (wm[12], wm[13], wm[14])
                pr = math.radians(rot.get("Pitch", -30.0))
                yr = math.radians(rot.get("Yaw", -90.0))
                dx = math.cos(pr) * math.cos(yr)
                dy = math.sin(pr)
                dz = math.cos(pr) * math.sin(yr)
                rgb = (col.get("R", 255) / 255.0, col.get("G", 225) / 255.0, col.get("B", 195) / 255.0)
                lights.append((ltype, mode, pos, (dx, dy, dz), rgb, inten, rad))

    # Add 14 InteractPoint hotspots from InteractObject.json positions
    interactables = [
        (0.0, 1.55, 0.0, 13, "Stool (Return to Game)"),
        (-4.25, 1.17, 0.25, 2, "Door to Femme's Room"),
        (-2.22, 1.17, -2.98, 15, "Door to Bar"),
        (-13.60, -4.35, -5.04, 14, "Door to Restroom"),
        (-14.92, -4.25, -6.18, 19, "Restroom Mirror & Painting"),
        (-2.83, 2.00, -1.00, 5, "Book Pile / Tips"),
        (-2.89, 1.52, -1.42, 31, "Gramophone / Bar"),
        (3.40, 2.18, -4.88, 31, "Bar Painting"),
        (-7.91, 1.90, -4.41, 32, "Corridor Painting"),
        (2.51, 1.00, -4.15, 0, "Gothic Knight"),
        (-0.80, 1.42, -1.55, 16, "Silver Soul Spot"),
        (0.91, 1.29, -1.36, 17, "Gold Soul Spot"),
        (-0.96, 1.28, -1.28, 18, "Goddess Fragment Spot"),
    ]

    mesh_names = sorted({inst[0] for inst in instances})
    mesh_id_map = {n: i for i, n in enumerate(mesh_names)}
    tex_names = sorted({inst[1] for inst in instances if inst[1]})
    tex_id_map = {n: i for i, n in enumerate(tex_names)}

    scene_path = os.path.join(OUT_SCENE_DIR, "bar_world.dscene")
    with open(scene_path, "wb") as fp:
        fp.write(struct.pack("<4sIIIIII", b"DSCN", 1, len(mesh_names), len(tex_names), len(instances), len(lights), len(interactables)))
        for mn in mesh_names:
            fp.write(mn.encode("utf-8")[:63].ljust(64, b"\x00"))
        for tn in tex_names:
            fp.write(tn.encode("utf-8")[:63].ljust(64, b"\x00"))
        for mstem, ov_tex, flags, m, tint in instances:
            mid = mesh_id_map[mstem]
            tid = tex_id_map[ov_tex] if ov_tex else 0xFFFF
            fp.write(struct.pack("<HHBB2x16f4f", mid, tid, flags, 0, *m, *tint))
        for ltype, mode, pos, ldir, col, inten, rad in lights:
            fp.write(struct.pack("<BB2x3f3f3fff", ltype, mode, *pos, *ldir, *col, inten, rad))
        for px, py, pz, sid, label in interactables:
            fp.write(struct.pack("<3fi48s", px, py, pz, sid, label.encode("utf-8")[:47].ljust(48, b"\x00")))

    if not mesh_names or not instances or not lights:
        print("[err] Scene bake produced empty geometry/lights!", file=sys.stderr)
        sys.exit(2)

    print(f"[bake] Wrote {scene_path}: {len(mesh_names)} meshes, {len(instances)} instances ({total_scene_tris} tris total), {len(lights)} lights, {len(interactables)} interactables.")


if __name__ == "__main__":
    main()

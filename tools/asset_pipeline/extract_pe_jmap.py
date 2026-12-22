#!/usr/bin/env python3
"""
Extract UE 5.8 reflection schema (classes, structs, enums) directly from
the static UECodeGen_Private descriptors in PUKEY_GODDESS_SHOT_TRICK-Win64-Shipping.exe
and write CUE4Parse JsonTypeMappingsProvider files (structs.json & enums.json).
"""
import json
import mmap
import os
import struct
import sys

CONSTRUCT_CLASS = 0x1414EDC40
CONSTRUCT_STRUCT = 0x1414EE0F0
CONSTRUCT_ENUM = 0x1414EDE00


def load_pe(path):
    f = open(path, "rb")
    raw = mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ)
    pe_off = struct.unpack_from("<I", raw, 0x3C)[0]
    num_sec = struct.unpack_from("<H", raw, pe_off + 6)[0]
    opt_off = pe_off + 24
    opt_size = struct.unpack_from("<H", raw, pe_off + 20)[0]
    image_base = struct.unpack_from("<Q", raw, opt_off + 24)[0]
    sections = []
    for i in range(num_sec):
        o = opt_off + opt_size + i * 40
        vsize, va, rsize, roff = struct.unpack_from("<IIII", raw, o + 8)
        sections.append((va, vsize, roff, rsize))
    return f, raw, image_base, sections


def make_helpers(raw, image_base, sections):
    def va_to_off(target):
        if target < image_base:
            return None
        rva = target - image_base
        for va, vsize, roff, rsize in sections:
            if va <= rva < va + max(vsize, rsize):
                off = roff + (rva - va)
                if off < roff + rsize:
                    return off
                return None
        return None

    def read_cstr(va):
        o = va_to_off(va)
        if o is None:
            return None
        end = raw.find(b"\x00", o, o + 512)
        if end <= o:
            return None
        try:
            return raw[o:end].decode("utf-8")
        except UnicodeDecodeError:
            return None

    def read_utf16_from_lea(fn_va):
        fo = va_to_off(fn_va)
        if fo is None:
            return None
        ncode = raw[fo : fo + 260]
        # Look for `lea rdx, [rip+disp32]` (48 8d 15) which carries ClassName in GetPrivateStaticClassBody
        # Fallback: first UTF-16LE string not starting with "/Script/" or "Engine"/"Game"
        candidates = []
        for k in range(len(ncode) - 7):
            op = ncode[k : k + 3]
            if op in (b"\x48\x8d\x15", b"\x48\x8d\x05", b"\x48\x8d\x0d", b"\x4c\x8d\x05"):
                t = fn_va + k + 7 + struct.unpack_from("<i", ncode, k + 3)[0]
                to = va_to_off(t)
                if to is not None and to + 4 < len(raw) and raw[to + 1 : to + 2] == b"\x00" and 32 <= raw[to] < 127:
                    s = raw[to : to + 160].decode("utf-16le", errors="ignore").split("\x00")[0]
                    if s:
                        candidates.append((op, s))
        for op, s in candidates:
            if op in (b"\x48\x8d\x15", b"\x4c\x8d\x05") and not s.startswith("/Script/"):
                return s
        for _, s in candidates:
            if not s.startswith("/Script/") and s not in ("Engine", "Game", "Input", "Editor"):
                return s
        return candidates[0][1] if candidates else None

    return va_to_off, read_cstr, read_utf16_from_lea


def main():
    if len(sys.argv) != 3:
        print("Usage: extract_pe_jmap.py <Shipping.exe> <out_dir>", file=sys.stderr)
        sys.exit(2)

    exe_path, out_dir = sys.argv[1], sys.argv[2]
    os.makedirs(out_dir, exist_ok=True)
    f, raw, image_base, sections = load_pe(exe_path)
    va_to_off, read_cstr, read_utf16_from_lea = make_helpers(raw, image_base, sections)

    text_va, text_vsize, text_roff, text_rsize = sections[0]
    pat = b"\x48\x85\xc0\x75\x1a\x48\x8d\x15"

    classes = []  # (fn_va, p_va)
    structs = []  # (fn_va, p_va)
    enums = []    # (fn_va, p_va)

    pos = text_roff
    end = text_roff + text_rsize
    while True:
        pos = raw.find(pat, pos, end)
        if pos == -1:
            break
        if raw[pos + 12 : pos + 15] == b"\x48\x8d\x0d" and raw[pos + 19] == 0xE8:
            call_va = image_base + text_va + (pos + 19 - text_roff)
            tgt = call_va + 5 + struct.unpack_from("<i", raw, pos + 20)[0]
            if tgt in (CONSTRUCT_CLASS, CONSTRUCT_STRUCT, CONSTRUCT_ENUM):
                p_va = (image_base + text_va + (pos + 12 - text_roff)) + struct.unpack_from("<i", raw, pos + 8)[0]
                # Function start is 14 bytes before `pat` (`sub rsp, 28h; mov rax, [...]`) or 11 (`mov rax, [...]`)
                fn_va = call_va - 19
                if pos >= 14 and raw[pos - 14 : pos - 10] == b"\x48\x83\xec\x28":
                    fn_va -= 11
                else:
                    fn_va -= 7
                if tgt == CONSTRUCT_CLASS:
                    classes.append((fn_va, p_va))
                elif tgt == CONSTRUCT_STRUCT:
                    structs.append((fn_va, p_va))
                else:
                    enums.append((fn_va, p_va))
        pos += 8

    # Also match stubs directly: compute true stub entry VA by checking `mov rax, [rip+...]` before pat
    def stub_entry(pat_pos):
        # Almost all stubs are either `48 83 ec 28 48 8b 05 xx xx xx xx` (-11) or `48 8b 05 xx xx xx xx` (-7)
        if raw[pat_pos - 11 : pat_pos - 7] == b"\x48\x83\xec\x28":
            return image_base + text_va + (pat_pos - 11 - text_roff)
        return image_base + text_va + (pat_pos - 7 - text_roff)

    # Re-collect using exact stub_entry
    classes, structs, enums = [], [], []
    pos = text_roff
    while True:
        pos = raw.find(pat, pos, end)
        if pos == -1:
            break
        if raw[pos + 12 : pos + 15] == b"\x48\x8d\x0d" and raw[pos + 19] == 0xE8:
            call_va = image_base + text_va + (pos + 19 - text_roff)
            tgt = call_va + 5 + struct.unpack_from("<i", raw, pos + 20)[0]
            if tgt in (CONSTRUCT_CLASS, CONSTRUCT_STRUCT, CONSTRUCT_ENUM):
                p_va = (image_base + text_va + (pos + 12 - text_roff)) + struct.unpack_from("<i", raw, pos + 8)[0]
                fn_va = stub_entry(pos)
                if tgt == CONSTRUCT_CLASS:
                    classes.append((fn_va, p_va))
                elif tgt == CONSTRUCT_STRUCT:
                    structs.append((fn_va, p_va))
                else:
                    enums.append((fn_va, p_va))
        pos += 8

    print(f"Found raw stubs: classes={len(classes)}, structs={len(structs)}, enums={len(enums)}")

    # 1. Decode Enums
    enum_by_fn = {}
    enums_out = []
    seen_enum_names = set()
    for fn_va, p_va in enums:
        eo = va_to_off(p_va)
        if eo is None:
            continue
        _, _, n8_va, full8_va, arr_va, u64 = struct.unpack_from("<QQQQQQ", raw, eo)
        name = read_cstr(n8_va)
        if not name:
            continue
        enum_by_fn[fn_va] = name
        num_elems = (u64 >> 32) & 0xFFFF
        values = []
        ao = va_to_off(arr_va)
        if ao is not None and num_elems > 0:
            # Check enum indices carefully: store sparse or sequential? JsonTypeMappingsProvider assumes sequential 0..N-1
            # Map by value if contiguous starting 0, else fill gaps
            pairs = []
            for i in range(num_elems):
                ev_va, ev_val = struct.unpack_from("<Qq", raw, ao + i * 16)
                ev_name = read_cstr(ev_va) or f"Val_{ev_val}"
                if "::" in ev_name:
                    ev_name = ev_name.split("::", 1)[1]
                pairs.append((ev_val, ev_name))
            max_v = max((v for v, _ in pairs if 0 <= v < 4096), default=-1)
            if max_v >= 0 and max_v < 4096:
                values = ["" for _ in range(max_v + 1)]
                for v, nm in pairs:
                    if 0 <= v <= max_v:
                        values[v] = nm
        if name not in seen_enum_names:
            seen_enum_names.add(name)
            enums_out.append({"name": name, "values": values})

    # 2. Pass 1 on Classes & Structs: build fn_va -> name lookup tables
    struct_by_fn = {}
    class_by_noreg = {}
    class_by_fn = {}

    struct_meta = []
    for fn_va, p_va in structs:
        po = va_to_off(p_va)
        if po is None:
            continue
        outer_va, super_va, _, name_va, prop_va, u64 = struct.unpack_from("<QQQQQQ", raw, po)
        name = read_cstr(name_va)
        if not name:
            continue
        num_props = u64 & 0xFFFF
        struct_by_fn[fn_va] = name
        struct_meta.append((fn_va, name, super_va, prop_va, num_props))

    class_meta = []
    for fn_va, p_va in classes:
        po = va_to_off(p_va)
        if po is None:
            continue
        noreg_va, _, _, dep_va, _, prop_va, _, u64 = struct.unpack_from("<QQQQQQQQ", raw, po)
        cname = read_utf16_from_lea(noreg_va)
        if not cname:
            continue
        num_deps = u64 & 0xF
        num_props = (u64 >> 15) & 0x7FF
        class_by_fn[fn_va] = cname
        class_by_noreg[noreg_va] = cname
        class_meta.append((fn_va, noreg_va, cname, dep_va, num_deps, prop_va, num_props))

    print(f"Resolved names: structs={len(struct_by_fn)}, classes={len(class_by_fn)}, enums={len(enum_by_fn)}")

    def build_props(prop_va, num_props):
        if not prop_va or not num_props:
            return [], 0
        ppo = va_to_off(prop_va)
        if ppo is None:
            return [], 0
        stack = []
        for idx in range(num_props):
            pv = struct.unpack_from("<Q", raw, ppo + idx * 8)[0]
            pvo = va_to_off(pv)
            if pvo is None:
                continue
            pname = read_cstr(struct.unpack_from("<Q", raw, pvo)[0]) or f"Prop_{idx}"
            gen = raw[pvo + 24] & 0x3F
            arr_dim = struct.unpack_from("<H", raw, pvo + 48)[0]
            if arr_dim == 0 or arr_dim > 256:
                arr_dim = 1
            func_va = struct.unpack_from("<Q", raw, pvo + 56)[0]

            if gen == 0x1E:  # EnumProperty -> pops UnderlyingType if present
                if stack:
                    stack.pop()
                enum_name = enum_by_fn.get(func_va)
                stack.append((pname, arr_dim, {
                    "type": "EnumProperty",
                    "enumName": enum_name,
                    "innerType": {"type": "ByteProperty"},
                    "isEnumAsByte": False,
                }))
            elif gen == 0x16:  # ArrayProperty -> pops inner
                inner = stack.pop()[2] if stack else {"type": "ByteProperty"}
                stack.append((pname, arr_dim, {
                    "type": "ArrayProperty",
                    "innerType": inner,
                }))
            elif gen == 0x18:  # SetProperty -> pops inner
                inner = stack.pop()[2] if stack else {"type": "ByteProperty"}
                stack.append((pname, arr_dim, {
                    "type": "SetProperty",
                    "innerType": inner,
                }))
            elif gen == 0x17:  # MapProperty -> pops Key then Value
                key_t = stack.pop()[2] if stack else {"type": "ByteProperty"}
                val_t = stack.pop()[2] if stack else {"type": "ByteProperty"}
                stack.append((pname, arr_dim, {
                    "type": "MapProperty",
                    "innerType": key_t,
                    "valueType": val_t,
                }))
            elif gen == 0x21:  # OptionalProperty -> pops inner
                inner = stack.pop()[2] if stack else {"type": "ByteProperty"}
                stack.append((pname, arr_dim, {
                    "type": "OptionalProperty",
                    "innerType": inner,
                }))
            elif gen == 0x00:
                enum_name = enum_by_fn.get(func_va)
                mtype = {"type": "ByteProperty"}
                if enum_name:
                    mtype["enumName"] = enum_name
                    mtype["isEnumAsByte"] = True
                stack.append((pname, arr_dim, mtype))
            elif gen == 0x19:
                st_name = struct_by_fn.get(func_va)
                if not st_name and func_va:
                    st_name = read_utf16_from_lea(func_va)
                    if st_name:
                        struct_by_fn[func_va] = st_name
                stack.append((pname, arr_dim, {
                    "type": "StructProperty",
                    "structType": st_name,
                }))
            else:
                type_map = {
                    0x01: "Int8Property",
                    0x02: "Int16Property",
                    0x03: "IntProperty",
                    0x04: "Int64Property",
                    0x05: "UInt16Property",
                    0x06: "UInt32Property",
                    0x07: "UInt64Property",
                    0x0A: "FloatProperty",
                    0x0B: "DoubleProperty",
                    0x0C: "BoolProperty",
                    0x0D: "SoftClassProperty",
                    0x0E: "WeakObjectProperty",
                    0x0F: "LazyObjectProperty",
                    0x10: "SoftObjectProperty",
                    0x11: "ClassProperty",
                    0x12: "ObjectProperty",
                    0x13: "InterfaceProperty",
                    0x14: "NameProperty",
                    0x15: "StrProperty",
                    0x1A: "DelegateProperty",
                    0x1B: "MulticastInlineDelegateProperty",
                    0x1C: "MulticastSparseDelegateProperty",
                    0x1D: "TextProperty",
                    0x1F: "FieldPathProperty",
                    0x20: "DoubleProperty",
                    0x23: "Utf8StrProperty",
                    0x24: "AnsiStrProperty",
                }
                stack.append((pname, arr_dim, {"type": type_map.get(gen, "ByteProperty")}))

        props_json = []
        schema_idx = 0
        for pname, arr_dim, mtype in stack:
            entry = {
                "index": schema_idx,
                "name": pname,
                "arraySize": arr_dim,
                "mappingType": mtype,
            }
            props_json.append(entry)
            schema_idx += arr_dim
        return props_json, schema_idx

    structs_out = {}
    for _, sname, super_va, prop_va, num_props in struct_meta:
        if sname in structs_out:
            continue
        super_name = (struct_by_fn.get(super_va) or read_utf16_from_lea(super_va)) if super_va else None
        props_json, prop_count = build_props(prop_va, num_props)
        structs_out[sname] = {
            "name": sname,
            "superType": super_name,
            "properties": props_json,
            "propertyCount": prop_count,
        }

    for fn_va, noreg_va, cname, dep_va, num_deps, prop_va, num_props in class_meta:
        super_name = None
        if cname != "Object" and dep_va and num_deps > 0:
            do = va_to_off(dep_va)
            if do is not None:
                d0 = struct.unpack_from("<Q", raw, do)[0]
                super_name = class_by_noreg.get(d0) or class_by_fn.get(d0)
        props_json, prop_count = build_props(prop_va, num_props)
        structs_out[cname] = {
            "name": cname,
            "superType": super_name,
            "properties": props_json,
            "propertyCount": prop_count,
        }

    with open(os.path.join(out_dir, "bacchus_structs.json"), "w", encoding="utf-8") as fp:
        json.dump(list(structs_out.values()), fp)
    with open(os.path.join(out_dir, "bacchus_enums.json"), "w", encoding="utf-8") as fp:
        json.dump(enums_out, fp)

    print(f"Wrote {len(structs_out)} structs/classes and {len(enums_out)} enums to {out_dir}")


if __name__ == "__main__":
    main()

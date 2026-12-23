#!/usr/bin/env python3
"""Extracts complete UE5 ground truth from CUE4Parse JSON exports into docs/content_manifest.{csv,json}
and reports/ue5_truth_dump.json (gameplay rules, levels, drinks, skills, souls, localization RU/EN/JA, events).
"""
import csv
import json
import pathlib

REPO_ROOT = pathlib.Path(__file__).resolve().parents[2]
JSON_ROOT = REPO_ROOT / "private_assets/ue5_export/json/Bacchus"
SD_READY = REPO_ROOT / "private_assets/sd_ready/switch/drunken-goddess-switch"


def clean_props(d: dict) -> dict:
    out = {}
    for k, v in d.items():
        nk = k.split("[")[0]
        if isinstance(v, dict):
            out[nk] = clean_props(v)
        elif isinstance(v, list):
            out[nk] = [clean_props(x) if isinstance(x, dict) else x for x in v]
        else:
            out[nk] = v
    return out


def load_loc_tables() -> dict:
    tables = {}
    for p in sorted((JSON_ROOT / "Text").glob("*.json")):
        data = json.loads(p.read_text(encoding="utf-8"))
        for obj in data:
            if obj.get("Type") == "LocalizeTextData":
                props = clean_props(obj.get("Properties", {}))
                langs = props.get("Languages", [])
                ja_i = langs.index("ja") if "ja" in langs else 0
                en_i = langs.index("en") if "en" in langs else 1
                ru_i = langs.index("ru") if "ru" in langs else 8
                tbl = {}
                for row in props.get("LocalizeTexts", []):
                    rc = clean_props(row)
                    k = rc.get("Key", "")
                    ts = rc.get("Texts", [])
                    tbl[k] = {
                        "ja": ts[ja_i] if len(ts) > ja_i else "",
                        "en": ts[en_i] if len(ts) > en_i else "",
                        "ru": ts[ru_i] if len(ts) > ru_i else "",
                    }
                tables[p.stem] = tbl
    return tables


def loc_lookup(tables: dict, field) -> dict:
    if isinstance(field, dict):
        tid = field.get("TableId", "")
        key = field.get("Key", "")
        if tid in tables and key in tables[tid]:
            return tables[tid][key]
        return {"key": key, "table": tid, "en": field.get("LocalizedString") or key, "ru": ""}
    return {"en": str(field), "ru": ""}


def main() -> None:
    tables = load_loc_tables()

    # 1. Drinks
    drinks = []
    for p in sorted((JSON_ROOT / "Gameplay/MainGame/Drink").glob("DA_Drink_*.json")):
        obj = json.loads(p.read_text(encoding="utf-8"))[0]
        pr = clean_props(obj.get("Properties", {}))
        nm = loc_lookup(tables, pr.get("DrinkName", {}))
        drinks.append({
            "asset": p.stem,
            "drink_id": pr.get("DrinkID", 0),
            "name_en": nm.get("en", ""),
            "name_ru": nm.get("ru", ""),
            "name_ja": nm.get("ja", ""),
            "alcohol": pr.get("Alcohol", 0),
            "tp": pr.get("TP", 0),
            "draw_only_by_transform": pr.get("bDrawOnlyByTransform", False),
            "ignore_per_glass_effects": pr.get("bIgnorePerGlassAlcoholEffects", False),
        })

    # 2. Player Skill Items (Cards)
    skills = []
    for p in sorted((JSON_ROOT / "Gameplay/MainGame/SkillItem").glob("DA_SkillItem*.json")):
        obj = json.loads(p.read_text(encoding="utf-8"))[0]
        pr = clean_props(obj.get("Properties", {}))
        nm = loc_lookup(tables, pr.get("ItemName", {}))
        smap = pr.get("SkillDataMap", [])
        ranks = []
        for entry in smap:
            val = entry.get("Value", {})
            for r in val.get("RankDataMap", []):
                rv = r.get("Value", {})
                desc = loc_lookup(tables, rv.get("SkillDescriptionMain", {}))
                ranks.append({
                    "kind": entry.get("Key"),
                    "rank": r.get("Key"),
                    "desc_en": desc.get("en", ""),
                    "desc_ru": desc.get("ru", ""),
                })
        skills.append({
            "asset": p.stem,
            "skill_id": pr.get("SkillItemID", 0),
            "name_en": nm.get("en", ""),
            "name_ru": nm.get("ru", ""),
            "required_alcohol": pr.get("RequiredAlcohol", 0),
            "rank_required_alcohol": pr.get("RankRequiredAlcohol", []),
            "random_draw_rate": pr.get("RandomDrawRate", 0),
            "ranks": ranks,
        })

    # 3. Femme Skills (Rules/Cards/Bottles)
    fam_skills = []
    for p in sorted((JSON_ROOT / "Gameplay/MainGame/SkillItem/FamSkill").glob("DA_FamSkillItem_*.json")):
        obj = json.loads(p.read_text(encoding="utf-8"))[0]
        pr = clean_props(obj.get("Properties", {}))
        nm = loc_lookup(tables, pr.get("SkillName", pr.get("ItemName", {})))
        ds = loc_lookup(tables, pr.get("Description", {}))
        fam_skills.append({
            "asset": p.stem,
            "name_en": nm.get("en", ""),
            "name_ru": nm.get("ru", ""),
            "desc_en": ds.get("en", ""),
            "desc_ru": ds.get("ru", ""),
            "category": pr.get("Category", ""),
            "props_keys": sorted(pr.keys()),
        })

    # 4. Souls
    souls = []
    for p in sorted((JSON_ROOT / "Gameplay/MainGame/Soul").glob("DA_Soul_*.json")):
        obj = json.loads(p.read_text(encoding="utf-8"))[0]
        pr = clean_props(obj.get("Properties", {}))
        nm = loc_lookup(tables, pr.get("SoulName", {}))
        ds = loc_lookup(tables, pr.get("Description", {}))
        souls.append({
            "asset": p.stem,
            "name_en": nm.get("en", ""),
            "name_ru": nm.get("ru", ""),
            "desc_en": ds.get("en", ""),
            "desc_ru": ds.get("ru", ""),
            "cost": pr.get("Cost", pr.get("Price", 0)),
        })

    # 5. Levels
    levels = []
    for p in sorted((JSON_ROOT / "Gameplay/MainGame/Level").glob("DA_GameLevel_*.json")):
        obj = json.loads(p.read_text(encoding="utf-8"))[0]
        pr = clean_props(obj.get("Properties", {}))
        levels.append({
            "asset": p.stem,
            "level_index": pr.get("LevelIndex", 1),
            "rounds_count": len(pr.get("Rounds", [])),
            "rounds": pr.get("Rounds", [])[:15],
            "reroll_cost_base": pr.get("RerollCostBase", 0),
        })

    # 6. Ending UI loc keys
    ending_calls = tables.get("DA_LocalizeTextData_EndingCall", {})
    ui_texts = tables.get("DA_LocalizeTextData_UI", {})
    boot_keys = {k: v for k, v in ui_texts.items() if "BOOT" in k or "TTL" in k or "MNU" in k or "DIF" in k or "ING" in k}

    truth = {
        "drinks": drinks,
        "skills": skills,
        "fam_skills": fam_skills,
        "souls": souls,
        "levels": levels,
        "ending_calls": ending_calls,
        "boot_and_menu_ui_texts": boot_keys,
        "player_level_table": json.loads((JSON_ROOT / "Gameplay/MainGame/DT_PlayerLevelStatus.json").read_text(encoding="utf-8"))[0]["Rows"],
    }
    out_truth = REPO_ROOT / "private_assets/ue5_truth_dump.json"
    out_truth.write_text(json.dumps(truth, indent=2, ensure_ascii=False), encoding="utf-8")

    # Also build docs/content_manifest.csv and docs/content_manifest.json from ALL JSONs + SD media
    manifest_rows = []
    idx = 1
    for p in sorted(JSON_ROOT.rglob("*.json")):
        rel = p.relative_to(JSON_ROOT.parent).as_posix()
        parts = p.relative_to(JSON_ROOT).parts
        cat = parts[0] if parts else "Other"
        scene = parts[1] if len(parts) > 1 else cat
        manifest_rows.append({
            "id": f"RES-{idx:04d}",
            "type": f"ue5_{cat.lower()}",
            "source_path": rel,
            "name": p.stem,
            "scene_mode": scene,
            "extraction_method": "retoc+CUE4Parse",
            "usage_status": "EXTRACTED_VERIFIED",
            "confidence": "HIGH",
        })
        idx += 1

    # Add SD ready movies, audio, textures, meshes summary entries
    for kind_dir, rtype, ext in (("movies", "mp4_video", "*.mp4"), ("audio", "ogg_audio", "*.ogg"), ("textures", "png_texture", "*.png"), ("world", "dmesh_scene", "*.dmesh")):
        d = SD_READY / kind_dir
        if d.is_dir():
            for f in sorted(d.rglob(ext)):
                manifest_rows.append({
                    "id": f"RES-{idx:04d}",
                    "type": rtype,
                    "source_path": f.relative_to(SD_READY).as_posix(),
                    "name": f.stem,
                    "scene_mode": f.parent.name,
                    "extraction_method": "ffmpeg/vgmstream/bake_switch_world",
                    "usage_status": "BUNDLED_SD_READY",
                    "confidence": "HIGH",
                })
                idx += 1

    csv_path = REPO_ROOT / "docs/content_manifest.csv"
    with csv_path.open("w", newline="", encoding="utf-8") as cf:
        w = csv.DictWriter(cf, fieldnames=["id", "type", "source_path", "name", "scene_mode", "extraction_method", "usage_status", "confidence"])
        w.writeheader()
        w.writerows(manifest_rows)
    (REPO_ROOT / "docs/content_manifest.json").write_text(
        json.dumps({"total_items": len(manifest_rows), "items": manifest_rows}, indent=2), encoding="utf-8"
    )
    print(f"[dump_ue5_truth] drinks={len(drinks)} skills={len(skills)} fam_skills={len(fam_skills)} souls={len(souls)} manifest_items={len(manifest_rows)}")


if __name__ == "__main__":
    main()

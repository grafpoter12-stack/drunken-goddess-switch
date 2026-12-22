#!/usr/bin/env python3
"""
Merge all 17 DA_LocalizeTextData_*.json files into compact Switch localization
TSV files: loc/ru.tsv and loc/en.tsv (key<TAB>text, newlines escaped as \\n).
"""
import glob
import json
import os

SRC_DIR = "/home/magister_fyoda/drunken-goddess-switch/private_assets/extracted_text"
OUT_DIR = "/home/magister_fyoda/drunken-goddess-switch/private_assets/sd_ready/switch/drunken-goddess-switch/loc"


def clean_text(s):
    if not s:
        return ""
    return s.replace("\r\n", "\n").replace("\r", "\n").replace("\t", " ").replace("\n", "\\n").strip()


def main():
    os.makedirs(OUT_DIR, exist_ok=True)
    merged = {}
    for p in sorted(glob.glob(os.path.join(SRC_DIR, "DA_LocalizeTextData_*.json"))):
        data = json.load(open(p, encoding="utf-8"))
        for k, langs in data.items():
            if isinstance(langs, dict):
                merged[k] = langs

    for lang in ("ru", "en"):
        out_path = os.path.join(OUT_DIR, f"{lang}.tsv")
        with open(out_path, "w", encoding="utf-8") as fp:
            for k in sorted(merged.keys()):
                txt = clean_text(merged[k].get(lang) or merged[k].get("en") or "")
                if txt:
                    fp.write(f"{k}\t{txt}\n")
        print(f"[loc] Wrote {out_path} ({os.path.getsize(out_path)} bytes)")


if __name__ == "__main__":
    main()

#!/usr/bin/env python3
"""Unit tests for tools/asset_pipeline/inspect_and_pack.py."""
from __future__ import annotations

import json
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import inspect_and_pack as ip  # noqa: E402


class TestAssetPipeline(unittest.TestCase):
    def test_detects_synthetic_ue_layout(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            (root / "Engine" / "Binaries" / "Win64").mkdir(parents=True)
            (root / "Engine" / "Binaries" / "Win64" / "game.exe").write_bytes(b"MZ" + b"\x00" * 62)
            paks = root / "Game" / "Content" / "Paks"
            paks.mkdir(parents=True)
            (paks / "pakchunk0.pak").write_bytes(b"\x00" * 64 + ip.UE_PAK_FOOTER_MAGIC + b"\x00" * 40)
            (paks / "pakchunk0.utoc").write_bytes(b"-==--==--==--==-" + b"\x00" * 48)
            (root / "logo.png").write_bytes(b"\x89PNG\r\n\x1a\n" + b"\x00" * 32)
            (root / "sfx.wav").write_bytes(b"RIFF\x24\x00\x00\x00WAVEfmt ")
            (root / "music.ogg").write_bytes(b"OggS" + b"\x00" * 32)

            inv = ip.scan_directory(root)
            self.assertEqual(inv["file_count"], 6)
            self.assertEqual(inv["engine_detection"]["detected"], "unreal_engine")
            self.assertGreaterEqual(inv["engine_detection"]["confidence_score"], 6)

            by_path = {f["path"]: f["format"] for f in inv["files"]}
            self.assertEqual(by_path["Engine/Binaries/Win64/game.exe"], "pe_exe")
            self.assertEqual(by_path["Game/Content/Paks/pakchunk0.pak"], "ue_pak_archive")
            self.assertEqual(by_path["Game/Content/Paks/pakchunk0.utoc"], "ue_iostore_toc")
            self.assertEqual(by_path["logo.png"], "png_image")
            self.assertEqual(by_path["sfx.wav"], "wav_audio")
            self.assertEqual(by_path["music.ogg"], "ogg_container")

            out_manifest = root / "manifest.json"
            ip.write_runtime_manifest(inv, out_manifest)
            m = json.loads(out_manifest.read_text(encoding="utf-8"))
            self.assertEqual(m["mode"], "external_assets")
            self.assertEqual(len(m["entries"]), 3)

    def test_empty_directory_fallback(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            inv = ip.scan_directory(root)
            self.assertEqual(inv["file_count"], 0)
            self.assertEqual(inv["engine_detection"]["detected"], "unknown")
            out_manifest = root / "manifest.json"
            ip.write_runtime_manifest(inv, out_manifest)
            m = json.loads(out_manifest.read_text(encoding="utf-8"))
            self.assertEqual(m["mode"], "procedural_fallback")

    def test_detects_godot_pck(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            (root / "game.pck").write_bytes(b"GDPC" + b"\x00" * 40)
            inv = ip.scan_directory(root)
            self.assertEqual(inv["engine_detection"]["detected"], "godot")


if __name__ == "__main__":
    unittest.main()

#!/usr/bin/env python3
"""Self-test for Switch Evidence Intake & Differential QA Analyzer (TZ v4.1)."""
import json
import pathlib
import subprocess
import sys
import tempfile
import unittest

import cv2
import numpy as np

QA_DIR = pathlib.Path(__file__).resolve().parent
PYTHON = sys.executable


class QaHarnessTest(unittest.TestCase):
    def test_perspective_dewarp_and_diff_pipeline(self):
        with tempfile.TemporaryDirectory() as tmp:
            tmp_p = pathlib.Path(tmp)
            run_dir = tmp_p / "qa_run"
            (run_dir / "pc_keyframes").mkdir(parents=True)

            # 1) Create synthetic crisp 1280x720 PC reference frame with known UI box & text
            pc_img = np.zeros((720, 1280, 3), dtype=np.uint8)
            pc_img[:] = (22, 18, 28)
            cv2.rectangle(pc_img, (40, 40), (1240, 680), (160, 150, 170), 8)
            cv2.rectangle(pc_img, (440, 340), (840, 410), (120, 10, 210), -1)
            cv2.putText(pc_img, "DRUNKEN GODDESS", (290, 220), cv2.FONT_HERSHEY_SIMPLEX, 2.0, (220, 80, 255), 5)
            cv2.putText(pc_img, "NEW GAME", (530, 388), cv2.FONT_HERSHEY_SIMPLEX, 1.2, (255, 255, 255), 3)
            cv2.imwrite(str(run_dir / "pc_keyframes" / "CP-03_MAIN_TITLE.png"), pc_img)

            # 2) Simulate a phone photo of a tilted Switch screen on a dark desk
            canvas = np.full((1200, 1600, 3), (35, 32, 30), dtype=np.uint8)
            src_pts = np.array([[0, 0], [1279, 0], [1279, 719], [0, 719]], dtype=np.float32)
            dst_pts = np.array([[180, 240], [1410, 190], [1460, 960], [130, 910]], dtype=np.float32)
            M = cv2.getPerspectiveTransform(src_pts, dst_pts)
            warped = cv2.warpPerspective(pc_img, M, (1600, 1200))
            mask = np.zeros((1200, 1600), dtype=np.uint8)
            cv2.fillConvexPoly(mask, dst_pts.astype(np.int32), 255)
            canvas[mask > 0] = warped[mask > 0]
            photo_path = tmp_p / "phone_photo.jpg"
            cv2.imwrite(str(photo_path), canvas)

            # 3) Run switch_intake.py + diff_analyzer.py
            subprocess.run([
                PYTHON, str(QA_DIR / "switch_intake.py"),
                "--input", str(photo_path),
                "--out-dir", str(run_dir),
            ], check=True)
            subprocess.run([
                PYTHON, str(QA_DIR / "diff_analyzer.py"),
                "--run-dir", str(run_dir),
            ], check=True)

            manifest = json.loads((run_dir / "switch_intake_manifest.json").read_text(encoding="utf-8"))
            self.assertEqual(manifest["count"], 1)
            item = manifest["items"][0]
            self.assertEqual(item["warp_method"], "perspective_quad")
            self.assertEqual(item["matched_checkpoint"], "CP-03_MAIN_TITLE")
            self.assertTrue(item["quality"]["usable"])

            diff_rep = json.loads((run_dir / "state_diff.json").read_text(encoding="utf-8"))
            cp = diff_rep["checkpoints"][0]
            self.assertGreater(cp["metrics"]["ssim"], 0.65)
            self.assertTrue((run_dir / "report.html").is_file())
            self.assertTrue((run_dir / cp["side_by_side"]).is_file())
            self.assertTrue((run_dir / cp["heatmap"]).is_file())


if __name__ == "__main__":
    unittest.main(verbosity=2)

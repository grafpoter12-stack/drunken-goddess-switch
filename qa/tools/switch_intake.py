#!/usr/bin/env python3
"""Switch Evidence Intake Pipeline for TZ v4.1 Section 4.2.

Processes arbitrary photos, screenshots, or video recordings captured from a
physical Nintendo Switch (without any sysmodule or console daemon):
  1. Preserves originals untouched in switch_original_media/
  2. Applies EXIF transposition + automatic 4-corner perspective screen dewarp
     to 1280x720 in switch_normalized_media/
  3. Extracts motion/scene-change keyframes from videos into switch_keyframes/
  4. Evaluates blur (Laplacian variance), glare clipping, and FFT moire score
  5. Extracts OCR text via /usr/lib64/libtesseract.so.5.5 and suggests checkpoint
"""
import argparse
import ctypes
import hashlib
import json
import os
import pathlib
import re
import shutil
import subprocess
from typing import Optional

import cv2
import numpy as np
from PIL import Image, ImageOps


class TesseractOCR:
    def __init__(self, tessdata_dir: str = "/usr/share/tesseract/tessdata", lang: bytes = b"eng"):
        self.lib = None
        self.api = None
        lib_path = "/usr/lib64/libtesseract.so.5.5"
        if not os.path.exists(lib_path) or not os.path.exists(os.path.join(tessdata_dir, f"{lang.decode()}.traineddata")):
            return
        try:
            lib = ctypes.CDLL(lib_path)
            lib.TessBaseAPICreate.restype = ctypes.c_void_p
            lib.TessBaseAPIInit3.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_char_p]
            lib.TessBaseAPIInit3.restype = ctypes.c_int
            lib.TessBaseAPISetImage.argtypes = [
                ctypes.c_void_p, ctypes.POINTER(ctypes.c_ubyte),
                ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.c_int,
            ]
            lib.TessBaseAPIGetUTF8Text.argtypes = [ctypes.c_void_p]
            lib.TessBaseAPIGetUTF8Text.restype = ctypes.c_void_p
            lib.TessDeleteText.argtypes = [ctypes.c_void_p]
            lib.TessBaseAPIEnd.argtypes = [ctypes.c_void_p]
            lib.TessBaseAPIDelete.argtypes = [ctypes.c_void_p]

            api = lib.TessBaseAPICreate()
            if lib.TessBaseAPIInit3(api, tessdata_dir.encode(), lang) == 0:
                self.lib = lib
                self.api = api
        except Exception:
            self.lib = None
            self.api = None

    def read_text(self, bgr_img: np.ndarray) -> str:
        if not self.lib or not self.api:
            return ""
        gray = cv2.cvtColor(bgr_img, cv2.COLOR_BGR2GRAY)
        h, w = gray.shape
        buf = np.ascontiguousarray(gray, dtype=np.uint8)
        ptr = buf.ctypes.data_as(ctypes.POINTER(ctypes.c_ubyte))
        self.lib.TessBaseAPISetImage(self.api, ptr, w, h, 1, w)
        txt_ptr = self.lib.TessBaseAPIGetUTF8Text(self.api)
        if not txt_ptr:
            return ""
        txt = ctypes.cast(txt_ptr, ctypes.c_char_p).value.decode(errors="ignore")
        self.lib.TessDeleteText(txt_ptr)
        return " ".join(txt.split())

    def close(self):
        if self.lib and self.api:
            self.lib.TessBaseAPIEnd(self.api)
            self.lib.TessBaseAPIDelete(self.api)
            self.api = None


def order_quad_points(pts: np.ndarray) -> np.ndarray:
    rect = np.zeros((4, 2), dtype="float32")
    s = pts.sum(axis=1)
    rect[0] = pts[np.argmin(s)]
    rect[2] = pts[np.argmax(s)]
    diff = np.diff(pts, axis=1)
    rect[1] = pts[np.argmin(diff)]
    rect[3] = pts[np.argmax(diff)]
    return rect


def dewarp_or_fit_1280x720(bgr: np.ndarray) -> tuple[np.ndarray, str]:
    h, w = bgr.shape[:2]
    # Fast path if already exact Switch 720p/1080p clean digital screenshot
    if (w, h) in ((1280, 720), (1920, 1080)):
        out = cv2.resize(bgr, (1280, 720), interpolation=cv2.INTER_AREA) if w != 1280 else bgr.copy()
        return out, "direct_16_9"

    # Attempt 4-corner Switch screen detection on phone photo
    scale = 800.0 / max(w, h)
    small = cv2.resize(bgr, (int(w * scale), int(h * scale)))
    gray = cv2.GaussianBlur(cv2.cvtColor(small, cv2.COLOR_BGR2GRAY), (5, 5), 0)
    edges = cv2.Canny(gray, 40, 140)
    edges = cv2.dilate(edges, np.ones((3, 3), np.uint8), iterations=1)
    contours, _ = cv2.findContours(edges, cv2.RETR_EXTERNAL, cv2.CHAIN_APPROX_SIMPLE)
    contours = sorted(contours, key=cv2.contourArea, reverse=True)[:8]

    img_area = small.shape[0] * small.shape[1]
    for cnt in contours:
        area = cv2.contourArea(cnt)
        if area < 0.20 * img_area or area > 0.96 * img_area:
            continue
        peri = cv2.arcLength(cnt, True)
        approx = cv2.approxPolyDP(cnt, 0.03 * peri, True)
        if len(approx) == 4:
            quad = order_quad_points(approx.reshape(4, 2) / scale)
            qw = np.linalg.norm(quad[1] - quad[0])
            qh = np.linalg.norm(quad[3] - quad[0])
            if qh > 20 and 1.45 <= (qw / qh) <= 2.05:
                dst = np.array([[0, 0], [1279, 0], [1279, 719], [0, 719]], dtype="float32")
                M = cv2.getPerspectiveTransform(quad, dst)
                warped = cv2.warpPerspective(bgr, M, (1280, 720))
                return warped, "perspective_quad"

    # Fallback: letterbox/aspect-fit into 1280x720 without cropping content
    s = min(1280.0 / w, 720.0 / h)
    nw, nh = max(1, int(round(w * s))), max(1, int(round(h * s)))
    resized = cv2.resize(bgr, (nw, nh), interpolation=cv2.INTER_AREA)
    canvas = np.zeros((720, 1280, 3), dtype=np.uint8)
    ox, oy = (1280 - nw) // 2, (720 - nh) // 2
    canvas[oy : oy + nh, ox : ox + nw] = resized
    return canvas, "aspect_fit"


def assess_quality(bgr: np.ndarray) -> dict:
    gray = cv2.cvtColor(bgr, cv2.COLOR_BGR2GRAY)
    blur_var = float(cv2.Laplacian(gray, cv2.CV_64F).var())
    glare_ratio = float(np.mean(gray >= 250))
    # Periodic moire check in FFT outside DC neighborhood
    f = np.abs(np.fft.fftshift(np.fft.fft2(gray.astype(np.float32) - np.mean(gray))))
    cy, cx = f.shape[0] // 2, f.shape[1] // 2
    f[cy - 12 : cy + 12, cx - 12 : cx + 12] = 0.0
    moire_ratio = float(np.max(f) / (np.mean(f) + 1e-6))
    warnings = []
    if blur_var < 25.0:
        warnings.append("blur_high")
    if glare_ratio > 0.28:
        warnings.append("glare_clipping")
    if moire_ratio > 1200.0:
        warnings.append("moire_strong")
    return {
        "blur_laplacian_var": round(blur_var, 2),
        "glare_ratio": round(glare_ratio, 4),
        "moire_peak_ratio": round(moire_ratio, 2),
        "usable": len(warnings) == 0,
        "quality_warnings": warnings,
    }


def guess_checkpoint(ocr_text: str, filename: str) -> str:
    low = (ocr_text + " " + filename).lower()
    if "drunken goddess" in low or "new game" in low or "continue" in low or "ver.1" in low or "pandemonium" in low:
        return "CP-03_MAIN_TITLE"
    if "alcohol" in low or "disclaimer" in low or "toast" in low or "bar" in low:
        return "CP-01_BOOT_DISCLAIMER"
    if "skip" in low:
        return "CP-02_OPENING_SKIP"
    if "setting" in low or "volume" in low:
        return "CP-15_SETTINGS"
    if "ending" in low:
        return "CP-14_ENDING"
    return "UNKNOWN"


def sha256_path(p: pathlib.Path) -> str:
    h = hashlib.sha256()
    with p.open("rb") as f:
        while chunk := f.read(1024 * 1024):
            h.update(chunk)
    return h.hexdigest()


def load_image_exif_bgr(path: pathlib.Path) -> np.ndarray:
    im = ImageOps.exif_transpose(Image.open(path)).convert("RGB")
    arr = np.array(im)
    return cv2.cvtColor(arr, cv2.COLOR_RGB2BGR)


def main() -> None:
    p = argparse.ArgumentParser(description="Switch Evidence Intake Processor (TZ v4.1)")
    p.add_argument("--input", nargs="+", required=True, help="Photo/video files or directory")
    p.add_argument("--out-dir", required=True, help="Target QA run artifact directory")
    p.add_argument("--checkpoint", default="", help="Optional explicit checkpoint ID override")
    args = p.parse_args()

    out_dir = pathlib.Path(args.out_dir)
    orig_dir = out_dir / "switch_original_media"
    norm_dir = out_dir / "switch_normalized_media"
    kf_dir = out_dir / "switch_keyframes"
    for d in (orig_dir, norm_dir, kf_dir):
        d.mkdir(parents=True, exist_ok=True)

    inputs: list[pathlib.Path] = []
    for raw in args.input:
        rp = pathlib.Path(raw)
        if rp.is_dir():
            for child in sorted(rp.iterdir()):
                if child.is_file():
                    inputs.append(child)
        elif rp.is_file():
            inputs.append(rp)

    ocr = TesseractOCR()
    items = []
    try:
        for idx, src in enumerate(inputs):
            ext = src.suffix.lower()
            dst_orig = orig_dir / f"sw_{idx:03d}_{src.name}"
            shutil.copy2(src, dst_orig)
            sha = sha256_path(dst_orig)

            if ext in (".png", ".jpg", ".jpeg", ".webp", ".bmp"):
                bgr = load_image_exif_bgr(src)
                norm_bgr, warp_mode = dewarp_or_fit_1280x720(bgr)
                norm_path = norm_dir / f"sw_{idx:03d}_norm.png"
                cv2.imwrite(str(norm_path), norm_bgr)
                qual = assess_quality(norm_bgr)
                text = ocr.read_text(norm_bgr)
                ver_m = re.search(r"(v\d+\.\d+\.\d+\S*|1\.0\.\d+)", text, re.I)
                cp_guess = args.checkpoint or guess_checkpoint(text, src.name)
                kf_path = kf_dir / f"{cp_guess}__{idx:03d}.png"
                cv2.imwrite(str(kf_path), norm_bgr)
                items.append({
                    "id": f"SW-{idx:03d}",
                    "kind": "image",
                    "original": str(dst_orig),
                    "normalized": str(norm_path),
                    "keyframe": str(kf_path),
                    "sha256": sha,
                    "raw_resolution": f"{bgr.shape[1]}x{bgr.shape[0]}",
                    "warp_method": warp_mode,
                    "quality": qual,
                    "ocr_excerpt": text[:200],
                    "detected_version": ver_m.group(1) if ver_m else "",
                    "matched_checkpoint": cp_guess,
                })
            elif ext in (".mp4", ".mov", ".mkv", ".avi", ".webm"):
                cap = cv2.VideoCapture(str(src))
                fps = cap.get(cv2.CAP_PROP_FPS) or 30.0
                frames = int(cap.get(cv2.CAP_PROP_FRAME_COUNT) or 0)
                vw = int(cap.get(cv2.CAP_PROP_FRAME_WIDTH) or 0)
                vh = int(cap.get(cv2.CAP_PROP_FRAME_HEIGHT) or 0)
                prev_hist = None
                saved_kfs = []
                frame_i = 0
                step = max(1, int(round(fps * 0.5)))
                while True:
                    ok, fr = cap.read()
                    if not ok:
                        break
                    if frame_i % step == 0:
                        hsv = cv2.cvtColor(cv2.resize(fr, (320, 180)), cv2.COLOR_BGR2HSV)
                        hist = cv2.calcHist([hsv], [0, 1], None, [16, 16], [0, 180, 0, 256])
                        cv2.normalize(hist, hist)
                        diff = 1.0 if prev_hist is None else float(1.0 - cv2.compareHist(prev_hist, hist, cv2.HISTCMP_CORREL))
                        if prev_hist is None or diff > 0.08 or len(saved_kfs) < 12 and frame_i % (step * 4) == 0:
                            norm_bgr, warp_mode = dewarp_or_fit_1280x720(fr)
                            t_s = frame_i / fps
                            qual = assess_quality(norm_bgr)
                            text = ocr.read_text(norm_bgr)
                            cp_guess = args.checkpoint or guess_checkpoint(text, src.name)
                            kf_path = kf_dir / f"{cp_guess}__{idx:03d}_t{t_s:05.1f}s.png"
                            cv2.imwrite(str(kf_path), norm_bgr)
                            saved_kfs.append({
                                "t_sec": round(t_s, 2),
                                "path": str(kf_path),
                                "warp_method": warp_mode,
                                "quality": qual,
                                "ocr_excerpt": text[:160],
                                "matched_checkpoint": cp_guess,
                            })
                            prev_hist = hist
                    frame_i += 1
                cap.release()
                items.append({
                    "id": f"SW-{idx:03d}",
                    "kind": "video",
                    "original": str(dst_orig),
                    "sha256": sha,
                    "raw_resolution": f"{vw}x{vh}",
                    "fps": round(fps, 2),
                    "duration_sec": round(frames / fps, 2) if fps else 0.0,
                    "keyframes": saved_kfs,
                })
    finally:
        ocr.close()

    manifest = {"count": len(items), "items": items}
    (out_dir / "switch_intake_manifest.json").write_text(
        json.dumps(manifest, indent=2, ensure_ascii=False), encoding="utf-8"
    )
    print(f"[switch_intake] Processed {len(items)} media files into {out_dir}")


if __name__ == "__main__":
    main()

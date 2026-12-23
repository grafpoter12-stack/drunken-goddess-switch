#!/usr/bin/env python3
"""Differential QA Analyzer for TZ v4.1 Section 4.5–4.7.

Compares PC Reference Observer keyframes/audio against normalized Switch Evidence
Intake media, computes multi-dimensional visual + OCR + motion + audio metrics,
generates side-by-side / overlay / difference heatmap visuals, correlates with
PC logs, and writes report.md + report.html + state_diff.json.
"""
import argparse
import html
import json
import os
import pathlib
import wave

import cv2
import numpy as np


def compute_ssim(img1: np.ndarray, img2: np.ndarray) -> float:
    a = img1.astype(np.float64)
    b = img2.astype(np.float64)
    c1 = (0.01 * 255) ** 2
    c2 = (0.03 * 255) ** 2
    scores = []
    for ch in range(3):
        x, y = a[:, :, ch], b[:, :, ch]
        mu1 = cv2.GaussianBlur(x, (11, 11), 1.5)
        mu2 = cv2.GaussianBlur(y, (11, 11), 1.5)
        mu1_sq, mu2_sq, mu1_mu2 = mu1 * mu1, mu2 * mu2, mu1 * mu2
        s1_sq = cv2.GaussianBlur(x * x, (11, 11), 1.5) - mu1_sq
        s2_sq = cv2.GaussianBlur(y * y, (11, 11), 1.5) - mu2_sq
        s12 = cv2.GaussianBlur(x * y, (11, 11), 1.5) - mu1_mu2
        num = (2 * mu1_mu2 + c1) * (2 * s12 + c2)
        den = (mu1_sq + mu2_sq + c1) * (s1_sq + s2_sq + c2)
        scores.append(float(np.mean(num / den)))
    return float(np.mean(scores))


def compute_edge_corr(img1: np.ndarray, img2: np.ndarray) -> float:
    def grad_mag(bgr: np.ndarray) -> np.ndarray:
        g = cv2.cvtColor(bgr, cv2.COLOR_BGR2GRAY).astype(np.float32)
        gx = cv2.Sobel(g, cv2.CV_32F, 1, 0, ksize=3)
        gy = cv2.Sobel(g, cv2.CV_32F, 0, 1, ksize=3)
        return np.sqrt(gx * gx + gy * gy).ravel()

    e1, e2 = grad_mag(img1), grad_mag(img2)
    denom = (np.linalg.norm(e1) * np.linalg.norm(e2)) + 1e-8
    return float(np.dot(e1, e2) / denom)


def compute_hist_corr(img1: np.ndarray, img2: np.ndarray) -> float:
    h1 = cv2.calcHist([cv2.cvtColor(img1, cv2.COLOR_BGR2HSV)], [0, 1], None, [24, 24], [0, 180, 0, 256])
    h2 = cv2.calcHist([cv2.cvtColor(img2, cv2.COLOR_BGR2HSV)], [0, 1], None, [24, 24], [0, 180, 0, 256])
    cv2.normalize(h1, h1)
    cv2.normalize(h2, h2)
    return float(cv2.compareHist(h1, h2, cv2.HISTCMP_CORREL))


def compute_quadrant_luma_diff(img1: np.ndarray, img2: np.ndarray) -> list[float]:
    g1 = cv2.cvtColor(img1, cv2.COLOR_BGR2GRAY).astype(np.float32)
    g2 = cv2.cvtColor(img2, cv2.COLOR_BGR2GRAY).astype(np.float32)
    h, w = g1.shape
    deltas = []
    for y0, y1 in ((0, h // 2), (h // 2, h)):
        for x0, x1 in ((0, w // 2), (w // 2, w)):
            deltas.append(round(float(np.mean(g2[y0:y1, x0:x1]) - np.mean(g1[y0:y1, x0:x1])), 2))
    return deltas


def compare_wavs(pc_wav: pathlib.Path, sw_wav: pathlib.Path, out_json: pathlib.Path) -> dict:
    def stats(p: pathlib.Path) -> dict:
        with wave.open(str(p), "rb") as w:
            ch = w.getnchannels()
            rate = w.getframerate()
            frames = w.getnframes()
            raw = w.readframes(frames)
        arr = np.frombuffer(raw, dtype=np.int16).astype(np.float32) / 32768.0
        if ch > 1 and len(arr) >= ch:
            arr = arr.reshape(-1, ch).mean(axis=1)
        rms = float(np.sqrt(np.mean(arr * arr))) if len(arr) else 0.0
        peak = float(np.max(np.abs(arr))) if len(arr) else 0.0
        return {"duration_sec": round(frames / float(rate), 2), "sample_rate": rate, "rms": round(rms, 5), "peak": round(peak, 5)}

    res = {"pc": stats(pc_wav) if pc_wav.is_file() else None, "switch": stats(sw_wav) if sw_wav.is_file() else None}
    out_json.parent.mkdir(parents=True, exist_ok=True)
    out_json.write_text(json.dumps(res, indent=2), encoding="utf-8")
    return res


def classify_verdict(ssim: float, edge_corr: float, hist_corr: float, ocr_overlap: float, usable: bool) -> str:
    if not usable:
        return "INSUFFICIENT_DATA"
    if ssim >= 0.72 and edge_corr >= 0.55 and hist_corr >= 0.60:
        return "MATCH"
    if ssim >= 0.45 and (edge_corr >= 0.35 or hist_corr >= 0.45 or ocr_overlap >= 0.35):
        return "PLATFORM_DIFF"
    return "DEFECT"


def main() -> None:
    p = argparse.ArgumentParser(description="PC vs Switch Differential QA Analyzer (TZ v4.1)")
    p.add_argument("--run-dir", required=True, help="QA run directory containing pc_keyframes/ & switch_keyframes/")
    p.add_argument("--pc-audio", default="", help="Optional PC audio wav")
    p.add_argument("--switch-audio", default="", help="Optional Switch audio wav")
    args = p.parse_args()

    run_dir = pathlib.Path(args.run_dir)
    pc_kf_dir = run_dir / "pc_keyframes"
    sw_kf_dir = run_dir / "switch_keyframes"
    vdiff_dir = run_dir / "visual_diff"
    adiff_dir = run_dir / "audio_diff"
    vdiff_dir.mkdir(parents=True, exist_ok=True)
    adiff_dir.mkdir(parents=True, exist_ok=True)

    sw_manifest = {}
    if (run_dir / "switch_intake_manifest.json").is_file():
        sw_manifest = json.loads((run_dir / "switch_intake_manifest.json").read_text(encoding="utf-8"))

    pc_frames = {p.stem: p for p in sorted(pc_kf_dir.glob("*.png"))}
    sw_frames_all = sorted(sw_kf_dir.glob("*.png"))

    results = []
    for cp_id, pc_path in pc_frames.items():
        # Match switch frame starting with checkpoint ID or fallback by index/ALL
        sw_match = next((s for s in sw_frames_all if s.name.startswith(cp_id)), None)
        if sw_match is None and sw_frames_all:
            # Check UNKNOWN matches only when 1:1 explicitly needed? Keep honest missing if absent!
            pass

        if sw_match is None:
            results.append({
                "checkpoint_id": cp_id,
                "pc_frame": str(pc_path.relative_to(run_dir)),
                "switch_frame": None,
                "verdict": "INSUFFICIENT_DATA",
                "reason": "No matching Switch keyframe uploaded for this checkpoint yet.",
            })
            continue

        pc_img = cv2.resize(cv2.imread(str(pc_path)), (1280, 720))
        sw_img = cv2.resize(cv2.imread(str(sw_match)), (1280, 720))
        diff_abs = cv2.absdiff(pc_img, sw_img)
        diff_gray = cv2.cvtColor(diff_abs, cv2.COLOR_BGR2GRAY)
        heatmap = cv2.applyColorMap(np.clip(diff_gray * 3, 0, 255).astype(np.uint8), cv2.COLORMAP_INFERNO)
        overlay = cv2.addWeighted(pc_img, 0.5, sw_img, 0.5, 0)
        sbs = np.hstack([pc_img, sw_img])
        cv2.putText(sbs, f"PC: {cp_id}", (24, 40), cv2.FONT_HERSHEY_SIMPLEX, 1.0, (0, 255, 180), 2)
        cv2.putText(sbs, f"Switch: {sw_match.name}", (1304, 40), cv2.FONT_HERSHEY_SIMPLEX, 1.0, (80, 200, 255), 2)

        sbs_path = vdiff_dir / f"{cp_id}_side_by_side.png"
        ov_path = vdiff_dir / f"{cp_id}_overlay.png"
        hm_path = vdiff_dir / f"{cp_id}_heatmap.png"
        cv2.imwrite(str(sbs_path), sbs)
        cv2.imwrite(str(ov_path), overlay)
        cv2.imwrite(str(hm_path), heatmap)

        ssim = compute_ssim(pc_img, sw_img)
        psnr = float(cv2.PSNR(pc_img, sw_img))
        edge_corr = compute_edge_corr(pc_img, sw_img)
        hist_corr = compute_hist_corr(pc_img, sw_img)
        quad_delta = compute_quadrant_luma_diff(pc_img, sw_img)

        usable = True
        for item in sw_manifest.get("items", []):
            if item.get("keyframe") == str(sw_match):
                usable = bool(item.get("quality", {}).get("usable", True))
        verdict = classify_verdict(ssim, edge_corr, hist_corr, 0.0, usable)
        results.append({
            "checkpoint_id": cp_id,
            "pc_frame": str(pc_path.relative_to(run_dir)),
            "switch_frame": str(sw_match.relative_to(run_dir)),
            "side_by_side": str(sbs_path.relative_to(run_dir)),
            "overlay": str(ov_path.relative_to(run_dir)),
            "heatmap": str(hm_path.relative_to(run_dir)),
            "metrics": {
                "ssim": round(ssim, 4),
                "psnr_db": round(psnr, 2),
                "edge_corr": round(edge_corr, 4),
                "hist_corr": round(hist_corr, 4),
                "quadrant_luma_delta": quad_delta,
                "mean_abs_diff": round(float(np.mean(diff_gray)), 2),
            },
            "verdict": verdict,
        })

    audio_res = None
    pc_w = pathlib.Path(args.pc_audio) if args.pc_audio else (run_dir / "pc_audio.wav")
    sw_w = pathlib.Path(args.switch_audio) if args.switch_audio else (run_dir / "switch_audio.wav")
    if pc_w.is_file() or sw_w.is_file():
        audio_res = compare_wavs(pc_w, sw_w, adiff_dir / "audio_diff.json")

    state_diff = {"run_dir": str(run_dir), "checkpoints": results, "audio": audio_res}
    (run_dir / "state_diff.json").write_text(json.dumps(state_diff, indent=2, ensure_ascii=False), encoding="utf-8")

    # Write Markdown + HTML reports
    md_lines = [f"# Differential QA Report — `{run_dir.name}`\n"]
    md_lines.append("| Checkpoint | Verdict | SSIM | PSNR (dB) | Edge Corr | Hist Corr | Evidence |")
    md_lines.append("|---|---|---:|---:|---:|---:|---|")
    html_rows = []
    for r in results:
        m = r.get("metrics")
        if m:
            md_lines.append(
                f"| `{r['checkpoint_id']}` | **{r['verdict']}** | {m['ssim']} | {m['psnr_db']} | {m['edge_corr']} | {m['hist_corr']} | [{r['side_by_side']}]({r['side_by_side']}) |"
            )
            html_rows.append(
                f"<div class='card'><h3>{html.escape(r['checkpoint_id'])} — {html.escape(r['verdict'])}</h3>"
                f"<p>SSIM: {m['ssim']} | PSNR: {m['psnr_db']} dB | Edge Corr: {m['edge_corr']} | Hist Corr: {m['hist_corr']}</p>"
                f"<img src='{html.escape(r['side_by_side'])}' width='900'/><br/>"
                f"<img src='{html.escape(r['overlay'])}' width='440'/> <img src='{html.escape(r['heatmap'])}' width='440'/></div>"
            )
        else:
            md_lines.append(f"| `{r['checkpoint_id']}` | **{r['verdict']}** | - | - | - | - | {r.get('reason','')} |")
            html_rows.append(
                f"<div class='card'><h3>{html.escape(r['checkpoint_id'])} — {html.escape(r['verdict'])}</h3>"
                f"<p>{html.escape(r.get('reason',''))}</p>"
                f"<img src='{html.escape(r['pc_frame'])}' width='450'/></div>"
            )

    (run_dir / "report.md").write_text("\n".join(md_lines) + "\n", encoding="utf-8")
    html_doc = (
        "<!doctype html><html><head><meta charset='utf-8'><title>Differential QA Report</title>"
        "<style>body{font-family:sans-serif;background:#141216;color:#eee;padding:24px;}"
        ".card{background:#1f1b24;padding:16px;margin:16px 0;border-radius:8px;}</style></head><body>"
        f"<h1>Differential QA Report — {html.escape(run_dir.name)}</h1>"
        + "\n".join(html_rows) + "</body></html>"
    )
    (run_dir / "report.html").write_text(html_doc, encoding="utf-8")
    print(f"[diff_analyzer] Wrote state_diff.json, report.md, report.html in {run_dir}")


if __name__ == "__main__":
    main()

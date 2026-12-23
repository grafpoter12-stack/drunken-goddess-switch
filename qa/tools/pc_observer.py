#!/usr/bin/env python3
"""Fedora PC Reference Observer for TZ v4.1 Section 4.1 & 4.7.

Launches the unmodified legal Windows/Proton UE5 build inside an isolated
headless Mutter compositor (`mutter --headless --virtual-monitor 1280x720`),
records video via PipeWire ScreenCast + audio via pw-record, drives reproducible
virtual inputs via org.gnome.Mutter.RemoteDesktop, collects /proc metrics,
loaded modules, Proton logs, UE5 Saved files, and Fedora user journal logs into:
  artifacts/qa/<scenario>/<run_id>/
"""
import argparse
import csv
import hashlib
import json
import os
import pathlib
import re
import shutil
import signal
import subprocess
import sys
import time

REPO_ROOT = pathlib.Path(__file__).resolve().parents[2]
GAME_EXE = pathlib.Path(
    "/home/magister_fyoda/.local/share/Steam/steamapps/common/"
    "PUKEY_GODDESS_SHOT_TRICK/PUKEY_GODDESS_SHOT_TRICK.exe"
)
SHIPPING_EXE = pathlib.Path(
    "/home/magister_fyoda/.local/share/Steam/steamapps/common/"
    "PUKEY_GODDESS_SHOT_TRICK/PUKEY_GODDESS_SHOT_TRICK/Binaries/Win64/"
    "PUKEY_GODDESS_SHOT_TRICK-Win64-Shipping.exe"
)
PROTON_BIN = pathlib.Path(
    "/home/magister_fyoda/.local/share/Steam/steamapps/common/Proton - Experimental/proton"
)
WINESERVER_BIN = pathlib.Path(
    "/home/magister_fyoda/.local/share/Steam/steamapps/common/Proton - Experimental/files/bin/wineserver"
)
COMPAT_DATA = pathlib.Path(
    "/home/magister_fyoda/.local/share/Steam/steamapps/compatdata/4150720"
)
UE_SAVED_DIR = (
    COMPAT_DATA
    / "pfx/drive_c/users/steamuser/AppData/Local/PUKEY_GODDESS_SHOT_TRICK/Saved"
)


def sha256_file(path: pathlib.Path) -> str:
    if not path.is_file():
        return "MISSING"
    h = hashlib.sha256()
    with path.open("rb") as f:
        while chunk := f.read(1024 * 1024):
            h.update(chunk)
    return h.hexdigest()


def sample_proc_stats(pid_filter=("pukey", "wine", "proton", "steam.exe")) -> tuple[list[dict], int, int]:
    procs = []
    shipping_pid = None
    total_rss_kb = 0
    try:
        out = subprocess.check_output(
            ["ps", "-eo", "pid=,ppid=,rss=,vsz=,nlwp=,comm=,args="],
            text=True,
            stderr=subprocess.DEVNULL,
        )
    except Exception:
        return procs, 0, 0

    for line in out.splitlines():
        parts = line.strip().split(None, 6)
        if len(parts) < 6:
            continue
        pid_s, ppid_s, rss_s, vsz_s, nlwp_s, comm = parts[:6]
        args = parts[6] if len(parts) > 6 else comm
        low = (comm + " " + args).lower()
        if any(k in low for k in pid_filter):
            pid = int(pid_s)
            rss = int(rss_s)
            fd_count = 0
            fd_dir = pathlib.Path(f"/proc/{pid}/fd")
            try:
                fd_count = len(list(fd_dir.iterdir()))
            except Exception:
                pass
            procs.append(
                {
                    "pid": pid,
                    "ppid": int(ppid_s),
                    "rss_kb": rss,
                    "vsz_kb": int(vsz_s),
                    "threads": int(nlwp_s),
                    "comm": comm,
                    "args_redacted": re.sub(r"(token|key|password|secret)=[^ ]+", r"\1=***", args[:220], flags=re.I),
                    "fd_count": fd_count,
                }
            )
            if "win64-shipping" in low or "pukey_goddess_s" in comm.lower():
                total_rss_kb = max(total_rss_kb, rss)
                shipping_pid = pid
    return procs, total_rss_kb, shipping_pid or 0


def collect_loaded_modules(pid: int) -> list[str]:
    if not pid:
        return []
    maps_path = pathlib.Path(f"/proc/{pid}/maps")
    seen = set()
    try:
        for line in maps_path.read_text(errors="ignore").splitlines():
            cols = line.split()
            if len(cols) >= 6 and ("/" in cols[5] or "\\" in cols[5]):
                p = cols[5]
                if any(ext in p.lower() for ext in (".dll", ".exe", ".so")):
                    seen.add(p)
    except Exception:
        pass
    return sorted(seen)


def collect_open_files(pid: int) -> list[str]:
    if not pid:
        return []
    res = []
    fd_dir = pathlib.Path(f"/proc/{pid}/fd")
    try:
        for fd in fd_dir.iterdir():
            try:
                tgt = os.readlink(fd)
                if "pukey" in tgt.lower() or "bacchus" in tgt.lower() or "saved" in tgt.lower() or "dxvk" in tgt.lower():
                    res.append(tgt)
            except Exception:
                pass
    except Exception:
        pass
    return sorted(set(res))


def get_active_game_window() -> str:
    try:
        import ctypes

        x11 = ctypes.CDLL("libX11.so.6")
        x11.XOpenDisplay.restype = ctypes.c_void_p
        x11.XCloseDisplay.argtypes = [ctypes.c_void_p]
        x11.XDefaultRootWindow.argtypes = [ctypes.c_void_p]
        x11.XDefaultRootWindow.restype = ctypes.c_ulong
        x11.XFetchName.argtypes = [ctypes.c_void_p, ctypes.c_ulong, ctypes.POINTER(ctypes.c_char_p)]
        x11.XQueryTree.argtypes = [
            ctypes.c_void_p, ctypes.c_ulong, ctypes.POINTER(ctypes.c_ulong),
            ctypes.POINTER(ctypes.c_ulong), ctypes.POINTER(ctypes.POINTER(ctypes.c_ulong)),
            ctypes.POINTER(ctypes.c_uint),
        ]
        d = x11.XOpenDisplay(None)
        if not d:
            return ""
        root = x11.XDefaultRootWindow(d)
        rr, pr = ctypes.c_ulong(), ctypes.c_ulong()
        ch = ctypes.POINTER(ctypes.c_ulong)()
        n = ctypes.c_uint()
        found = ""
        if x11.XQueryTree(d, root, ctypes.byref(rr), ctypes.byref(pr), ctypes.byref(ch), ctypes.byref(n)):
            for i in range(n.value):
                nm = ctypes.c_char_p()
                if x11.XFetchName(d, ch[i], ctypes.byref(nm)) and nm.value:
                    s = nm.value.decode(errors="ignore")
                    if "drunken goddess" in s.lower() or "pukey" in s.lower():
                        found = s
        x11.XCloseDisplay(d)
        return found
    except Exception:
        return ""


def parse_proton_file_events(proton_log: pathlib.Path, out_jsonl: pathlib.Path) -> int:
    count = 0
    if not proton_log.is_file():
        return 0
    with proton_log.open("r", errors="ignore") as f, out_jsonl.open("w", encoding="utf-8") as out:
        for line in f:
            if any(k in line for k in ("loaddll:", "Electra", "err:winediag", "Steam", "vulkan", "dxvk", "GameOver")):
                rec = {"source": "proton_log", "raw": line.strip()[:300]}
                out.write(json.dumps(rec, ensure_ascii=False) + "\n")
                count += 1
    return count


def run_inside_mutter(args: argparse.Namespace) -> None:
    import gi

    gi.require_version("Gio", "2.0")
    from gi.repository import Gio, GLib

    scenario = json.loads(pathlib.Path(args.scenario).read_text(encoding="utf-8"))
    out_dir = pathlib.Path(args.out_dir)
    for sub in ("pc_ue_logs", "pc_system_logs", "pc_keyframes"):
        (out_dir / sub).mkdir(parents=True, exist_ok=True)

    events_f = (out_dir / "pc_events.jsonl").open("w", encoding="utf-8")
    metrics_f = (out_dir / "pc_metrics.csv").open("w", newline="", encoding="utf-8")
    metrics_w = csv.writer(metrics_f)
    metrics_w.writerow(["t_sec", "shipping_pid", "rss_kb", "proc_count", "window_title"])

    def log_event(ev_type: str, t_sec: float, detail: dict):
        rec = {"t_sec": round(t_sec, 3), "type": ev_type, **detail}
        events_f.write(json.dumps(rec, ensure_ascii=False) + "\n")
        events_f.flush()

    t_sys_start = time.strftime("%Y-%m-%d %H:%M:%S")
    loop = GLib.MainLoop()
    bus = Gio.bus_get_sync(Gio.BusType.SESSION, None)

    rd_sess = bus.call_sync(
        "org.gnome.Mutter.RemoteDesktop", "/org/gnome/Mutter/RemoteDesktop",
        "org.gnome.Mutter.RemoteDesktop", "CreateSession", None, None, 0, -1, None
    ).unpack()[0]
    rd_id = bus.call_sync(
        "org.gnome.Mutter.RemoteDesktop", rd_sess,
        "org.freedesktop.DBus.Properties", "Get",
        GLib.Variant("(ss)", ("org.gnome.Mutter.RemoteDesktop.Session", "SessionId")),
        None, 0, -1, None
    ).unpack()[0]
    sc_sess = bus.call_sync(
        "org.gnome.Mutter.ScreenCast", "/org/gnome/Mutter/ScreenCast",
        "org.gnome.Mutter.ScreenCast", "CreateSession",
        GLib.Variant("(a{sv})", ({"remote-desktop-session-id": GLib.Variant("s", rd_id)},)),
        None, 0, -1, None
    ).unpack()[0]
    stream_path = bus.call_sync(
        "org.gnome.Mutter.ScreenCast", sc_sess,
        "org.gnome.Mutter.ScreenCast.Session", "RecordMonitor",
        GLib.Variant("(sa{sv})", ("Meta-0", {"cursor-mode": GLib.Variant("u", 1)})),
        None, 0, -1, None
    ).unpack()[0]

    node_holder = {}

    def on_pw(c, s, p, i, sig, params, *a):
        node_holder["id"] = params.unpack()[0]
        loop.quit()

    sub = bus.signal_subscribe(
        "org.gnome.Mutter.ScreenCast", "org.gnome.Mutter.ScreenCast.Stream",
        "PipeWireStreamAdded", stream_path, None, 0, on_pw
    )
    bus.call_sync(
        "org.gnome.Mutter.RemoteDesktop", rd_sess,
        "org.gnome.Mutter.RemoteDesktop.Session", "Start", None, None, 0, -1, None
    )
    GLib.timeout_add_seconds(5, lambda: loop.quit() or False)
    loop.run()
    bus.signal_unsubscribe(sub)
    nid = node_holder["id"]

    mkv_path = out_dir / "pc_capture_raw.mkv"
    mp4_path = out_dir / "pc_capture.mp4"
    wav_path = out_dir / "pc_audio.wav"

    gst_proc = subprocess.Popen(
        [
            "gst-launch-1.0", "-e", "pipewiresrc", f"path={nid}", "do-timestamp=true", "!",
            "videoconvert", "!", "videorate", "!", "video/x-raw,format=I420,framerate=15/1", "!",
            "vp8enc", "deadline=1", "cpu-used=8", "target-bitrate=2500000", "!",
            "matroskamux", "!", "filesink", f"location={mkv_path}",
        ],
        stdout=(out_dir / "pc_system_logs/gst_video.log").open("w"),
        stderr=subprocess.STDOUT,
    )

    audio_proc = subprocess.Popen(
        [
            "pw-record", "--rate=48000", "--channels=2", "--format=s16",
            "--target=alsa_output.pci-0000_00_1f.3.analog-stereo.monitor",
            str(wav_path),
        ],
        stdout=(out_dir / "pc_system_logs/pw_audio.log").open("w"),
        stderr=subprocess.STDOUT,
    )

    env = os.environ.copy()
    env["STEAM_COMPAT_CLIENT_INSTALL_PATH"] = "/home/magister_fyoda/.local/share/Steam"
    env["STEAM_COMPAT_DATA_PATH"] = str(COMPAT_DATA)
    env["SteamAppId"] = "4150720"
    env["SteamGameId"] = "4150720"
    if args.profile == "traced":
        env["PROTON_LOG"] = "1"
        env["PROTON_LOG_DIR"] = str(out_dir / "pc_system_logs")

    t0 = time.monotonic()
    extra_args = scenario.get("launch_args", ["-windowed", "-ResX=1280", "-ResY=720"])
    if args.culture:
        extra_args = extra_args + [f"-culture={args.culture}"]

    game_cmd = [str(PROTON_BIN), "waitforexitandrun", str(GAME_EXE), *extra_args]
    log_event("launch_pc", 0.0, {"profile": args.profile, "cmd": game_cmd})

    game_proc = subprocess.Popen(
        game_cmd,
        env=env,
        stdout=(out_dir / "pc_ue_logs/proton_stdout.log").open("w"),
        stderr=(out_dir / "pc_ue_logs/proton_stderr.log").open("w"),
    )

    def send_click(x: float, y: float, button: int = 272):
        bus.call_sync(
            "org.gnome.Mutter.RemoteDesktop", rd_sess,
            "org.gnome.Mutter.RemoteDesktop.Session", "NotifyPointerMotionAbsolute",
            GLib.Variant("(sdd)", (stream_path, float(x), float(y))), None, 0, -1, None
        )
        time.sleep(0.08)
        bus.call_sync(
            "org.gnome.Mutter.RemoteDesktop", rd_sess,
            "org.gnome.Mutter.RemoteDesktop.Session", "NotifyPointerButton",
            GLib.Variant("(ib)", (button, True)), None, 0, -1, None
        )
        time.sleep(0.12)
        bus.call_sync(
            "org.gnome.Mutter.RemoteDesktop", rd_sess,
            "org.gnome.Mutter.RemoteDesktop.Session", "NotifyPointerButton",
            GLib.Variant("(ib)", (button, False)), None, 0, -1, None
        )

    def send_key(keysym: int, hold_sec: float = 0.1):
        bus.call_sync(
            "org.gnome.Mutter.RemoteDesktop", rd_sess,
            "org.gnome.Mutter.RemoteDesktop.Session", "NotifyKeyboardKeysym",
            GLib.Variant("(ub)", (keysym, True)), None, 0, -1, None
        )
        time.sleep(hold_sec)
        bus.call_sync(
            "org.gnome.Mutter.RemoteDesktop", rd_sess,
            "org.gnome.Mutter.RemoteDesktop.Session", "NotifyKeyboardKeysym",
            GLib.Variant("(ub)", (keysym, False)), None, 0, -1, None
        )

    def send_move(x: float, y: float):
        bus.call_sync(
            "org.gnome.Mutter.RemoteDesktop", rd_sess,
            "org.gnome.Mutter.RemoteDesktop.Session", "NotifyPointerMotionAbsolute",
            GLib.Variant("(sdd)", (stream_path, float(x), float(y))), None, 0, -1, None
        )

    input_timeline = []
    checkpoints = []
    last_procs = []
    max_shipping_pid = 0
    observed_modules = []
    observed_files = set()

    steps = sorted(scenario.get("steps", []), key=lambda s: float(s.get("at_sec", 0.0)))
    step_idx = 0
    total_dur = float(scenario.get("duration_sec", 20.0))

    while True:
        now = time.monotonic() - t0
        if now >= total_dur:
            break

        while step_idx < len(steps) and now >= float(steps[step_idx]["at_sec"]):
            st = steps[step_idx]
            step_idx += 1
            act = st.get("action")
            if act == "click":
                send_click(st["x"], st["y"], int(st.get("button", 272)))
            elif act == "move":
                send_move(st["x"], st["y"])
            elif act == "key":
                send_key(int(str(st["keysym"]), 0), float(st.get("hold_sec", 0.1)))
            input_timeline.append({"t_sec": round(now, 3), **st})
            log_event("input", now, st)
            if "checkpoint_id" in st:
                checkpoints.append(
                    {
                        "id": st["checkpoint_id"],
                        "t_sec": round(now, 3),
                        "label": st.get("label", st["checkpoint_id"]),
                        "expected_ui": st.get("expected_ui", []),
                    }
                )
                log_event("checkpoint", now, checkpoints[-1])

        procs, rss_kb, ship_pid = sample_proc_stats()
        if procs:
            last_procs = procs
        if ship_pid:
            max_shipping_pid = ship_pid
            if args.profile == "traced" and not observed_modules:
                observed_modules = collect_loaded_modules(ship_pid)
            for fp in collect_open_files(ship_pid):
                observed_files.add(fp)
        win_title = get_active_game_window()
        metrics_w.writerow([f"{now:.2f}", ship_pid, rss_kb, len(procs), win_title])
        metrics_f.flush()
        time.sleep(0.5)

    # Record final checkpoint at end if none at end
    for cp in scenario.get("post_checkpoints", []):
        checkpoints.append(cp)

    # Clean shutdown
    subprocess.run(
        [str(WINESERVER_BIN), "-k"],
        env={**env, "WINEPREFIX": str(COMPAT_DATA / "pfx")},
        stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
    )
    game_proc.terminate()
    try:
        game_proc.wait(timeout=5)
    except Exception:
        game_proc.kill()

    audio_proc.send_signal(signal.SIGINT)
    try:
        audio_proc.wait(timeout=3)
    except Exception:
        audio_proc.kill()

    gst_proc.send_signal(signal.SIGINT)
    try:
        gst_proc.wait(timeout=5)
    except Exception:
        gst_proc.kill()

    try:
        bus.call_sync("org.gnome.Mutter.RemoteDesktop", rd_sess, "org.gnome.Mutter.RemoteDesktop.Session", "Stop", None, None, 0, -1, None)
    except Exception:
        pass

    events_f.close()
    metrics_f.close()

    # Transcode mkv -> mp4 (OpenH264 or MPEG4/VP8-in-MP4 fallback cleanly) + extract checkpoint PNGs
    if mkv_path.is_file() and mkv_path.stat().st_size > 0:
        subprocess.run(
            ["ffmpeg", "-y", "-hide_banner", "-loglevel", "error", "-i", str(mkv_path),
             "-c:v", "libopenh264", "-pix_fmt", "yuv420p", str(mp4_path)],
            check=False,
        )
        if not mp4_path.is_file() or mp4_path.stat().st_size == 0:
            shutil.copy2(mkv_path, out_dir / "pc_capture.mkv")
        src_vid = mp4_path if mp4_path.is_file() else mkv_path
        for cp in checkpoints:
            ts = float(cp.get("t_sec", 0.0))
            cp_id = cp["id"]
            png_out = out_dir / "pc_keyframes" / f"{cp_id}.png"
            subprocess.run(
                ["ffmpeg", "-y", "-hide_banner", "-loglevel", "error",
                 "-ss", f"{ts:.2f}", "-i", str(src_vid), "-frames:v", "1", "-update", "1", str(png_out)],
                check=False,
            )

    # Copy UE5 Saved tree + journalctl system logs
    if UE_SAVED_DIR.is_dir():
        dst_saved = out_dir / "pc_ue_logs/Saved"
        if dst_saved.exists():
            shutil.rmtree(dst_saved)
        shutil.copytree(UE_SAVED_DIR, dst_saved, ignore=shutil.ignore_patterns("*.bin", "*.lut"))

    try:
        j_out = subprocess.check_output(
            ["journalctl", "--user", "--since", t_sys_start, "--no-pager"],
            text=True, stderr=subprocess.DEVNULL,
        )
        (out_dir / "pc_system_logs/journal_user.log").write_text(j_out[-65536:], encoding="utf-8")
    except Exception:
        pass

    proton_log = out_dir / "pc_system_logs/steam-4150720.log"
    fa_count = parse_proton_file_events(proton_log, out_dir / "pc_file_access.jsonl")
    with (out_dir / "pc_file_access.jsonl").open("a", encoding="utf-8") as f:
        for p in sorted(observed_files):
            f.write(json.dumps({"source": "proc_fd", "path": p}) + "\n")

    (out_dir / "pc_process_tree.json").write_text(
        json.dumps(
            {
                "last_processes": last_procs,
                "shipping_pid": max_shipping_pid,
                "loaded_modules_count": len(observed_modules),
                "loaded_modules": observed_modules,
            },
            indent=2,
        ),
        encoding="utf-8",
    )
    (out_dir / "input_timeline.json").write_text(json.dumps(input_timeline, indent=2, ensure_ascii=False), encoding="utf-8")
    (out_dir / "checkpoints.json").write_text(json.dumps(checkpoints, indent=2, ensure_ascii=False), encoding="utf-8")
    (out_dir / "run_meta.json").write_text(
        json.dumps(
            {
                "scenario": scenario.get("id", out_dir.parent.name),
                "profile": args.profile,
                "culture": args.culture or "system",
                "game_exe_sha256": sha256_file(GAME_EXE),
                "shipping_exe_sha256": sha256_file(SHIPPING_EXE),
                "proton_version": (PROTON_BIN.parent / "version").read_text().strip() if (PROTON_BIN.parent / "version").is_file() else "unknown",
                "proton_log_events": fa_count,
                "open_files_sampled": len(observed_files),
            },
            indent=2, ensure_ascii=False,
        ),
        encoding="utf-8",
    )
    print(f"[pc_observer] DONE scenario={scenario.get('id')} profile={args.profile} out={out_dir}")


def main() -> None:
    p = argparse.ArgumentParser(description="Fedora PC Reference Observer (TZ v4.1)")
    p.add_argument("--scenario", required=True, help="Path to scenario JSON file")
    p.add_argument("--profile", choices=("baseline", "traced"), default="baseline")
    p.add_argument("--culture", default="", help="Optional UE5 culture override e.g. en, ru")
    p.add_argument("--run-id", default="", help="Optional run ID folder name")
    p.add_argument("--out-dir", default="", help="Internal/explicit output dir")
    p.add_argument("--inside-mutter", action="store_true", help=argparse.SUPPRESS)
    args = p.parse_args()

    scen_path = pathlib.Path(args.scenario).resolve()
    scen_data = json.loads(scen_path.read_text(encoding="utf-8"))
    scen_id = scen_data.get("id", scen_path.stem)
    run_id = args.run_id or f"{time.strftime('%Y%m%d_%H%M%S')}_{args.profile}"
    out_dir = pathlib.Path(args.out_dir) if args.out_dir else (REPO_ROOT / "artifacts/qa" / scen_id / run_id)
    out_dir.mkdir(parents=True, exist_ok=True)
    args.scenario = str(scen_path)
    args.out_dir = str(out_dir)

    if args.inside_mutter:
        run_inside_mutter(args)
        return

    cmd = [
        "dbus-run-session", "--", "mutter", "--headless", "--virtual-monitor", "1280x720", "--",
        "/usr/bin/python3", __file__,
        "--inside-mutter", "--scenario", str(scen_path),
        "--profile", args.profile, "--out-dir", str(out_dir),
    ]
    if args.culture:
        cmd.extend(["--culture", args.culture])
    subprocess.run(cmd, check=True)


if __name__ == "__main__":
    main()

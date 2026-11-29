"""Renders frames from preview/cinematic_preview.html with headless Edge or Chrome.

The preview has an export mode: ?export=scene:t1,t2|scene2:t3&w=WIDTH renders the
requested times synchronously and writes a JSON map of PNG data URLs into <pre id="out">.
This script reads that DOM dump and saves PNG mockups and GIF animation previews.

Usage:
  python export_frames.py mockups      -> mockups/*.png (1280x720)
  python export_frames.py gifs         -> animation_previews/*.gif (640x360)
  python export_frames.py shot SPEC OUTDIR [WIDTH]   -> arbitrary frames for checking
"""
import base64
import io
import json
import re
import subprocess
import sys
from pathlib import Path
from urllib.parse import quote

from PIL import Image

HERE = Path(__file__).resolve().parent
PKG = HERE.parents[1]
HTML = PKG / "preview/cinematic_preview.html"
BROWSERS = [
    r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe",
    r"C:\Program Files\Google\Chrome\Application\chrome.exe",
]


def browser() -> str:
    for b in BROWSERS:
        if Path(b).exists():
            return b
    raise SystemExit("No Edge or Chrome found")


def render(spec: str, width: int) -> dict:
    url = HTML.as_uri() + "?export=" + quote(spec, safe=":,|.-") + f"&w={width}"
    cmd = [browser(), "--headless=new", "--disable-gpu", "--hide-scrollbars",
           "--virtual-time-budget=60000", "--run-all-compositor-stages-before-draw",
           "--dump-dom", url]
    out = subprocess.run(cmd, capture_output=True, timeout=600).stdout.decode("utf-8", "replace")
    found = re.findall(r'<pre id="out">(\{.*?)</pre>', out, re.S)   # last match is the real output block
    if not found:
        raise SystemExit("export produced no output:\n" + out[-3000:])
    raw = found[-1].replace("&quot;", '"').replace("&amp;", "&")
    data = json.loads(raw)
    return {k: [Image.open(io.BytesIO(base64.b64decode(u.split(",", 1)[1]))).convert("RGB") for u in v]
            for k, v in data.items()}


MOCKUPS = {
    "main_menu.png": "menu:5.2",
    "mission_intelligence.png": "intel:3",
    "gameplay_hud.png": "hud:0:hs131-15",
    "gameplay_hud_alarm.png": "hud:0:alarm",
    "pause_screen.png": "pause:2:hs131-15",
    "victory_results.png": "victory:31",
    "defeat_results.png": "timeout:20",
    "elimination_results.png": "elimination:19",
}
# Extra stills of key cinematic moments
STILLS = {
    "opening_01_earth.png": "opening:4.2",
    "opening_02_acheron.png": "opening:10.4",
    "opening_03_chronos.png": "opening:16.4",
    "opening_04_transmission.png": "opening:24.2",
    "opening_05_promise.png": "opening:35.4",
    "opening_06_wraith.png": "opening:40.2",
    "docking_02_identity.png": "docking:7.3",
    "docking_03_aegis.png": "docking:8.7",
    "docking_04_emergency.png": "docking:18.6",
    "docking_05_clock.png": "docking:21.2",
    "victory_04_upload.png": "victory:12.9",
    "victory_05_message.png": "victory:21.4",
    "timeout_01_freeze.png": "timeout:2.0",
    "timeout_02_destruction.png": "timeout:6.4",
    "timeout_03_silence.png": "timeout:14.6",
    "elimination_03_pullback.png": "elimination:3.6",
    "elimination_05_unanswered.png": "elimination:12.6",
}


def times(a: float, b: float, fps: int) -> str:
    n = int(round((b - a) * fps))
    return ",".join(f"{a + i / fps:.3f}" for i in range(n))


# name: (scene, start, end, fps)
GIFS = {
    "black_hole_accretion_disk.gif": ("menu", 2.0, 8.0, 15),
    "starfield_parallax_gravity_pulse.gif": ("menu", 7.0, 12.0, 12),
    "nexus7_station_rotation.gif": ("opening", 13.0, 17.0, 12),
    "shuttle_approach_and_docking.gif": ("docking", 0.0, 4.4, 15),
    "docking_to_aegis_interception.gif": ("docking", 4.0, 10.6, 10),
    "airlock_opening.gif": ("victory", 0.0, 2.6, 15),
    "shuttle_departure.gif": ("victory", 2.2, 6.2, 15),
    "warp_jump.gif": ("victory", 5.8, 10.0, 15),
    "station_destruction.gif": ("timeout", 2.6, 9.0, 12),
    "communication_interference_waveform.gif": ("opening", 17.6, 26.4, 10),
    "elimination_transition.gif": ("elimination", 0.0, 7.0, 10),
    "hud_clock_handoff.gif": ("docking", 19.6, 24.0, 12),
}


def save_gif(frames, path: Path, fps: int):
    pal = [f.convert("P", palette=Image.ADAPTIVE, colors=128) for f in frames]
    pal[0].save(path, save_all=True, append_images=pal[1:], duration=int(1000 / fps), loop=0, optimize=True)


def main():
    mode = sys.argv[1] if len(sys.argv) > 1 else "mockups"
    if mode == "mockups":
        allspec = {**MOCKUPS, **STILLS}
        for i, (name, spec) in enumerate(allspec.items()):
            img = render(spec, 1280)
            frame = next(iter(img.values()))[0]
            folder = PKG / "mockups" if name in MOCKUPS else PKG / "mockups/cinematic_stills"
            folder.mkdir(parents=True, exist_ok=True)
            frame.save(folder / name)
            print("saved", folder / name)
    elif mode == "gifs":
        out = PKG / "animation_previews"
        out.mkdir(exist_ok=True)
        only = sys.argv[2:] or list(GIFS)
        for name in only:
            scene, a, b, fps = GIFS[name]
            frames = render(f"{scene}:{times(a, b, fps)}", 640)[scene]
            save_gif(frames, out / name, fps)
            print("saved", out / name, len(frames), "frames")
    elif mode == "shot":
        spec, outdir = sys.argv[2], Path(sys.argv[3])
        width = int(sys.argv[4]) if len(sys.argv) > 4 else 1280
        outdir.mkdir(parents=True, exist_ok=True)
        for key, frames in render(spec, width).items():
            for i, f in enumerate(frames):
                f.save(outdir / f"{key}_{i:02d}.png")
                print("saved", outdir / f"{key}_{i:02d}.png")


if __name__ == "__main__":
    main()

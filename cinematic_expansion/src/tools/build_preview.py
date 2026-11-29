"""Builds preview/cinematic_preview.html from the template.

Embeds the preview-only images as data URIs so the HTML is a single offline file:
  - cells_frame.jpg          representative Cells room frame (made by make_cells_frame.py)
  - assassin.png, assassin_death_1.png, assassin_death_2.png  existing character sprites
Run:  python build_preview.py
"""
import base64
from pathlib import Path

HERE = Path(__file__).resolve().parent
PKG = HERE.parents[1]                      # cinematic_expansion/
ART = PKG.parent                           # art_style_sample/


def data_uri(path: Path) -> str:
    mime = "image/jpeg" if path.suffix.lower() in (".jpg", ".jpeg") else "image/png"
    return f"data:{mime};base64," + base64.b64encode(path.read_bytes()).decode("ascii")


images = {
    "__CELLS__": HERE / "cells_frame.jpg",
    "__IDLE__": ART / "png/assassin.png",
    "__D1__": ART / "environment_expansion/png/animations/assassin/assassin_death_1.png",
    "__D2__": ART / "environment_expansion/png/animations/assassin/assassin_death_2.png",
}
html = (HERE / "cinematic_preview.template.html").read_text(encoding="utf-8")
for key, path in images.items():
    html = html.replace(f"'{key}'", f"'{data_uri(path)}'")
out = PKG / "preview/cinematic_preview.html"
out.write_text(html, encoding="utf-8")
print(f"wrote {out} ({out.stat().st_size // 1024} KB)")

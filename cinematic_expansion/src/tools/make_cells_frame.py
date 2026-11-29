"""Builds the preview-only representative gameplay frame (Cells room).

Source: environment_expansion/mockups/decorated_facility_preview.png (2400x1680, 48 px tiles).
Crop the top-left 853x480 source pixels (the Cells room), scale 1.5x to 1280x720
(the in-game 72 px tile scale), then paint over the baked-in player sprite with the
neighbouring floor tile so the preview can draw the idle and collapse frames itself.
Output is PREVIEW ONLY. The real game uses its own live gameplay frame.
"""
import sys
from pathlib import Path
from PIL import Image

root = Path(__file__).resolve().parents[3]  # art_style_sample/
src = root / "environment_expansion/mockups/decorated_facility_preview.png"
out = Path(sys.argv[1]) if len(sys.argv) > 1 else root / "cinematic_expansion/src/tools/cells_frame.jpg"
im = Image.open(src).convert("RGB").crop((0, 0, 853, 480)).resize((1280, 720), Image.LANCZOS)
tile = im.crop((360, 288, 432, 360))  # floor tile to the right of the player
im.paste(tile, (288, 288))
im.save(out, quality=88)
print("wrote", out)

# assets/

**This package needs no new runtime image assets.** Everything is drawn procedurally with ordinary
raylib calls (see `../src/raylib_reference/CinematicFX.h`). We decided against PNGs for each candidate:

| Candidate | Decision | Reason |
|---|---|---|
| Station silhouette | Procedural | Needs to rotate its ring, switch light colours (dock green to red, alarm) and scale from 30 to 100 px. A PNG would need several variants. |
| Shuttle silhouette | Procedural | 7 small polygons and a flickering flame; rotates and scales continuously. |
| Black hole and accretion disk | Procedural | The animation (orbiting particles, flare) is the point. A PNG cannot animate. |
| Earth, Kharon-IV | Procedural, optionally baked | Clipping and gradients are awkward in raylib. Render each one into a texture once at load time; see the guide §7. |
| Airlock door halves | Procedural | Flat rectangles and hazard stripes (about 30 small quads). |
| Glow textures | Not needed | `DrawCircleGradient` and vertex-coloured meshes cover every glow. |
| Communication interface | Procedural | Rectangles, lines and text. |

`space/`, `interface/` and `effects/` were in the requested layout and are left out on purpose. If the
team later bakes Earth or Kharon-IV into PNGs, put them in `assets/space/` and record each file's
size, transparency, pivot (centre) and intended scale here.

**Fonts:** none are included. See `../RAYLIB_IMPLEMENTATION_GUIDE.md` §8 for free OFL fonts to download and bundle.

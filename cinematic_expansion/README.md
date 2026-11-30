# Hunter's Assassin: Protocol Zero (cinematic expansion)

This package covers the story presentation, menus, transitions and endings for the C++17 / raylib 5.5
game. It is for design approval first, then for integration by Codex. Nothing here changes the existing
facility, characters or gameplay systems.

## Start here

1. **Watch it:** open `preview/cinematic_preview.html` in Edge or Chrome. It works offline as a single file.
   - Use the buttons along the top to pick a scene. Under the canvas: Play/Pause, Replay, Skip, a timeline scrubber, Speed, and "Chain scenes" (auto-advance: opening → menu → docking → gameplay).
   - The menu, Mission Intelligence, pause and results screens respond to the keyboard (arrows, W/S, Enter, Esc) and the mouse.
   - The **Gameplay HUD** scene is a small simulation:
     - both clocks run;
     - "Wrong answer" removes 15 s from the mission clock only;
     - "Pause (Esc)" freezes both clocks;
     - the three "End:" buttons play each ending with the real values from that run, so the results show "VALUES FROM THIS PREVIEW RUN" instead of "ILLUSTRATIVE VALUES".
2. **Read the story text:** `STORY_AND_DIALOGUE.md` has every on-screen line with its timing.
3. **Check the numbers:** `CINEMATIC_SPECIFICATIONS.md` has every timeline, coordinate, colour, easing curve, particle count and equation.
4. **Implement it:** `RAYLIB_IMPLEMENTATION_GUIDE.md` covers the state machine, clock rules, the frozen-frame technique, the canvas-to-raylib mapping, fonts, performance and the integration checklist.
   - `src/raylib_reference/` has compiled, working C++ for the reusable effects.

> This original cinematic reference preserves the four-minute prototype. The current game uses a six-minute mission and displays +7y 000d after 360 seconds of active gameplay.

## Contents

```
cinematic_expansion/
  README.md                        this file
  STORY_AND_DIALOGUE.md            all on-screen text, in order, with timings
  CINEMATIC_SPECIFICATIONS.md      exact visual specification of every scene and component
  RAYLIB_IMPLEMENTATION_GUIDE.md   how to build it in raylib without touching gameplay systems
  preview/
    cinematic_preview.html         PREVIEW ONLY. Interactive animated prototype (self-contained).
  mockups/                         PREVIEW ONLY. 1280x720 stills rendered from the prototype.
    main_menu.png  mission_intelligence.png  gameplay_hud.png  gameplay_hud_alarm.png
    pause_screen.png  victory_results.png  defeat_results.png  elimination_results.png
    cinematic_stills/              17 key moments from the cinematics
  animation_previews/              PREVIEW ONLY. 640x360 GIFs of each reusable effect
  assets/README.md                 why no new runtime PNGs are needed
  src/
    raylib_reference/              REFERENCE CODE (can be copied into the game)
      CinematicFX.h                header-only components: starfield, black hole, station, shuttle,
                                   comm panel, interference, warp, debris, Earth-time formatting
      demo_main.cpp                standalone demo (keys 1-4), --shots and --bench modes
      cinematic_demo.exe           the demo, built with w64devkit g++ and raylib 5.5
      shots/                       PNGs rendered by the real raylib build
      BENCHMARK.txt                measured frame times
    tools/                         BUILD TOOLS (not needed at runtime)
      cinematic_preview.template.html   preview source code (edit this, not preview/)
      build_preview.py             embeds images, writes preview/cinematic_preview.html
      export_frames.py             renders mockups and GIFs through headless Edge/Chrome
      make_cells_frame.py          makes the representative Cells room still from the facility mockup
      cells_frame.jpg              that still (preview only)
```

### Runtime vs preview-only

| Kind | Files | Ships with the game? |
|---|---|---|
| Runtime | Code based on `src/raylib_reference/CinematicFX.h`, plus fonts you download (guide §8) | Yes |
| Preview only | `preview/`, `mockups/`, `animation_previews/`, `src/tools/` | No. They are approval material; the game has no browser dependency. |

## Animation previews (GIFs)

| File | Shows |
|---|---|
| `black_hole_accretion_disk.gif` | Acheron: orbiting disk, lensed arch, photon ring |
| `starfield_parallax_gravity_pulse.gif` | 3-layer parallax and the subtle gravity pulse |
| `nexus7_station_rotation.gif` | Nexus-7 rotating ring, panels and navigation lights |
| `shuttle_approach_and_docking.gif` | Zoom to the station and the shuttle docking |
| `docking_to_aegis_interception.gif` | Docking readout, identity mismatch, Protocol Zero |
| `airlock_opening.gif` | Extraction airlock doors |
| `shuttle_departure.gif` | Curved departure with the engine trail |
| `warp_jump.gif` | Radial warp streaks and the controlled white-blue transition |
| `station_destruction.gif` | Explosion, debris spiralling into Acheron, disk flare |
| `communication_interference_waveform.gif` | Intercepted transmission: waveform, interference, signal lost |
| `elimination_transition.gif` | Frozen frame turns grey, vignette, pull-away |
| `hud_clock_handoff.gif` | 04:00 shrinks into the dual-clock HUD |

## Rebuilding

```
cd src/tools
python make_cells_frame.py        # only if the facility mockup changes
python build_preview.py           # after editing cinematic_preview.template.html
python export_frames.py mockups   # mockups/ and mockups/cinematic_stills/
python export_frames.py gifs      # animation_previews/
```

You need Python 3 with Pillow, and Microsoft Edge or Google Chrome (used headless).

## Licensing

| Item | Licence |
|---|---|
| All code and artwork in this package | Made for this project; the team may use and change it freely. |
| Character sprites (assassin idle and collapse frames) in the preview | The team's existing project artwork |
| Representative Cells room | Rendered from the team's existing facility mockup |
| Preview fonts (Segoe UI, Consolas) | Windows system fonts. Used only for viewing; **not** to be bundled. The guide lists free OFL replacements for the game. |

No third-party images, music or libraries are included.

## Fixed values

- **Mission:** 4:00.
- **Time dilation:** 1 local hour = 70 Earth years, so 7.1021 Earth days per second.
- **Full mission:** +4y 243d.

Every number in a results screen comes from the game at runtime. The preview's sample values are
labelled **ILLUSTRATIVE**.

## Scope

**Not covered here** (handled separately by the team): puzzles, passwords, Morse hints, research logs
and terminal interfaces. No new characters, enemies, flashlight or darkness systems, and no changes to
the facility or mechanics.

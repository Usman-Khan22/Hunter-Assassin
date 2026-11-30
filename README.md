# Hunter's Assassin: Protocol Zero

A 2D top-down stealth-action game and university Data Structures and Algorithms semester project, built with C++17 and raylib 5.5. Infiltrate a research station, evade its security forces, and recover a scientific breakthrough before the station purges itself.

## Story

In 2187, humanity is in crisis. At Nexus-7, a research station orbiting the black hole Acheron, Project Chronos records a breakthrough with Experiment 42. A researcher’s intercepted transmission draws operative Wraith to the station, while a message from his daughter gives the mission a personal cost. Near Acheron, one local hour corresponds to 70 Earth years. Every minute aboard Nexus-7 means more than a year has passed on Earth.

The game opens with an animated prologue and main menu. Mission Intelligence provides a briefing before docking. Extraction, purge timeout, and elimination lead to distinct cinematics and mission results.

## Mission and gameplay

1. Escape detention and explore the 50 × 35 facility. Collect both access cards to open restricted doors.
2. Solve the Temporal and Horizon scientific terminal puzzles to recover two authorization fragments. The fragments vary between runs. Optional Morse backup signals and four research logs provide clues and context.
3. Authenticate at Control and recover the Experiment 42 archive to authorize the final exit. Reach extraction before the purge to complete the mission.

- **Two clocks.** The local purge countdown starts at six minutes. The Earth-time HUD tracks the equivalent elapsed time, reaching seven Earth years after six minutes of active play. An incorrect terminal submission can cost up to 15 seconds from the purge countdown. The Earth clock measures actual active play. Pause freezes both clocks and gameplay. Reading a terminal or log keeps the mission running.
- **Stealth and combat.** Seven initial melee and laser guards patrol, investigate, chase, and return to their routes. Walls and solid props block sight. Full detection exposes Wraith, slowing movement, and can trigger an alarm that schedules a reinforcement. Rear knife attacks can eliminate a guard instantly. Side and front hits deal one damage. Wraith starts with three health points and has brief immunity after taking damage.
- **Abilities and navigation.** Invisibility and speed boost consume charges that can be replenished with pickups. The live minimap shows the facility, door states, terminals, exit, and player facing. F3 adds living guards and the camera viewport to the minimap, plus pathfinding diagnostics in the world view.
- **Presentation.** Character sprites animate movement, knife strikes, laser attacks, and deaths. The space cinematics use procedural starfields, lensing, accretion disks, shuttles, and transmission effects. Background music changes with the active scene, and the Morse receiver offers both visual pulses and synthesized tones.

### Controls

- **WASD** — Move. **Space** — Knife attack.
- **E** — Interact with a nearby door, terminal, log, or exit. Pickups are collected by approaching them.
- **Q** — Activate invisibility. **Left Shift** — Activate speed boost.
- **M** — Toggle the minimap. **F2** — Toggle audio mute. **F3** — Toggle debug information.
- **F1** — Open or replay the Morse backup signal where available. At a puzzle terminal, type an answer, use **Backspace** to edit, and press **Enter** or click **Verify** to submit.
- **Esc** — Close the active receiver or terminal, or open the pause menu during gameplay. **Space** or **Esc** skips cinematics.
- **Up/Down** or **W/S** — Navigate menus. **Enter** or a **mouse click** selects an option. **R** retries from the results screen.

## Data structures and algorithms

- **Implicit grid graph and occupancy.** The facility uses tiles indexed by row and column. A walkable tile has up to four orthogonal neighbors, computed as needed. Solid props, walls, and closed doors feed the same blocked-tile query used by collision, vision, and pathfinding. See [TileMap.h](src/TileMap.h) and [TileMap.cpp](src/TileMap.cpp).
- **Breadth-first search and custom FIFO queue.** For guard routing and startup reachability checks, BFS explores tiles in order of distance from the origin. The queue uses reusable vector-backed storage, with separate head and tail indices. The parent array also tracks discovery. Following those parents backward gives a shortest path in tile steps. A search takes O(width × height) time and space in the worst case. See [BfsPathfinder.cpp](src/BfsPathfinder.cpp), [Guard.cpp](src/Guard.cpp), and [Game.cpp](src/Game.cpp).
- **Custom hash table with separate chaining.** A flattened tile coordinate maps to a door record. The table takes the key modulo 17 to select a bucket, then follows a linked list to resolve collisions. Multiple tiles can refer to the same door state. See [DoorHash.h](src/DoorHash.h) and [TileMap.cpp](src/TileMap.cpp).
- **Custom binary min-heap.** A fixed array stores pending alarm expiry and reinforcement events. The earliest deadline stays at the root, with insertion order breaking ties. Peeking is O(1). Insertion and removal are O(log n). See [EventHeap.h](src/EventHeap.h) and [Game.cpp](src/Game.cpp).
- **Finite-state machines and spatial checks.** Guards switch among patrol, suspicion, chase, search, and return states. The screen state determines whether gameplay or a cinematic, menu, pause, or results screen updates. Vision combines a range and angle check with traversal of the grid cells crossed by the line of sight. See [Guard.cpp](src/Guard.cpp), [Cinematics.cpp](src/Cinematics.cpp), and [TileMap.cpp](src/TileMap.cpp).


## Technologies and dependencies

- **C++17 and raylib 5.5** for the Windows desktop game, including graphics, input, audio, and timing. The game opens at 1280 × 720 with a 60 FPS target.
- **MSYS2 MinGW-w64** provides `g++` and `gdb.exe`. The VS Code build links raylib and the Windows system libraries `opengl32`, `gdi32`, and `winmm`.
- **VS Code with Microsoft’s C/C++ extension** provides the F5 build and debug workflow. The checked-in CMake file is from the original prototype. Use the VS Code task for the current game.
- **Bundled assets** include maps, PNG artwork, fonts, and MP3 tracks. The Python asset generators and HTML cinematic preview are development references. Running the game requires neither Python nor a browser.

## Directory structure

```text
.vscode/                         Build task and GDB launch configuration
src/                             Game loop, gameplay, DSA, cinematics, and audio
assets/
  maps/                          Runtime facility grid and object placements
  png/                           Base tile, character, and object artwork
  environment_expansion/         Props, animations, effects, and placement data
  audio/                         Music and licensing notes
  fonts/                         Bundled fonts and licenses
  src/ and mockups/               Base asset generators and design previews
cinematic_expansion/             Story, visual references, and raylib effect demos
docs/                            Code walkthrough and facility design notes
maps/                            Original prototype test map
```

## Build and run with VS Code F5

1. Install VS Code and the Microsoft **C/C++** extension. Set up an MSYS2 MinGW-w64 toolchain with GCC and GDB. In a VS Code terminal, confirm `g++ --version` and `gdb --version` work and resolve to the intended toolchain.
2. Install or build raylib **5.5** for the same MinGW target. The checked-in task adds `D:/raylib/src` to both include and library search paths. Make the raylib headers and compiled library available there or in the toolchain’s default search paths.
3. Clone or extract the project with its `assets/` folder. Open the **project root** in VS Code, select **Run Hunter Assassin** in **Run and Debug**, and press **F5**. The **Build Raylib** task compiles the game and the debugger launches `game.exe` from the workspace root.
4. To build without launching, press **Ctrl+Shift+B** and run **Build Raylib**. To start the built game without debugging, run `.\game.exe` in PowerShell from the project root.

See [.vscode/tasks.json](.vscode/tasks.json) and [.vscode/launch.json](.vscode/launch.json) for the exact settings.

## Audio and asset credits

- **Cinematic music** — *Darkstar Rising – Cinematic / Gaming Soundscape*, by NaturesEye.
- **Gameplay music** — *Cinematic Space Atmosphere*, by Universfield.
- **Victory music** — *Event Horizon (30s)*, by Universfield. All three tracks are credited with source links and Pixabay Content License details in the [audio credits](assets/audio/LICENSES.md).
- **Morse audio** — The game synthesizes the 650 Hz dot and dash tones in [Audio.cpp](src/Audio.cpp).
- **Fonts** — Orbitron, Inter, and JetBrains Mono are bundled under the SIL Open Font License. See the [Orbitron](assets/fonts/licenses/orbitron-OFL.txt), [Inter](assets/fonts/licenses/inter-OFL.txt), and [JetBrains Mono](assets/fonts/licenses/jetbrainsmono-OFL.txt) license notices.
- **Visual assets** — Facility tiles, sprites, props, and effects are bundled in the project’s [base artwork](assets/png/) and [environment expansion](assets/environment_expansion/). The runtime space effects draw from the [cinematic reference package](cinematic_expansion/README.md) and are rendered in raylib by [CinematicFX.h](src/CinematicFX.h).

# Evolution Lab — Terminal MVP

A fully working, terminal-based artificial-life / evolution simulator written
in C++17. This is the **simulation engine + terminal UI** milestone; the
same engine is designed to be reused later by a graphical (SFML / ImGui /
Qt / web) front end without being rewritten.

## What it does

- Create custom species (Herbivore / Predator / Omnivore / Scavenger) with
  18 configurable genetic traits (speed, vision, metabolism, camouflage,
  disease resistance, etc.) that **actually drive behavior** — nothing is
  cosmetic.
- Organisms move, search for food and water, flee predators, hunt prey,
  get sick, reproduce (with genetic crossover + mutation), age, and die.
- An ASCII world grid shows terrain, water, food, and every living
  organism by its species symbol.
- Generations, births, deaths, mutations, predator kills, species
  emergence (via genetic divergence) and extinction are all tracked from
  real simulation state — never faked.
- Save/load experiments to plain-text files under `experiments/`.
- Ten ready-made environment presets (Food Scarcity, Predator Pressure,
  Disease Outbreak, etc.).

## Project layout

```
EvolutionLab/
├── CMakeLists.txt
├── README.md
├── src/
│   ├── main.cpp              # menu / terminal UI only
│   ├── simulation/           # World, Environment, Simulation (the engine)
│   ├── organisms/             # Organism, Genome, Species
│   ├── evolution/             # Mutation, Selection, Reproduction, EvolutionManager
│   ├── statistics/            # Statistics (computed, never faked)
│   └── data/                  # Experiment, SaveSystem (plain-text save/load)
└── experiments/               # saved .evo experiment files go here
```

`main.cpp` never contains simulation logic — it only calls into the modules
above and prints their state. This keeps the engine reusable by a future
graphical UI.

## Build (Linux / macOS)

```bash
cd EvolutionLab
mkdir build
cd build
cmake ..
cmake --build .
```

Run it with:

```bash
./EvolutionLab
```

## Build & run on Windows

With CMake + a compiler installed (e.g. Visual Studio's "Desktop
development with C++", or MinGW):

```powershell
cd EvolutionLab
mkdir build
cd build
cmake ..
cmake --build . --config Release
```

Then run the generated executable, e.g.:

```powershell
.\Release\EvolutionLab.exe
```

(with MinGW / Ninja generators it will simply be `.\EvolutionLab.exe` in
the `build` folder instead of `build\Release`).

## Quick start

1. Run the program.
2. Choose **1. Create New Experiment**.
3. Name it, pick a random or custom seed.
4. Configure the environment (or press `18` to accept the defaults, or
   `17` to apply a preset like "Predator Pressure").
5. Create one or more species, configuring genetics trait-by-trait (or
   skip to get randomized genetics).
6. Optionally add a dedicated predator species.
7. From the main menu, choose **5. Run Simulation** and pick a mode:
   - **Live** — keeps auto-advancing until you pause.
   - **Step** — one tick per ENTER, good for close observation.
   - **Generation** — runs until the generation counter increases.
   - **Behavior** — step mode with a live Behavior Monitor readout.
8. Use **7. Observe Organism**, **8. Species Database**, **9. Statistics**
   and **10. Event Log** to inspect what's happening.
9. **11. Save Experiment** writes a plain-text `.evo` file to
   `experiments/` that can be reloaded later with **2. Load Experiment**.

## Notes on design choices (MVP scope)

- Terrain/obstacles are procedurally generated per experiment (from the
  seed) rather than hand-authored maps; save/load restores the exact
  generated grid.
- Species "emergence" happens automatically when a large enough cluster of
  a species' population has genetically diverged past a threshold from
  that species' base genome — not on a fixed generation timer.
- The disease system is opt-in per experiment and spreads by proximity,
  modulated by each organism's Disease Resistance gene.
- This build intentionally has no graphics/rendering dependencies (no
  SFML, no ImGui) so the engine can be dropped into a graphical shell
  later with the interfaces in `simulation/`, `organisms/`, `evolution/`
  and `statistics/` reused as-is.

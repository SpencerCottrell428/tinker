# Kavan-Style Anti-Gravity Propulsion Simulator (C++)

A high-energy, gravity-defying particle propulsion simulation in modern C++ with SFML rendering.

This project is designed to feel cinematic and interactive: thousands of particles accelerate upward under anti-gravity, repel each other into fluid-like streams, and respond to mouse-driven attractor/repulsor fields in real time.

## Features

- **Anti-gravity field physics** with adjustable upward acceleration.
- **Pairwise particle repulsion** for emergent propulsion patterns.
- **Interactive control field**:
  - Left mouse = gravitic attractor well
  - Right mouse = anti-gravity pulse source
- **Cinematic additive rendering** with persistent trail layer.
- **Live HUD + tuning controls** to shape behavior while running.
- **Portable CMake build** that fetches SFML automatically.

## Controls

- `W / S` - Decrease / increase gravity (more negative = stronger anti-gravity)
- `A / D` - Decrease / increase repulsion strength
- `Q / E` - Decrease / increase turbulence
- `Mouse Left` - Attractor field
- `Mouse Right` - Repulsor pulse field
- `Esc` - Quit

## Build (macOS/Linux)

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/antigravity_sim
```

## Build (Windows, PowerShell)

```powershell
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
.\build\Release\antigravity_sim.exe
```

## Simulation Notes

The simulation combines:

1. **Global anti-gravity acceleration**: every particle gets an upward acceleration term.
2. **Short-range soft repulsion**: nearby particles push apart with distance-based falloff.
3. **Mouse-driven local fields**: user-injected attractor or repulsor forces shape coherent streams.
4. **Drag + boundary damping**: keeps the system stable and visually smooth.
5. **Low-amplitude turbulence**: introduces controlled randomness to avoid rigid symmetry.

The result is a stylized “propulsion lab” where field tuning creates dramatically different motion regimes: calm levitation, filament jets, turbulent thrusters, and bloom-like pressure bursts.

## Performance

- Default particle count: **1600**
- Target display style: **high FPS with VSync**
- If needed, reduce particle count in `src/main.cpp` (`Simulator sim(1600);`).

## Repository Usage

```bash
git clone https://github.com/colonel1223/tinker.git
cd tinker
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/antigravity_sim
```

## License

MIT (or your preferred license)

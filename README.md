# Anti-Gravity Propulsion Simulator (C++)

A cinematic, gravity-defying particle propulsion sandbox built with modern C++ and SFML.

The sim is designed for experimentation: tune anti-gravity, turbulence, and repulsion live; paint force fields with your mouse; switch visual modes; and push particle counts up/down in real time.

## Quick Start

### 1) Clone and run (fastest path)

```bash
git clone https://github.com/colonel1223/tinker.git
cd tinker
chmod +x quick_launch.sh
./quick_launch.sh
```

### 2) Run again later

From inside `tinker`:

```bash
./quick_launch.sh
```

`quick_launch.sh` automatically configures CMake, builds to `build/`, and launches `antigravity_sim`.

## Manual Build

### macOS / Linux

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/antigravity_sim
```

### Windows (PowerShell)

```powershell
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
.\build\Release\antigravity_sim.exe
```

## Interactive Controls

- `W / S` - stronger/weaker anti-gravity
- `A / D` - decrease/increase particle repulsion
- `Q / E` - decrease/increase turbulence
- `Mouse Left` - attractor well
- `Mouse Right` - repulsor field
- `Mouse Middle` - radial shockwave pulse
- `Space` - pause / resume
- `R` - reset to default scene
- `T` - cycle trail persistence
- `C` - toggle thermal/rainbow color mode
- `+ / -` - add/remove particles live
- `Esc` - quit

## Feature Highlights

- Real-time anti-gravity particle dynamics
- Short-range soft-body repulsion for fluid-like motion
- Interactive force-field sculpting with mouse input
- Additive glow rendering with persistent trails
- Live HUD telemetry (FPS, particle count, physics values)
- Runtime tuning for different motion regimes and visuals

## Physics Model

Each frame combines:

1. Global upward acceleration (anti-gravity)
2. Local pairwise repulsion with distance falloff
3. User-injected attractor/repulsor fields
4. Drag and wall damping for stability
5. Small stochastic turbulence for natural variation

This produces visually distinct behaviors from calm levitation to energetic propulsion plumes and turbulent blooms.

## Performance Notes

- Default particle count: `1600`
- VSync enabled for smooth output
- If needed, lower default particle count in `src/main.cpp`

## License

MIT 

Built By Spencer Cottrell 

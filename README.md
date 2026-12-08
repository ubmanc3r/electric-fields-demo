# Electric Fields Demo

A small interactive 2D electric-field visualizer written in C99 with raylib
(https://www.raylib.com/). Place point charges, watch field lines trace through
space, and fire charged particles through the field to see them accelerate.

## Build
```
clang -std=c99 main.c -o main.exe \
  -ID:/scripts/tools/c_cpp_libs/raylib/src \
  -LD:/scripts/tools/c_cpp_libs/raylib/src \
  -lraylib -lopengl32 -lgdi32 -lwinmm -luser32 -lshell32 \
  -Wall -Wextra
```
Adjust the raylib include/lib paths for your system (Linux/macOS users: drop the
`-l` Windows libs and link against the appropriate raylib/GL libs).

## Controls

| Key / Input    | Action                                                   |
|----------------|----------------------------------------------------------|
| Space          | Pause / resume particle animation                        |
| 1              | Add a positive particle (green, `q = +1`) at the cursor    |
| 2              | Add a negative particle (purple, `q = -1`) at the cursor   |
| 3              | Add a positive charge (red, `q = +1`) at the cursor        |
| 4              | Add a negative charge (blue, `q = -1`) at the cursor       |
| W / S          | Increase / decrease `q` of the selected charge             |
| R              | Remove the selected charge                               |
| Left mouse     | Drag a charge to move it (also selects it)               |
| Mouse wheel    | Zoom in / out (0.5x - 2.5x)                              |

## What you're looking at

- **Charges** (red = positive, blue = negative) are the sources of the field.
  Their radius scales with `|q|`.
- **Field lines** (light gray) are traced from seed points around each charge using
  4th-order Runge-Kutta integration of the normalized field direction. Lines
  emanate from positive charges and terminate on negative ones (or run
  off-screen for a lone charge).
- **Particles** (green = positive, purple = negative) are test charges that feel the
  field. They accelerate proportional to `q·E` and are capped at a terminal speed
  of 300 units/s.

## Limits

- Up to 4 charges `(CHARGE_ARRAY_MAX)`
- Up to 10 particles `(PARTICLE_ARRAY_MAX)`

## Implementation notes

- `E_at(p)` sums the Coulomb field from every charge, softening the singularity at
  `r² < 100` to keep integration stable near charges.
- `trace_line` stops when the next step lands inside any charge's radius or
  outside the visible viewport. The bounds check (`out_of_bounds`) divides by
  `camera.zoom` so culling tracks the visible world region rather than the raw
  pixel window size.
- Field-line tracing seeds both positive and negative charges; the `dir` sign
  (`+1` for positive, `-1` for negative) makes negative-charge seeds trace backward
  along the field, so lines leaving a positive charge and lines arriving at a
  negative charge meet to form continuous connections.

## Possible extensions

- Seed count proportional to `|q|` (Gauss's-law-correct line density)
- Static-coloring of field lines by strength (`|E|`)
- Ability to select and delete particles
- Pan the camera with middle-mouse drag

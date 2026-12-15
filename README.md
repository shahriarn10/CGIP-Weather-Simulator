# Interactive 2D Eco-System & Weather Simulator

**Course:** CSE 402 – Computer Graphics & Image Processing Lab
**Student:** Shahriar Najim (ID 231-115-078), Batch 58th (B)
**Tools:** C++11, OpenGL (fixed-function pipeline), GLUT / FreeGLUT

An interactive real-time 2D nature scene built only from OpenGL primitives
(lines, triangles, quads, polygons, triangle fans). The user controls the
weather (clear, rain, snow, thunderstorm), the wind and the time of day.
The weather drives a small ecosystem: plants grow, bloom, dry out, freeze or
catch fire, and birds and rabbits appear when the valley is healthy.

There are two modes:

* **Sandbox:** play freely with the weather and plant as many seeds as you like.
  Plants can wilt in bad weather but never die.
* **Challenge (game):** keep the valley alive for 3 minutes. Random events
  (heatwave, cold snap, dry wind, wildfire) hit the valley, and you must react
  with the right weather. You score points for every healthy plant each second,
  plus 100 points each time a plant grows to full size (which also gives you a seed).

---

## How to run

### macOS (Xcode command line tools, GLUT is built in)
```bash
cd WeatherSimulator_v2
make
./EcoWeatherSim
```
Without `make`:
```bash
clang++ -std=c++11 -O2 src/*.cpp -o EcoWeatherSim -framework OpenGL -framework GLUT
```

### Linux
```bash
sudo apt install freeglut3-dev
make && ./EcoWeatherSim
```

### Windows (Code::Blocks + FreeGLUT, or MinGW)
Create a GLUT project, add every file in `src/` and link
`freeglut`, `opengl32` and `glu32`. Or, from a MinGW terminal:
```bash
g++ -std=c++11 -O2 src/*.cpp -o EcoWeatherSim.exe -lfreeglut -lopengl32 -lglu32
```

---

## Controls

| Key / Mouse | Action |
|---|---|
| `1` / `C` | Clear sky |
| `2` / `R` | Rain |
| `3` / `S` | Snow |
| `4` / `T` | Thunderstorm (automatic lightning) |
| `Up` / `Down` (or `+` / `-`) | Rain / snow intensity (level 1–5) |
| `Left` / `Right` | Wind speed and direction |
| `N` | Fast-forward to the next day or night |
| `Space` | Pause / resume the clock |
| `L` | Strike lightning (it can set a plant on fire!) |
| `P` | Change seed type: Flower / Oak tree / Pine tree |
| Left click on the ground | Plant a seed |
| Left click in the sky | Create a cloud (gives shade, cools the valley) |
| `G` | Start the 3-minute Challenge |
| `X` | Back to Sandbox (resets the world) |
| `H` | Show / hide help |
| `Esc` | Quit |

**What plants need:** soil moisture between 25% and 85%, temperature between
0 °C and 36 °C, and no fire. Pine trees handle frost better than flowers and oaks.

---

## Project structure

| File | What it contains |
|---|---|
| `src/main.cpp` | Window creation, GLUT callbacks (display, timer, keyboard, mouse, reshape), main loop |
| `src/common.h/.cpp` | `World` state struct, math helpers (lerp, smoothstep, color interpolation), shape helpers (circle, ellipse, rectangle, bitmap text) |
| `src/scene.h/.cpp` | Gradient sky, day/night lighting, stars, sun and moon arcs, mountains with snow caps, ground, lake, swaying trees |
| `src/weather.h/.cpp` | Particle system for rain, snow and splashes, clouds, lightning bolts |
| `src/ecosystem.h/.cpp` | Climate model (temperature, moisture, snow cover), plants, fire and smoke, birds and rabbits |
| `src/game.h/.cpp` | Sandbox and Challenge modes, random events, score and grade |
| `src/hud.h/.cpp` | Heads-up display: status panel, warnings, challenge timer, help and game-over screens |

## Graphics concepts used (mapped to the proposal objectives)

1. **Scene primitives:** `GL_TRIANGLES` (mountains, pine trees), `GL_TRIANGLE_FAN`
   (sun, moon, clouds, leaves, lake), `GL_QUADS` / `GL_QUAD_STRIP` (sky, ground),
   `GL_LINES` (rain, grass), `GL_LINE_STRIP` (lightning, birds), `GL_POLYGON` (flames).
2. **Particle system:** a fixed pool of 1600 particles. The intensity decides how
   many are active. Each particle falls with a velocity from gravity and wind and is
   **recycled** to the top when it lands. Rain also spawns short-lived splash particles.
3. **Color interpolation:** `lerpColor()` blends night, day, sunset and storm sky
   colors with the sun height. Vertex colors give a smooth gradient sky (Gouraud
   shading), and `glClearColor` follows the sky color. Grass blends between green,
   dry, muddy and snowy, and leaves turn brown as plants lose health.
4. **Transformations and sine waves:** trees use `glTranslatef` → `glRotatef` →
   `glScalef` inside `glPushMatrix/glPopMatrix`. The rotation angle is a sine wave
   plus a constant lean from the wind. Stars twinkle, birds flap and rabbits hop
   with sine functions.
5. **Lightning:** a random-walk zig-zag polyline with a glow, a side branch and a
   full-screen white flash that fades out.
6. **Event-driven input:** `glutKeyboardFunc`, `glutSpecialFunc` (arrow keys) and
   `glutMouseFunc`. Mouse pixels are converted to world coordinates.
7. **HUD:** OpenGL bitmap fonts (`glutBitmapCharacter`) and alpha-blended panels.
8. **Animation loop:** `glutTimerFunc` runs about every 16 ms (about 60 FPS) with
   frame-time (`dt`) based movement and double buffering (`glutSwapBuffers`).

The original first version of the project is kept unchanged in `../WeatherSimulator/`.

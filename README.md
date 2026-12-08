# Moonlit Mountain Village

An interactive 3D scene written in C++ with modern OpenGL (4.1 core): a small mountain village with a full day–night cycle, real-time shadows, reflections, a flashlight, collision detection and a walking mode with jumping. The camera can be flown freely with the keyboard and mouse, or along an animated Bézier path.

Semester project for the **Graphic Processing** course, Technical University of Cluj-Napoca, Faculty of Automation and Computer Science, 2026–2027.

---

## Features

**Rendering**
- Blinn-Phong lighting computed per pixel, in eye space
- Three light sources: the sun (by day) / the moon (by night) as a directional light, and a flashlight (spotlight with a soft cone and distance attenuation) attached to the camera
- Shadow mapping: a depth pass from the light's point of view, then a depth comparison with slope-scaled bias in the main pass
- Cube-map skybox, and environment-mapped reflections on the teapot
- Gamma-correct pipeline: sRGB textures and an sRGB framebuffer
- Textures with mipmaps (level of detail), loaded from `.obj` / `.mtl` files
- Solid and wireframe display modes

**Animation and time**
- Day–night cycle: the sun moves along an arc across the sky. When it sets, the moon takes over from the opposite side, and the light colour fades smoothly between warm daylight and cold moonlight.
- Camera fly-through along a cubic Bézier curve at constant speed
- Every movement is scaled by the frame time (`dt`), so speeds are the same at any frame rate. A frame limiter caps the rate at 120 FPS.

**Interaction**
- Free-flying camera with WASD + mouse look, or walking mode with gravity and jumping
- Collision detection against each object's bounding box, computed automatically from the mesh. It works with rotated and scaled objects, and lets the camera slide along walls instead of stopping dead.

**In progress**
- Fog (exponential-squared), and a sky that blends between the day and night skyboxes
- Selecting objects and moving, rotating and scaling them with the keyboard
- Standing on top of objects after jumping

---

## Controls

| Key | Action |
|---|---|
| Mouse | Look around (while the cursor is captured) |
| Tab | Capture / release the mouse cursor |
| W A S D | Move |
| Left Shift (held) | Move faster |
| Q | Walking mode (gravity, jumping) ↔ flying mode |
| Space | Jump (walking mode) |
| G | Switch between day and night |
| Y | Pause / resume the day–night cycle |
| F | Fog on / off |
| T | Solid ↔ wireframe |
| V | Flashlight on / off |
| P | Fly along the Bézier camera path |
| C | Jump to the next viewpoint (the path's control points) |
| K | Show the camera path and its control points |
| Esc | Quit |

Keys are matched by their position on a US keyboard layout.

---

## Building and running

### macOS (Apple silicon, Homebrew)
```bash
brew install cmake glfw glm
git clone git@github.com:Adr0xd/GP-Project.git
cd GP-Project
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/Project
```
The project also opens directly in **CLion**: open the folder and run the `Project` target.

### Linux
Install GLFW, GLEW and GLM from your package manager (for example `sudo apt install libglfw3-dev libglew-dev libglm-dev`), then use the same CMake commands. The `CMakeLists.txt` links GLEW automatically on non-Apple systems.

### Notes
- The program changes its working directory to the project folder at start-up (`PROJECT_ROOT` is set by CMake), so `shaders/` and `assets/` are found wherever the executable is launched from.
- If you move the project folder, reconfigure CMake so the stored path is updated.

---

## Project structure

```
├── CMakeLists.txt
├── src/
│   ├── main.cpp              settings, input, scene set-up, render loop
│   ├── engine/               window, shaders, meshes, model loading, skybox, camera, frame timer
│   ├── scene/                scene objects, lights, shadow map
│   ├── animation/            Bézier curve, camera animation
│   └── debug/                debug drawing, telemetry (FPS, camera position)
├── shaders/
│   ├── basic.vert / .frag    main lighting shader: Blinn-Phong, shadows, reflections
│   ├── depth.vert / .frag    shadow pass
│   ├── skyboxShader.*        sky cube map
│   └── debug.*               debug points and lines
├── external/                 tinyobjloader, stb_image
└── assets/
    ├── models/               .obj models with their .mtl files and textures
    ├── skybox/day, night/    cube-map faces (+X −X +Y −Y +Z −Z)
    └── textures/
```

---

## How it works

**A frame.** Each frame the program:
1. Updates the time of day and moves the sun or moon.
2. Handles the keyboard: movement, gravity, collision.
3. Renders the scene **twice**:
   - **Shadow pass:** the scene is drawn into a depth texture from the light's point of view.
   - **Main pass:** each pixel is lit and compared against that depth texture to decide whether it is in shadow.
4. Draws the skybox last, so it only fills the pixels nothing else covered.

**Lighting** is done in eye space, where the camera sits at the origin. That makes the flashlight simple: it is a spotlight at the origin pointing down −Z.

**Collision.**
- **The boxes.** Each object's box is computed once from its vertices, in the model's own coordinates.
- **The test.** The camera position is moved into that coordinate system with the inverse model matrix. There the box is axis-aligned, whatever the object's rotation and scale. The closest point on the box is found with a clamp, and its distance to the camera is measured back in world space.
- **The response.** If a move collides, the X and Z parts of the move are tried separately, which produces sliding along walls.

**The day–night cycle** is driven by one angle. Its sine gives the sun's height. A smooth factor between day (0) and night (1) is derived from that height and blends the light colour; when the sun goes below the horizon, the light switches to the opposite direction (the moon).

---

## Credits

- **Course template** (`Window`, `Shader`, `Mesh`, `Model3D`, `SkyBox`): Graphic Processing laboratory, TUCN.
- [tinyobjloader](https://github.com/tinyobjloader/tinyobjloader) (MIT) and [stb_image](https://github.com/nothings/stb) (public domain / MIT).
- [GLFW](https://www.glfw.org/) and [GLM](https://github.com/g-truc/glm).
- **3D models:** laboratory assets and free models (stall, house, tree, cottage, teapot).
- **Skyboxes:** generated procedurally (sky gradient, noise clouds, stars, mountains).

**Author:** Diaconu Mihai-Adrian ([@Adr0xd](https://github.com/Adr0xd))

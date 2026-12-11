# Central Park, Manhattan

An interactive 3D scene written in C++ with modern OpenGL (4.1 core): a city park inspired by Central Park, inside a ring of streets and skyscrapers. It has a full day–night cycle with lit windows and street lamps, real-time shadows, reflections, a flashlight, collision detection, a walking mode with jumping and inertia, an animated carousel and a smooth camera tour.

Semester project for the **Graphic Processing** course, Technical University of Cluj-Napoca, Faculty of Automation and Computer Science, 2026–2027.

![The park inside its ring of skyscrapers](screenshots/aerial.jpg)

---

## The scene

- **The main path:** a straight path from the south gate, lined with two rows of trees, street lamps and benches, ending at a terrace with a reflective teapot on a plinth as a fountain.
- **The lake:** a reflecting lake with a sand shore, a path and 12 lamps around it, and a boathouse.
- **The lawns:** groves of trees and rock outcrops (placed with a fixed random seed), a café, a food stall and a carousel.
- **The city:** a fence with gates around the park, streets and sidewalks, and about 30 skyscrapers in four styles whose windows light up at night.

---

## Screenshots

| | |
|---|---|
| ![The park from the south gate](screenshots/park.jpg) | ![The park at night: lit windows and street lamps](screenshots/night.jpg) |
| The park from the south gate | At night: lit windows and street lamps |
| ![The lake, the boathouse and the teapot fountain](screenshots/lake.jpg) | ![The carousel](screenshots/carousel.jpg) |
| The lake, the boathouse and the teapot fountain | The carousel (hierarchical animation) |
| ![Fog](screenshots/fog.jpg) | ![Wireframe](screenshots/wireframe.jpg) |
| Fog | Wireframe mode |

![The camera tour's Bézier curves and control points](screenshots/camera-tour.jpg)
*The camera tour (K): ten Bézier curves joined with C2 continuity, curve in blue, control points in red.*

---

## Features

**Rendering**
- Blinn-Phong lighting computed per pixel, in eye space
- Three kinds of lights: the sun / moon (directional), a flashlight on the camera (spotlight with a soft cone), and 18 street lamps (point lights with distance attenuation, on only at night)
- Shadow mapping with hardware depth comparison, 3×3 PCF soft edges and slope-scaled bias. The shadow area follows the camera and grows with its height, so shadows are sharp on the ground and still visible from the air.
- Day and night cube-map skyboxes, blended as the sun sets
- Environment-mapped reflections on the teapot and the lake
- Lit windows at night, using the facade textures' alpha channel as a mask
- Exponential-squared fog with a horizon haze
- Gamma-correct pipeline: sRGB textures and an sRGB framebuffer; textures with mipmaps
- Solid, wireframe and point display modes; smooth or flat shading

**Animation**
- Day–night cycle: the sun moves across the sky, sets, and the moon takes over
- Hierarchical animation: the carousel's top turns on its base and each horse rides up and down on its pole
- Wind: the trees bend in the vertex shader (and in the shadow pass, so their shadows move too)
- Camera tour along ten cubic Bézier curves joined with C2 continuity, at constant speed, with the view easing smoothly between targets
- Every movement is scaled by the frame time (`dt`), so speeds are the same at any frame rate. A frame limiter caps the rate at 120 FPS.

**Interaction**
- Free-flying camera with WASD + mouse look
- Walking mode with gravity, jumping and inertia: you slide to a stop, keep your momentum in the air, and can steer a jump with the mouse
- Collision detection against each object's bounding box, computed from the mesh in the object's own space. It works with rotated and scaled objects, blocks low objects like fences and benches, and lets the camera slide along walls.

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
| P | Start the camera tour |
| C | Jump to the next control point of the tour |
| K | Show the tour's curves and control points |
| G | Switch between day and night |
| Y | Pause / resume the day–night cycle |
| V | Flashlight on / off |
| F | Fog on / off |
| H | Smooth ↔ flat shading |
| T | Solid → wireframe → points |
| [ / ] | Weaker / stronger wind |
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
The project also opens directly in **CLion**: open the folder and run the `Project` target (use the Release profile for the best frame rate).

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
│   ├── main.cpp              settings, input, the park layout, render loop
│   ├── engine/               window, shaders, meshes, model loading, skybox, camera, frame timer
│   ├── scene/                scene objects, lights, shadow map
│   ├── animation/            Bézier curves, camera tour
│   └── debug/                debug drawing, telemetry (FPS, camera position)
├── shaders/
│   ├── basic.vert / .frag    main shader: Blinn-Phong, shadows, lamps, reflections, fog, wind
│   ├── depth.vert / .frag    shadow pass
│   ├── skyboxShader.*        day / night sky
│   └── debug.*               debug points and lines
├── external/                 tinyobjloader, stb_image
├── screenshots/              images for this README
└── assets/
    ├── models/               .obj models with their .mtl files and textures
    └── skybox/day, night/    cube-map faces (+X −X +Y −Y +Z −Z)
```

---

## How it works

**A frame.** Each frame the program:
1. Handles the keyboard and mouse: movement, walking physics, collision, or the camera tour.
2. Updates the time of day (sun or moon) and the carousel.
3. Renders the scene **twice**:
   - **Shadow pass:** the scene is drawn into a depth texture from the sun's point of view.
   - **Main pass:** each pixel is lit by the sun or moon, the flashlight and the nearby lamps, and compared against the depth texture to decide whether it is in shadow.
4. Draws the skybox last, so it only fills the pixels nothing else covered.

**The day–night cycle** is driven by one angle. Its sine gives the sun's height, and from it a factor between day (0) and night (1) is derived. That factor blends the skyboxes and the light colour, switches the light to the moon, and turns on the lit windows and the street lamps.

**Collision.** Each object's box is computed once from its vertices, in the model's own coordinates. The camera position is moved into that coordinate system with the inverse model matrix, where the box is axis-aligned whatever the object's rotation and scale. The closest point on the box is found with a clamp, and the camera's body (from its feet to its eyes) may not come closer than 0.5 m. If a move collides, its X and Z parts are tried separately, which produces sliding along walls.

**The camera tour.** At every join between two Bézier curves A and B, the next curve continues the previous one with the same position, direction and curvature: `B.P0 = A.P3`, `B.P1 = 2·A.P3 − A.P2`, `B.P2 = A.P1 − 4·A.P2 + 4·A.P3`. The camera never jerks, and it moves at constant speed because each step in `t` is divided by the length of the curve's tangent.

---

## Credits

- **Course template** (`Window`, `Shader`, `Mesh`, `Model3D`, `SkyBox`): Graphic Processing laboratory, TUCN.
- [tinyobjloader](https://github.com/tinyobjloader/tinyobjloader) (MIT) and [stb_image](https://github.com/nothings/stb) (public domain / MIT).
- [GLFW](https://www.glfw.org/) and [GLM](https://github.com/g-truc/glm).
- **3D models:** the teapot, cottage and stall are free models. The skyscrapers, streets, paths, benches, lamps, carousel and trees were generated procedurally with Python scripts.
- **Skyboxes:** generated procedurally (sky gradient, noise clouds, stars, mountains).

**Author:** Diaconu Mihai-Adrian ([@Adr0xd](https://github.com/Adr0xd))

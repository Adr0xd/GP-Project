# Moonlit Mountain Village — GP OpenGL Project

A small village at night, in a valley surrounded by mountains: a market stall in the middle of a square, a brick house, a cottage, a reflective teapot, street lamps, a windmill whose blades turn in the wind, a procedurally generated forest around the village, rain, fog, and a day/night switch. The camera can be flown by hand (keyboard + mouse) or along an animated Bézier path.

This README has three jobs:

1. **Explain how the project is built and organised** (sections 1–5), so you can find any piece of code quickly.
2. **Map every project requirement to the code that fulfils it** (section 6).
3. **Give a step-by-step implementation guide for everything that is still missing** (section 7). Each step says exactly which file to open, what to find, what to add or replace, why it works, and how to test it. The steps are ordered so that the project compiles and runs after every single step. Every step was implemented and run in a copy of this project before this guide was written, and the screenshots matched what the "Test" lists describe.

---

## Contents

1. [Build and run](#1-build-and-run)
2. [Controls](#2-controls)
3. [Project structure](#3-project-structure)
4. [How one frame is drawn](#4-how-one-frame-is-drawn)
5. [The scene](#5-the-scene)
6. [Requirements → code](#6-requirements--code)
7. [Implementation guide (steps 0–14)](#7-implementation-guide)
8. [Assets](#8-assets)
9. [The documentation (mandatory)](#9-the-documentation-mandatory)
10. [Troubleshooting](#10-troubleshooting)
11. [Appendix: final shaders](#11-appendix-final-shaders)

---

## 1. Build and run

### What you need (M5 MacBook Pro)

The project uses OpenGL 4.1 core (the highest version macOS supports), GLFW for the window and input, and GLM for the math. On Apple silicon Homebrew installs into `/opt/homebrew`, and `CMakeLists.txt` already adds `/opt/homebrew/include` and `/opt/homebrew/lib` to the search paths, so no extra configuration is needed.

```bash
brew install cmake glfw glm
```

`python3` is also needed for the two asset generators in `tools/`. `skygen.py` needs NumPy and Pillow (`pip3 install numpy pillow`), while `propgen.py` uses plain Python only.

### In CLion

Open the `Project` folder (the one that contains `CMakeLists.txt`). CLion detects CMake automatically. Choose the `Project` run configuration and press Run. The build type defaults to Release (see `CMakeLists.txt`), because the debug build of the model loader is noticeably slow.

### From the terminal

```bash
cd ~/Documents/faculta/an3sem1/GP2627/Project
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/Project
```

### Why the program always finds `shaders/` and `assets/`

`CMakeLists.txt` defines `PROJECT_ROOT` as the project folder, and the first line of `main()` calls `std::filesystem::current_path(PROJECT_ROOT)`. Because of that, the relative paths such as `"shaders/basic.vert"` work no matter which folder CLion starts the executable in. If you ever move the project folder, re-run CMake (CLion: *Tools → CMake → Reset Cache and Reload Project*) so the stored path is updated.

---

## 2. Controls

The **Key** column lists the physical key position on a US keyboard, because GLFW key codes follow positions rather than printed letters. On a Romanian layout, `[`, `]`, `=` and `-` are the keys in those same positions: right of `P` for the brackets, and right of `0` for `-` and `=`.

| Key | Action | Exists now / added in step |
|---|---|---|
| **W A S D** | Move the camera (forward, left, back, right) | now |
| **Left Shift** | Move faster while held | now |
| **Mouse** | Look around (only while the cursor is captured) | now |
| **Tab** | Capture / release the mouse cursor | now |
| **Q / E** | Rotate the whole scene around the Y axis | now |
| **P** | Fly along the Bézier camera path | now |
| **C** | Jump to the next control point of the path, looking at the stall | now |
| **V** | Flashlight on / off | now |
| **K** | Debug drawing (camera path and control points) on / off | now |
| **F** | Solid → wireframe → points → solid | now (wireframe), step 2 (points) |
| **H** | Smooth ↔ flat shading | step 2 |
| **G** | Fog on / off | step 3 |
| **L** | Street lamps on / off | step 8 |
| **[ / ]** | Less / more wind | step 9 |
| **R** | Rain on / off | step 12 |
| **M** | Day ↔ night | step 13 |
| **N** | Select the next object (stall, house, …, then nothing) | step 14 |
| **Arrows** | Move the selected object on the ground (X / Z) | step 14 |
| **Shift + ↑ / ↓** | Move the selected object up / down | step 14 |
| **Z / X** | Rotate the selected object | step 14 |
| **= / -** | Scale the selected object up / down | step 14 |
| **Esc** | Quit | now |

Keys that are still free after all steps: `B`, `I`, `J`, `O`, `T`, `U`, `Y`, the number keys and the function keys.

---

## 3. Project structure

Entries marked **(new, step N)** do not exist yet and are created by the step in section 7 with that number. `tools/propgen.py` is already in the folder, delivered together with this README.

```
Project/
├── CMakeLists.txt              build script: sources, include paths, Homebrew paths, PROJECT_ROOT
├── README.md                   this file
├── .gitignore                  ignores build folders, .idea, .DS_Store and docs/*
│
├── src/
│   ├── main.cpp                the application: settings, globals, input, init, render loop
│   │
│   ├── engine/                 low-level building blocks (template + ours)
│   │   ├── Window.h/.cpp           GLFW window + OpenGL 4.1 core context        (template)
│   │   ├── Shader.hpp/.cpp         loads, compiles and links a vertex+fragment pair (template)
│   │   ├── Mesh.hpp/.cpp           one VAO/VBO/EBO + its textures; Draw()        (template)
│   │   ├── Model3D.hpp/.cpp        loads an .obj/.mtl with tinyobjloader into Meshes (template)
│   │   ├── SkyBox.hpp/.cpp         cube map + cube VAO, drawn behind everything  (lab 10)
│   │   ├── Camera.hpp/.cpp         first-person camera with yaw/pitch, lookAt     (ours)
│   │   └── FrameTimer.hpp/.cpp     dt per frame + MAX_FPS limiter                 (ours)
│   │
│   ├── scene/                  what is in the world and how it is lit
│   │   ├── Scene.hpp/.cpp          owns models/textures, places objects, draws them all
│   │   ├── Lighting.hpp/.cpp       directional light (sun/moon) + flashlight, sends uniforms
│   │   └── ShadowMap.h/.cpp        depth FBO + depth shader, light-space matrix   (lab 9)
│   │
│   ├── animation/
│   │   ├── BezierCurve.hpp/.cpp    cubic Bézier: point, tangent, sampling
│   │   └── CameraAnimator.hpp/.cpp moves the camera along a curve at constant speed
│   │
│   ├── effects/                                                      (new, step 12)
│   │   └── Rain.hpp/.cpp           rain particle system drawn as GL_LINES
│   │
│   └── debug/
│       ├── DebugDraw.hpp/.cpp      unlit points/lines in world space (paths, markers, bulbs)
│       └── Telemetry.hpp/.cpp      FPS in the title, status line in the terminal
│
├── shaders/
│   ├── basic.vert / basic.frag         main lighting shader: Blinn-Phong, shadows, reflections
│   │                                   (+ flat shading, fog, lamps, wind in steps 2, 3, 8, 9)
│   ├── depth.vert / depth.frag         shadow pass: depth only, from the sun's point of view
│   ├── skyboxShader.vert / .frag       cube-map sky (+ horizon fog in step 3)
│   ├── debug.vert / debug.frag         DebugDraw
│   └── rain.vert / rain.frag           rain lines                     (new, step 12)
│
├── external/                   third-party, single-file libraries
│   ├── tiny_obj_loader.h/.cpp      .obj/.mtl parser
│   └── stb_image.h/.cpp            PNG/JPG loader
│
├── assets/
│   ├── models/
│   │   ├── stall/                  market stall (texture loaded by hand: the .obj has no .mtl)
│   │   ├── cottage/                Cottage.obj + base colour (+ unused PBR maps)
│   │   ├── farmhouse/              not used in the scene
│   │   ├── teapot/                 teapot20segUT (reflective object)
│   │   ├── scene/                  ground, house, tree, rock, crate, fence, road, sand, water + textures
│   │   ├── windmill/               windmill_body.obj, windmill_blades.obj  (new, step 6)
│   │   └── lamp/                   lamp.obj                                (new, step 6)
│   ├── skybox/
│   │   ├── night/                  right/left/top/bottom/back/front.png (+X −X +Y −Y +Z −Z)
│   │   └── day/                    same six faces for daytime
│   └── textures/hazard2.png        test texture
│
├── tools/
│   ├── skygen.py               procedural sky cube maps:  python3 tools/skygen.py night 2048 assets/skybox/night
│   └── propgen.py              procedural windmill + street lamp .obj files (used in step 6)
│
└── docs/
    └── CODEBASE.md             longer guide to every class (git-ignored by "docs/*")
```

### Who owns what

`main.cpp` is the only place that knows *what* the scene contains and *when* things happen; the classes know *how* to do one job each. For example, `Scene` knows how to load and draw objects but not which objects the village has, and `ShadowMap` knows how to render a depth map but not when to do it. When you add a feature, the usual pattern is therefore a small class (or a few lines in an existing one) plus a few calls in `main.cpp`.

### Texture units (important on macOS)

A texture unit is a numbered slot that a sampler in a shader reads from. On macOS a `sampler2D` and a `samplerCube` must never point at the same unit, otherwise the draw call fails silently or prints an "unloadable texture" warning. The units are assigned like this:

| Unit | Used by | Set where |
|---|---|---|
| 0, 1, 2 | the textures of the mesh being drawn (`Mesh::Draw` assigns them in `.mtl` order) | `Mesh::Draw`, plus `Scene::draw` resets `diffuseTexture` to 0 |
| 3 | `shadowMap` (depth texture) | `initUniforms`: `glUniform1i(shadowMapLoc, 3)` |
| 4 | `skybox` (cube map, for reflections) | `initUniforms`: `glUniform1i(skyboxLoc, 4)` |

---

## 4. How one frame is drawn

The main loop in `main()` runs once per frame:

```
frameTimer.tick()        → dt (seconds since the last frame, capped at 0.1)
processMovement(dt)      → keyboard: camera, scene rotation, camera animation
updateWorld(dt)          → things that move on their own (added in step 0)
renderScene()            → pass 1: shadow map, pass 2: the scene, then sky and overlays
glfwPollEvents()         → runs the key / mouse callbacks
glfwSwapBuffers()        → shows the finished image
telemetry.update()       → FPS and camera position
frameTimer.waitForNextFrame()  → sleeps so the frame rate stays at MAX_FPS
```

`renderScene()` itself does:

1. **Shadow pass.** It binds the shadow FBO and draws every object with `depth.vert/.frag` from the sun's point of view. Only depth is written, into a 4096×4096 texture after step 4.
2. **Main pass.** It binds the screen, uploads the view matrix, lights, light-space matrix, shadow map (unit 3) and sky cube map (unit 4), then draws every object with `basic.vert/.frag`.
3. **Sky.** It draws the cube map last, with `GL_LEQUAL`, so it only fills pixels nothing else covered.
4. **Overlays.** It draws the rain, the lamp bulbs, the selection marker and the debug paths.

---

## 5. The scene

### Concept

The scene is a quiet mountain village at night, lit by the moon (directional light), four warm street lamps (point lights) and the visitor's flashlight (spotlight). The mountains and the Milky Way are painted into the procedural sky cube map, while trees and rocks are scattered procedurally around the village. Wind bends the trees and spins the windmill. Rain and fog can be switched on, and pressing **M** turns the night into a day with a blue sky and a warm sun.

### Layout (top view, world units; +X right, +Z toward the starting camera)

```
                         z = -22   windmill (-10, -22)
                              ┃
          lamp (-6,-6)                    lamp (6,-6)
  house (-12, 0)          stall (0, 0)          cottage (12, 0)
          lamp (-6, 4)                    lamp (6, 4)
                               teapot (4, 6)
                         tree (0, 8)
                         camera starts at (0, 4, 15)

   generated: 45 trees between radius 28 and 75, 25 rocks between 16 and 75
```

| Object | Model | Position | Rotation Y | Notes |
|---|---|---|---|---|
| Ground | `scene/ground.obj` | (0, −0.01, 0) | 0 | 320×320, texture repeats 80× (UVs go to ±40) |
| Market stall | `stall/stall.obj` | (0, 0, 0) | 180° | texture `stall_texture.png` loaded by hand |
| Brick house | `scene/house.obj` | (−12, 0, 0) | 90° | |
| Cottage | `cottage/Cottage.obj` | (12, 0, 0) | 180° | |
| Tree | `scene/tree.obj` | (0, 0, 8) | 0 | sways in the wind (step 9) |
| Teapot | `teapot/teapot20segUT.obj` | (4, 0.5, 6) | 180°, scale 1.5 | reflectivity 0.85 |
| Windmill | `windmill/windmill_body.obj` + `_blades.obj` | (−10, 0, −22) | 20° | blades animated (step 7) |
| 4 street lamps | `lamp/lamp.obj` | (±6, 0, 4), (±6, 0, −6) | 0 | point lights (step 8) |
| Forest + rocks | `tree.obj`, `rock.obj` | random, seed 42 | random | step 11 |

---

## 6. Requirements → code

**Status** shows the state of the code right now. **Step** points to the part of section 7 that completes the requirement.

| Requirement (points) | What fulfils it | Where in the code | Status | Step |
|---|---|---|---|---|
| **Visualization (2p):** scaling, translation, rotation | Every object has a model matrix built as T·R·S. **Q/E** rotate the whole scene. After step 14 any object can be selected and moved, rotated and scaled with the keyboard. | `Scene::place`, `sceneTransform` in `renderScene`, `processMovement` | partial | 14 |
| … camera movement with keyboard and mouse | WASD + Shift move along the camera's front/right vectors; the mouse changes yaw/pitch | `processMovement`, `mouseCallback`, `Camera::move/rotateBy` | ✅ | — |
| … camera movement with animation | Constant-speed flight along a cubic Bézier curve (`t += speed·dt / length(B'(t))`) | `BezierCurve`, `CameraAnimator::update`, key **P** | ✅ | — |
| **Light sources, minimum two (1p)** | Directional moon/sun + camera flashlight (spotlight); step 8 adds 4 point lights | `Lighting`, `basic.frag`, step 8 | ✅ (3 types after step 8) | 8 |
| **Solid, wireframe objects (0.5p)** | `glPolygonMode` with `GL_FILL` / `GL_LINE`, plus `GL_POINT` after step 2 | `renderScene`, key **F** | partial | 2 |
| … polygonal and smooth surfaces | Smooth: interpolated vertex normals. Flat: one normal per triangle from `cross(dFdx(p), dFdy(p))` | `basic.frag`, key **H** | missing | 2 |
| **Texture mapping and materials (1p):** texture quality and level of detail | sRGB textures, mipmaps (`glGenerateMipmap` + `GL_LINEAR_MIPMAP_LINEAR` = level of detail), anisotropic filtering after step 5 | `Scene::readTextureFromFile`, `Model3D::ReadTextureFromFile` | partial | 5 |
| … textures mapping on objects | UVs from the `.obj`, textures from the `.mtl`, a manual texture for the stall, repeating ground | `Model3D`, `Mesh::Draw`, `Scene::draw` | ✅ | — |
| … materials | Blinn-Phong (ambient, diffuse, specular, shininess) + per-object reflectivity (environment mapping) | `basic.frag`, `SceneObject::reflectivity` | ✅ | — |
| **Shadow computation (1p)** | Shadow mapping: depth pass from the sun + depth comparison with bias; soft edges with PCF after step 4 | `ShadowMap`, `depth.*`, `computeShadow` in `basic.frag` | ✅ (PCF in step 4) | 4 |
| **Animation of object components (0.5p)** | Windmill blades: child transform = body × T(hub) × R(angle) | `updateWorld` | missing | 7 |
| **Photo-realism, complexity (3p):** objects generation | Procedural sky (`skygen.py`), procedural props (`propgen.py`), procedural forest placement | `tools/`, `scatterNature` | partial | 6, 11 |
| … collision detection | Camera vs. per-object circles on the ground, with sliding | `collides`, `processMovement` | missing | 10 |
| … shadow generation | see shadows above | | ✅ | 4 |
| … fog | Exponential-squared fog on objects + horizon haze on the sky | `basic.frag`, `skyboxShader.frag` | missing | 3 |
| … rain | Particle system: 6000 recycled drops drawn as blended lines | `Rain` | missing | 12 |
| … wind | Vertex-shader bending of trees (also in the shadow pass), rain slant, windmill speed | `basic.vert`, `depth.vert`, `windStrength` | missing | 9 |
| … animation quality | `dt`-based motion, constant-speed Bézier, frame limiter, sRGB pipeline | `FrameTimer`, `CameraAnimator` | ✅ | — |
| … light types (global, local, spot) | global = directional, local = point lamps, spot = flashlight | `Lighting`, `basic.frag` | partial | 8 |
| … extras | Skybox + reflections, day/night switch, flickering lamps | `SkyBox`, step 13 | partial | 1, 13 |
| **Documentation (1p, mandatory)** | See section 9 | `docs/` | to do | 9 |

---

## 7. Implementation guide

### How to read the steps

- **Find** means: search for exactly this text (⌘F in CLion). It is copied from the current code.
- **Add after / Add before / Replace with** say what to do with the found text.
- New global variables go into one block called *README features*, created in step 0, so they are all in one place.
- New helper functions go **right above `void keyboardCallback(`** in `main.cpp`, unless the step says otherwise. They must be above `keyboardCallback` because C++ needs a function to be declared before the code that calls it, and the key handler calls several of them.
- After every step: build (⌘F9), run, and check the **Test** list. Then commit, without Claude co-author lines:

  ```bash
  git add -A
  git commit -m "Step N: <title>"
  ```

  If a later step breaks something, `git diff` shows what changed since the last working step.

---

### Step 0 — Preparation

**Goal.** Add the includes, the *README features* block and the `updateWorld` function that every later step builds on.

**0.1 Includes.** In `src/main.cpp`:

Find:
```cpp
#include <glm/gtc/type_ptr.hpp>           // value_ptr: glm types -> float* for OpenGL
```
Add after:
```cpp
#include <glm/gtc/constants.hpp>          // glm::two_pi
```

Find:
```cpp
#include <filesystem>
#include <iostream>
#include <vector>
```
Replace with:
```cpp
#include <algorithm>    // std::min, std::max
#include <cmath>        // std::sin, std::cos
#include <filesystem>
#include <iostream>
#include <random>       // std::mt19937 (step 11)
#include <vector>
```

**0.2 The globals block.** Find the end of `initSkybox()`, which is followed by a separator comment:
```cpp
    mySkyBox.Load(faces);
}

// ---------------------------------------------
```
Replace with:
```cpp
    mySkyBox.Load(faces);
}

// ---------------------------------------------------------------- README features

float elapsedTime = 0.0f;            // seconds since start, for every animation

// ---------------------------------------------
```

**0.3 `updateWorld`.** It is the place for everything that moves by itself, such as the windmill and the rain. `processMovement` is for things the user moves, so keeping the two apart keeps both short. Find the end of `processMovement`:
```cpp
    if (pressedKeys[GLFW_KEY_D]) myCamera.move(gps::MOVE_RIGHT,    step);
}
```
Add after:
```cpp

// everything that moves by itself: windmill (step 7), rain (step 12)
void updateWorld(float dt) {
    elapsedTime += dt;
}
```

**0.4 Call it every frame.** In `main()`, find:
```cpp
        processMovement(dt);
	    renderScene();
```
Replace with:
```cpp
        processMovement(dt);
        updateWorld(dt);
	    renderScene();
```

**Test.** The project builds and runs exactly as before.

---

### Step 1 — Correct sky colours (sRGB cube map)

**Why.** The PNG files store colours in sRGB, a non-linear encoding made for screens. The program enables `GL_FRAMEBUFFER_SRGB`, which means OpenGL expects the shader to work in *linear* colours and converts them to sRGB when writing a pixel. The model textures are already uploaded as `GL_SRGB8_ALPHA8`, so OpenGL decodes them to linear when sampling. The skybox is uploaded as plain `GL_RGB`, so its sRGB values are treated as linear and then encoded a second time. The result is a washed-out, too-bright sky, and the reflection on the teapot is wrong in the same way. Uploading it as `GL_SRGB8` makes OpenGL decode it once on sampling, and the two conversions cancel out.

In `src/engine/SkyBox.cpp`, find:
```cpp
                         GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, image
```
Replace with (only the first `GL_RGB` changes; the second one describes the bytes in memory, and those are still RGB):
```cpp
                         GL_SRGB8, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, image
```

**Test.** The night sky is a deeper blue with more contrast, and the teapot's reflection is darker to match.

---

### Step 2 — Solid / wireframe / points and smooth / flat shading

**Why.** The requirement asks for solid and wireframe objects and for polygonal (flat) and smooth surfaces.

`glPolygonMode` decides how triangles are rasterised: `GL_FILL` fills them, `GL_LINE` draws only the edges, and `GL_POINT` draws only the vertices. Points need a size; because `DebugDraw` enables `GL_PROGRAM_POINT_SIZE`, the vertex shader must write `gl_PointSize`.

*Smooth* shading interpolates the vertex normals across a triangle, so a curved surface looks curved. *Flat* shading uses one normal for the whole triangle, which shows the polygons. The flat normal is computed in the fragment shader without changing any mesh: `dFdx(fPosEye)` and `dFdy(fPosEye)` are how much the eye-space position changes from one pixel to the next horizontally and vertically. Both vectors lie in the triangle's plane, so their cross product is perpendicular to the triangle, which is exactly the face normal. Because the derivatives are constant over a flat triangle, every pixel of that triangle gets the same normal.

**2.1 Globals.** In the *Debug* globals, find:
```cpp
bool wireframe = false;              // F
```
Replace with:
```cpp
enum class PolygonView { Solid, Wireframe, Points };
PolygonView polygonView = PolygonView::Solid;   // F cycles: solid -> wireframe -> points
```

In the *README features* block, under `elapsedTime`, add:
```cpp
bool flatShading = false;            // H (step 2)
GLint flatShadingLoc;
```

**2.2 Keys.** In `keyboardCallback`, find:
```cpp
            case GLFW_KEY_F:       // solid <-> wireframe
                wireframe = !wireframe;
                break;
```
Replace with:
```cpp
            case GLFW_KEY_F:       // solid -> wireframe -> points -> solid
                polygonView = polygonView == PolygonView::Solid     ? PolygonView::Wireframe
                            : polygonView == PolygonView::Wireframe ? PolygonView::Points
                                                                    : PolygonView::Solid;
                break;

            case GLFW_KEY_H:       // smooth <-> flat shading
                flatShading = !flatShading;
                break;
```

**2.3 Uniform location.** In `initUniforms`, find:
```cpp
    sceneUniforms.reflectivity = glGetUniformLocation(myBasicShader.shaderProgram, "reflectivity");
```
Add after:
```cpp

    flatShadingLoc   = glGetUniformLocation(myBasicShader.shaderProgram, "flatShading");
```

**2.4 `renderScene`.** Find:
```cpp
    glPolygonMode(GL_FRONT_AND_BACK, wireframe ? GL_LINE : GL_FILL);
```
Replace with:
```cpp
    const GLenum polygonMode = polygonView == PolygonView::Wireframe ? GL_LINE
                             : polygonView == PolygonView::Points    ? GL_POINT
                                                                     : GL_FILL;
    glPolygonMode(GL_FRONT_AND_BACK, polygonMode);
```

Find the two lines that bind the sky cube map to unit 4. They end with the comment `// new`:
```cpp
    glActiveTexture(GL_TEXTURE4);                                    // new
    glBindTexture(GL_TEXTURE_CUBE_MAP, mySkyBox.GetTextureId());     // new
```
Add after them:
```cpp

    // README features: shading mode, fog, wind, lamps
    glUniform1i(flatShadingLoc, flatShading ? 1 : 0);
```

The sky should stay solid in every mode, otherwise wireframe mode draws the diagonals of the sky cube. Find:
```cpp
    mySkyBox.Draw(skyboxShader, view, projection);
```
Replace with:
```cpp

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);   // the sky, rain and markers are always solid
    mySkyBox.Draw(skyboxShader, view, projection);
```

**2.5 `shaders/basic.vert`.** Find:
```glsl
    gl_Position = projection * posEye;
```
Add after:
```glsl
    gl_PointSize = 2.0;   // used by the point view mode (F)
```

**2.6 `shaders/basic.frag`.** Find:
```glsl
uniform mat4 view;     // same uniform as in basic.vert: one value, shared by both stages
```
Add after:
```glsl

// flat / smooth shading (README step 2)
uniform bool flatShading;
```

Find:
```glsl
    vec3 N = normalize(fNormalEye);    // re-normalize: interpolation shortens it
```
Add after:
```glsl
    if (flatShading) {
        // one normal per triangle, from how the eye-space position changes across the screen
        N = normalize(cross(dFdx(fPosEye), dFdy(fPosEye)));
    }
```

**Test.**
- **F** cycles through solid, wireframe and points. The sky stays solid in all three modes.
- **H** makes the tree cone and the teapot faceted; pressing it again makes them smooth.
- Flat shading and shadows still work together.

---

### Step 3 — Fog

**Why.** Real air scatters light, so distant objects fade toward the colour of the air. *Exponential-squared* fog computes a visibility factor `f = exp(-(density·distance)²)`, which is 1 near the camera and goes to 0 far away, and then mixes `colour = mix(fogColour, colour, f)`. The squared version keeps the area near the camera clear and then thickens quickly, which looks more natural than linear fog.

The fog colour is given in *linear* values, because the framebuffer converts to sRGB at the end (step 1). The sky also gets a little haze near the horizon (`textureCoordinates.y` close to 0); otherwise the fogged ground would end against a perfectly sharp sky.

**3.1 Globals** in the *README features* block:
```cpp
bool fogEnabled = true;              // G (step 3)
GLint fogDensityLoc, fogColorLoc;
GLint skyFogDensityLoc, skyFogColorLoc;
```

**3.2 Helpers.** Put these right above `void keyboardCallback(`. Step 12 (rain) and step 13 (day/night) replace them with longer versions.
```cpp
glm::vec3 fogColorNow() {
    return glm::vec3(0.02f, 0.025f, 0.04f);   // linear values: the framebuffer is sRGB
}

float fogDensityNow() {
    return fogEnabled ? 0.02f : 0.0f;
}
```

**3.3 Key.** In `keyboardCallback`, after the `GLFW_KEY_H` case, add:
```cpp

            case GLFW_KEY_G:       // fog on / off
                fogEnabled = !fogEnabled;
                break;
```

**3.4 Uniform locations.** In `initUniforms`, after the `flatShadingLoc` line, add:
```cpp
    fogDensityLoc    = glGetUniformLocation(myBasicShader.shaderProgram, "fogDensity");
    fogColorLoc      = glGetUniformLocation(myBasicShader.shaderProgram, "fogColor");

    skyFogDensityLoc = glGetUniformLocation(skyboxShader.shaderProgram, "fogDensity");
    skyFogColorLoc   = glGetUniformLocation(skyboxShader.shaderProgram, "fogColor");
```
These lookups work in `initUniforms` because `initShaders` (which loads `skyboxShader`) runs before it.

**3.5 `renderScene`.** After `glUniform1i(flatShadingLoc, flatShading ? 1 : 0);` add:
```cpp
    const glm::vec3 fogColor = fogColorNow();
    glUniform1f(fogDensityLoc, fogDensityNow());
    glUniform3fv(fogColorLoc, 1, glm::value_ptr(fogColor));
```

Then find:
```cpp
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);   // the sky, rain and markers are always solid
    mySkyBox.Draw(skyboxShader, view, projection);
```
Replace with:
```cpp
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);   // the sky, rain and markers are always solid
    skyboxShader.useShaderProgram();
    glUniform1f(skyFogDensityLoc, fogDensityNow());
    glUniform3fv(skyFogColorLoc, 1, glm::value_ptr(fogColor));
    mySkyBox.Draw(skyboxShader, view, projection);
```
A uniform belongs to one shader program and can only be set while that program is in use. That is why `skyboxShader.useShaderProgram()` comes first. `SkyBox::Draw` calls it again internally, which does no harm.

**3.6 `shaders/basic.frag`.** Under the `flatShading` uniform, add:
```glsl

// fog (README step 3)
uniform float fogDensity;   // 0 = no fog
uniform vec3  fogColor;
```

At the end of `main()`, find:
```glsl
    fColor = vec4(min(color, 1.0), 1.0);
```
Replace with:
```glsl
    // fog: exponential squared, by the distance to the camera
    float dist = length(fPosEye);
    float fogFactor = exp(-pow(fogDensity * dist, 2.0));   // 1 = clear, 0 = only fog
    color = mix(fogColor, color, clamp(fogFactor, 0.0, 1.0));

    fColor = vec4(min(color, 1.0), 1.0);
```
`length(fPosEye)` is the distance to the camera, because the camera sits at the origin of eye space.

**3.7 `shaders/skyboxShader.frag`.** Replace the whole file with:
```glsl
#version 410 core

in vec3 textureCoordinates;
out vec4 color;

uniform samplerCube skybox;

// fog (README step 3): the sky fades into the fog colour near the horizon
uniform float fogDensity;
uniform vec3  fogColor;

void main()
{
    vec4 sky = texture(skybox, textureCoordinates);
    float up = normalize(textureCoordinates).y;              // -1 down, 0 horizon, 1 up
    float haze = (1.0 - smoothstep(0.0, 0.35, up)) * clamp(fogDensity * 40.0, 0.0, 1.0);
    color = vec4(mix(sky.rgb, fogColor, haze), 1.0);
}
```

**Test.**
- Far objects and the lower part of the sky fade into dark blue.
- **G** toggles the fog.
- If everything is the fog colour, the density is too high. Try 0.01.

---

### Step 4 — Softer shadows (PCF and a bigger shadow map)

**Why the edges are pixelated.** Each texel of the shadow map covers a square of ground. The light-space ortho box is 80 units wide (±40) and the map is 2048 texels wide, so each texel covers about 4 cm. The test is also binary: a pixel is either fully in shadow or fully lit.

There are two fixes.
- A **4096** map halves the texel size.
- **PCF** (percentage-closer filtering) does the depth test for the 3×3 texels around the pixel and averages the nine results. On the edge the result is somewhere between 0 and 1, so the edge becomes a smooth gradient.

**4.1** In `initShaders`, find:
```cpp
    shadowMap.init(2048, 2048, "shaders/depth.vert", "shaders/depth.frag");
```
Replace `2048, 2048` with `4096, 4096`.

**4.2** In `shaders/basic.frag`, find the last three lines of `computeShadow`:
```glsl
    float closestDepth = texture(shadowMap, coords.xy).r;
    float bias = max(0.005 * (1.0 - dot(N, L)), 0.0005);
    return (coords.z - bias > closestDepth) ? 1.0 : 0.0;
```
Replace with:
```glsl
    float bias = max(0.005 * (1.0 - dot(N, L)), 0.0005);

    // PCF: average 3x3 depth tests around the pixel -> soft edges instead of stairs
    vec2 texel = 1.0 / vec2(textureSize(shadowMap, 0));
    float shadow = 0.0;
    for (int x = -1; x <= 1; x++) {
        for (int y = -1; y <= 1; y++) {
            float closestDepth = texture(shadowMap, coords.xy + vec2(x, y) * texel).r;
            shadow += (coords.z - bias > closestDepth) ? 1.0 : 0.0;
        }
    }
    return shadow / 9.0;
```
`textureSize(shadowMap, 0)` returns the map's size in texels, so the loop works with any map size.

**Optional.** If you want even sharper shadows near the village and do not care about shadows of the distant forest, change the ortho box in `ShadowMap::computeLightSpaceMatrix` from ±40 to ±25. Everything outside the box is treated as lit, because of the white border colour.

**Test.** The tree's shadow has soft, smooth edges, and the frame rate is still fine.

---

### Step 5 — Texture quality (anisotropic filtering)

**Why.** Mipmaps are already the *level of detail* mechanism: `glGenerateMipmap` stores smaller copies of each texture, and `GL_LINEAR_MIPMAP_LINEAR` picks the right size for the distance, which avoids flickering. Mipmaps assume the texture is seen face-on, though. On the ground, seen at a flat angle, a pixel covers a long thin strip of texture, so the normal mipmap choice blurs the ground a few metres away. *Anisotropic filtering* takes several samples along that strip, and the ground stays sharp into the distance.

This is an extension in OpenGL 4.1 (`GL_EXT_texture_filter_anisotropic`, which Apple's driver supports). The macOS headers do not always define its two constants, so we define them ourselves. The numbers come from the OpenGL registry.

**5.1 `src/scene/Scene.cpp`.** Find:
```cpp
#include <cstdio>
#include <stdexcept>
```
Replace with:
```cpp
#include <algorithm>
#include <cstdio>
#include <stdexcept>

// anisotropic filtering: part of OpenGL since 4.6, an extension before that.
// The macOS headers do not always name it, so define the two numbers ourselves.
#ifndef GL_TEXTURE_MAX_ANISOTROPY_EXT
#define GL_TEXTURE_MAX_ANISOTROPY_EXT     0x84FE
#define GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT 0x84FF
#endif
```

In `Scene::readTextureFromFile`, find:
```cpp
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glBindTexture(GL_TEXTURE_2D, 0);
```
Replace with:
```cpp
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        // sharper textures on surfaces seen at a flat angle (the ground, the road)
        GLfloat maxAnisotropy = 1.0f;
        glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &maxAnisotropy);
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, std::min(maxAnisotropy, 16.0f));

        glBindTexture(GL_TEXTURE_2D, 0);
```

**5.2 `src/engine/Model3D.cpp`.** This file loads every `.mtl` texture, including the ground's, so it needs the same change. At the top, find:
```cpp
#include "Model3D.hpp"
```
Add after:
```cpp

#include <algorithm>

// anisotropic filtering: the macOS headers do not always name these two values
#ifndef GL_TEXTURE_MAX_ANISOTROPY_EXT
#define GL_TEXTURE_MAX_ANISOTROPY_EXT     0x84FE
#define GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT 0x84FF
#endif
```
At the end of `ReadTextureFromFile`, find (the indentation there uses tabs):
```cpp
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glBindTexture(GL_TEXTURE_2D, 0);

		return textureID;
```
Replace with:
```cpp
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		// sharper textures on surfaces seen at a flat angle (README step 5)
		GLfloat maxAnisotropy = 1.0f;
		glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &maxAnisotropy);
		glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, std::min(maxAnisotropy, 16.0f));

		glBindTexture(GL_TEXTURE_2D, 0);

		return textureID;
```

**Test.**
- Look along the ground (press **W**, then pitch the mouse down a little). The grass pattern stays sharp much further away than before.
- No `INVALID_ENUM` appears in the terminal. If one does, the driver lacks the extension; see section 10.

---

### Step 6 — Generate the windmill and the street lamp

**Why.** The animation of object components needs a model whose moving part is a *separate* model with its pivot at a known point. Downloaded windmills usually have the blades merged into the body, or have the pivot somewhere random. `tools/propgen.py` builds both props from boxes, prisms and cones (procedural object generation, which also counts for the requirements). It writes them as normal `.obj` + `.mtl` files that reuse textures already in `assets/models/scene`.

- `windmill_body.obj` has its origin at the centre of the tower's base. The hub is at `HUB_OFFSET = (0, 8.6, 2.1)` from that origin.
- `windmill_blades.obj` has its origin **at the hub**, and the blades lie in the XY plane. Rotating the blades model around Z with no translation therefore spins them in place.
- `lamp.obj` is a post with an open lantern on top. The light (the "bulb") sits at height `LAMP_LIGHT_HEIGHT = 3.3` above the lamp's origin.

These numbers are written both in `propgen.py` and in `main.cpp` (steps 7 and 8). If you change one, change the other.

Run, from the `Project` folder:
```bash
python3 tools/propgen.py
```
Expected output:
```
wrote assets/models/windmill/windmill_body.obj
wrote assets/models/windmill/windmill_blades.obj
wrote assets/models/windmill/windmill.mtl
wrote assets/models/lamp/lamp.obj
wrote assets/models/lamp/lamp.mtl
```

**How it works (for the documentation).** Each shape function emits vertices with positions, normals and UVs, and triangles in counter-clockwise order seen from outside, which is what `glFrontFace(GL_CCW)` + back-face culling expect. Each part (tower, roof, axle…) is written as its own `o` block with one `usemtl`, because `Model3D` creates one `Mesh` per shape and takes the material of the shape's first face.

**Test.** The five files exist. Nothing changes in the program yet, because step 7 loads them.

---

### Step 7 — Animation of object components: the windmill

**Why it works.** The blades are a *child* of the windmill body: wherever the body is, the blades must be at its hub, and they also spin. The blades' model matrix is therefore built from the body's matrix every frame:

```
bladesModel = bodyModel · T(HUB_OFFSET) · R_z(angle)
```

Read right to left, as matrices apply to a vertex:
1. `R_z(angle)` spins the blades around their own origin, which is the hub, because propgen built them that way.
2. `T(HUB_OFFSET)` moves the spinning blades from the body's origin up to the hub.
3. `bodyModel` places everything in the world, with the body's position, rotation and scale.

Because the body's matrix is part of the product, moving or rotating the windmill (step 14, or Q/E) carries the blades along automatically.

**If your model's pivot is not at its origin** (typical for downloaded models), you rotate around a point `p` with **T(p) · R · T(−p)**. `T(−p)` first moves the pivot to the origin, `R` rotates there, and `T(p)` moves it back:
```cpp
glm::mat4 spin = glm::translate(glm::mat4(1.0f), pivot)
               * glm::rotate(glm::mat4(1.0f), glm::radians(angle), axis)
               * glm::translate(glm::mat4(1.0f), -pivot);
bladesModel = bodyModel * spin;
```

**7.1 Globals** in the *README features* block:
```cpp
size_t windmillBody = 0;             // step 7: indices into scene.getObjects()
size_t windmillBlades = 0;
float bladeAngle = 0.0f;             // degrees
const glm::vec3 HUB_OFFSET(0.0f, 8.6f, 2.1f);   // same numbers as tools/propgen.py
```

**7.2 Load and place.** At the end of `initModels`, find:
```cpp
    scene.getObjects()[teapot].reflectivity = 0.85f;
}
```
Replace with:
```cpp
    scene.getObjects()[teapot].reflectivity = 0.85f;

    // step 7: windmill = body + blades, two models so the blades can spin
    scene.loadModel("windmillBody",   "assets/models/windmill/windmill_body.obj");
    scene.loadModel("windmillBlades", "assets/models/windmill/windmill_blades.obj");
    windmillBody   = scene.place("windmillBody",   "", glm::vec3(-10.0f, 0.0f, -22.0f), 20.0f);
    windmillBlades = scene.place("windmillBlades", "", glm::vec3(0.0f));   // transform set every frame
}
```
`scene.place` returns the object's index, and we keep the index rather than a pointer or reference. `scene.getObjects()` is a `std::vector`, which moves its elements in memory whenever it grows, so a pointer taken now would be invalid after the next `place`. An index stays valid.

**7.3 Animate.** Replace the whole `updateWorld` function with:
```cpp
// everything that moves by itself: windmill (step 7), rain (step 12)
void updateWorld(float dt) {
    elapsedTime += dt;

    bladeAngle += 60.0f * dt;   // degrees per second (step 9 ties this to the wind)
    std::vector<gps::SceneObject>& objects = scene.getObjects();
    // body * move to the hub * spin around the hub's axis (Z)
    objects[windmillBlades].transform = objects[windmillBody].transform
                                      * glm::translate(glm::mat4(1.0f), HUB_OFFSET)
                                      * glm::rotate(glm::mat4(1.0f), glm::radians(bladeAngle), glm::vec3(0.0f, 0.0f, 1.0f));
}
```
Multiplying by `dt` makes the speed the same at 30 and at 120 FPS.

**Test.**
- From the start position, a stone windmill stands behind and between the house and the stall, and its four sails turn.
- The windmill and its turning sails cast a moving shadow, because the shadow pass draws the same objects with the same matrices.
- **Q/E** rotate the windmill together with the rest of the scene, and the sails stay attached.

---

### Step 8 — Street lamps (point lights): global, local and spot lights

**Why.** The project now has a *global* light (the directional moon, everywhere, no position) and a *spot* light (the flashlight, with a cone). A *point* light is the *local* type: it has a position, shines in every direction and gets weaker with distance. The attenuation is `1 / (1 + kl·d + kq·d²)`, with `kl = 0.14` and `kq = 0.07` from the Lab 8 table (a range of about 32 units).

Lighting is done in **eye space**, so each lamp position goes through `view` once per frame on the CPU: `view * vec4(p, 1)`. The `w = 1` matters, because a point must move with the camera. Directions use `w = 0` or `mat3(view)`.

A GLSL uniform array is set with one call. `glGetUniformLocation(program, "lampPosEye")` returns the location of element 0, and `glUniform3fv(loc, count, data)` fills `count` consecutive elements from a C++ array.

The lamp's light sits inside an open lantern. To make the bulb itself visible, a bright round dot is drawn there with `DebugDraw`. A small flicker (two sine waves of different speeds, different for every lamp) makes the lamps feel alive.

**8.1 Globals** in the *README features* block:
```cpp
constexpr int MAX_LAMPS = 4;         // same as MAX_LAMPS in basic.frag (step 8)
constexpr float LAMP_LIGHT_HEIGHT = 3.3f;        // same number as tools/propgen.py
bool lampsOn = true;                 // L
std::vector<size_t> lampObjects;
GLint lampCountLoc, lampPosEyeLoc, lampIntensityLoc, lampColorLoc;
```

**8.2 Place the lamps.** In `initModels`, after the two `windmill… = scene.place(...)` lines (still inside the function), add:
```cpp

    // step 8: street lamps along the square
    scene.loadModel("lamp", "assets/models/lamp/lamp.obj");
    const glm::vec3 lampSpots[MAX_LAMPS] = {
        {-6.0f, 0.0f, 4.0f}, {6.0f, 0.0f, 4.0f}, {-6.0f, 0.0f, -6.0f}, {6.0f, 0.0f, -6.0f}};
    for (const glm::vec3& spot : lampSpots) {
        lampObjects.push_back(scene.place("lamp", "", spot));
    }
```

**8.3 Key.** In `keyboardCallback`, after the `GLFW_KEY_G` case, add:
```cpp

            case GLFW_KEY_L:       // street lamps on / off
                lampsOn = !lampsOn;
                break;
```

**8.4 Uniform locations.** In `initUniforms`, after the `fogColorLoc` line (the one for `myBasicShader`), add:
```cpp
    lampCountLoc     = glGetUniformLocation(myBasicShader.shaderProgram, "lampCount");
    lampPosEyeLoc    = glGetUniformLocation(myBasicShader.shaderProgram, "lampPosEye");      // = lampPosEye[0]
    lampIntensityLoc = glGetUniformLocation(myBasicShader.shaderProgram, "lampIntensity");   // = lampIntensity[0]
    lampColorLoc     = glGetUniformLocation(myBasicShader.shaderProgram, "lampColor");
    glUniform3f(lampColorLoc, 1.0f, 0.75f, 0.4f);   // warm orange, never changes
```
The colour is sent once because uniforms keep their value until changed. `initUniforms` starts with `myBasicShader.useShaderProgram()`, so the program is in use here.

**8.5 `renderScene`, upload.** After the three fog lines (`glUniform3fv(fogColorLoc, …)`), add:
```cpp

    glm::vec3 lampPosEye[MAX_LAMPS];
    float lampIntensity[MAX_LAMPS];
    std::vector<glm::vec3> bulbs;                       // world positions, for the glow dots
    for (size_t i = 0; i < lampObjects.size(); i++) {
        const glm::mat4 lampModel = sceneTransform * scene.getObjects()[lampObjects[i]].transform;
        const glm::vec4 bulbWorld = lampModel * glm::vec4(0.0f, LAMP_LIGHT_HEIGHT, 0.0f, 1.0f);
        lampPosEye[i] = glm::vec3(view * bulbWorld);   // point -> w = 1 -> moves with the camera
        bulbs.push_back(glm::vec3(bulbWorld));
        // small flicker: two sine waves of different speed, different for every lamp
        const float flicker = 0.06f * std::sin(elapsedTime * 13.0f + i * 1.7f)
                            + 0.04f * std::sin(elapsedTime * 29.0f + i * 3.1f);
        lampIntensity[i] = lampsOn ? 1.5f + flicker : 0.0f;
    }
    glUniform1i(lampCountLoc, static_cast<GLint>(lampObjects.size()));
    glUniform3fv(lampPosEyeLoc, static_cast<GLsizei>(lampObjects.size()), glm::value_ptr(lampPosEye[0]));
    glUniform1fv(lampIntensityLoc, static_cast<GLsizei>(lampObjects.size()), lampIntensity);
```
The bulb position is computed from the lamp object's own matrix rather than from `lampSpots`. If the lamp is moved (step 14) or the scene is rotated (Q/E), its light follows. `glm::value_ptr(lampPosEye[0])` works for the whole array, because `glm::vec3` is three tightly packed floats and the array elements lie one after another in memory.

**8.6 `renderScene`, bulbs.** Find:
```cpp
    mySkyBox.Draw(skyboxShader, view, projection);
```
Add after:
```cpp

    if (lampsOn) {
        // the bulbs: bright dots, they are the light source itself
        debugDraw.drawPath(bulbs, glm::vec3(1.0f, 0.85f, 0.5f), view, projection, 24.0f, false);
    }
```
The last argument `false` means the points are not connected with lines.

**8.7 `shaders/basic.frag`, uniforms.** Under the `flatShading` uniform, add:
```glsl

// street lamps: point lights (README step 8)
const int MAX_LAMPS = 4;
uniform int   lampCount;
uniform vec3  lampPosEye[MAX_LAMPS];      // eye space
uniform float lampIntensity[MAX_LAMPS];   // 0 = off, about 1.5 = on (the flicker changes it a little)
uniform vec3  lampColor;
```

**8.8 `shaders/basic.frag`, lighting.** In `main()`, find:
```glsl
    vec3 I = normalize(fPosEye);                    // camera → fragment (incident ray)
```
Add before it:
```glsl
    // 3. street lamps (point lights): light in every direction, fades with distance
    for (int i = 0; i < lampCount; i++) {
        vec3 toLamp = lampPosEye[i] - fPosEye;
        float d = length(toLamp);
        float att = 1.0 / (1.0 + 0.14 * d + 0.07 * d * d);   // Lab 8 table, ~32 units
        color += lampIntensity[i] * att * blinnPhong(toLamp / d, N, V, lampColor, texColor);
    }

```
`toLamp / d` is the normalised direction toward the lamp. It is computed this way because we already need `d` for the attenuation.

**Test.**
- Four lamps stand at the corners of the square, each with a glowing bulb and a warm pool of light on the grass and on the nearby walls.
- **L** switches them off: the bulbs disappear and the pools go dark.
- The lights flicker very slightly.

---

### Step 9 — Wind

**Why.** Wind is done in the vertex shader. Every vertex of a tree is pushed along +X by an amount that grows with the square of its height in the model. The trunk's base (height 0) stays on the ground and the top bends the most, which is how a tree bends.

A sine wave over time makes the push vary like gusts. Adding the world position to the sine's phase makes neighbouring trees move out of step, instead of the whole forest swaying in perfect unison.

Two details make it consistent:
1. Each object has a `sway` value, so only trees bend (0 = rigid, 1 = tree). It is sent per object exactly like `reflectivity`.
2. The **same** bending must run in `depth.vert`. Otherwise the shadow is computed for an unbent tree, and the tree "detaches" from its own shadow.

The same `windStrength` also slants the rain (step 12) and speeds up the windmill.

**9.1 `src/scene/Scene.hpp`.** In `struct SceneObject`, find:
```cpp
        float reflectivity = 0.0f;
    };
```
Replace with:
```cpp
        float reflectivity = 0.0f;
        float sway = 0.0f;              // wind: 0 = rigid, 1 = bends like a tree (README step 9)
    };
```
In `struct SceneUniforms`, find:
```cpp
        GLint reflectivity = -1;
    };
```
Replace with:
```cpp
        GLint reflectivity = -1;
        GLint sway = -1;
    };
```

**9.2 `src/scene/Scene.cpp`.** In `Scene::draw`, find:
```cpp
            glUniform1f(uniforms.reflectivity, object.reflectivity);
```
Add after:
```cpp
            glUniform1f(uniforms.sway, object.sway);
```

**9.3 `src/scene/ShadowMap.h`.** Find:
```cpp
        Shader& getShader();
```
Add before it:
```cpp
        // wind uniforms of the depth shader; call between beginDepthPass and the draw
        void setWind(float time, float windStrength);

```
Find:
```cpp
        GLint modelLoc = -1;
    };
```
Replace with:
```cpp
        GLint modelLoc = -1;
        GLint timeLoc = -1;
        GLint windStrengthLoc = -1;
        GLint swayLoc = -1;
    };
```

**9.4 `src/scene/ShadowMap.cpp`.** In `init`, find:
```cpp
        modelLoc      = glGetUniformLocation(depthShader.shaderProgram, "model");
```
Add after:
```cpp
        timeLoc         = glGetUniformLocation(depthShader.shaderProgram, "time");
        windStrengthLoc = glGetUniformLocation(depthShader.shaderProgram, "windStrength");
        swayLoc         = glGetUniformLocation(depthShader.shaderProgram, "sway");
```
Find:
```cpp
    Shader& ShadowMap::getShader() {
```
Add before it:
```cpp
    void ShadowMap::setWind(float time, float windStrength) {
        glUniform1f(timeLoc, time);
        glUniform1f(windStrengthLoc, windStrength);
    }

```
In `getUniforms`, find:
```cpp
        uniforms.model = modelLoc;
```
Add after:
```cpp
        uniforms.sway  = swayLoc;        // trees bend in the shadow pass too
```

**9.5 `shaders/depth.vert`.** Replace the whole file with:
```glsl
// depth.vert
#version 410 core
layout(location = 0) in vec3 vPosition;

uniform mat4 lightSpaceTrMatrix;
uniform mat4 model;

// same wind as basic.vert, so the shadows sway with the trees
uniform float time;
uniform float windStrength;
uniform float sway;

vec4 applyWind(vec4 worldPos)
{
    float height = max(vPosition.y, 0.0);
    float phase  = time * 1.7 + worldPos.x * 0.35 + worldPos.z * 0.25;
    float gust   = 0.6 + 0.4 * sin(phase);
    worldPos.x  += sway * windStrength * gust * 0.02 * height * height;
    return worldPos;
}

void main()
{
    gl_Position = lightSpaceTrMatrix * applyWind(model * vec4(vPosition, 1.0));
}
```

**9.6 `shaders/basic.vert`.** Find:
```glsl
uniform mat4 lightSpaceTrMatrix;
```
Add after:
```glsl

// wind (README step 9)
uniform float time;           // seconds since start
uniform float windStrength;   // 0 = calm
uniform float sway;           // per object: 0 = rigid (houses), 1 = bends (trees)

// bends the top of an object along +X; the base (y = 0 in the model) stays put
vec4 applyWind(vec4 worldPos)
{
    float height = max(vPosition.y, 0.0);
    float phase  = time * 1.7 + worldPos.x * 0.35 + worldPos.z * 0.25;   // neighbours move out of step
    float gust   = 0.6 + 0.4 * sin(phase);
    worldPos.x  += sway * windStrength * gust * 0.02 * height * height;
    return worldPos;
}
```
Then find the first line of `main()`:
```glsl
    vec4 posEye = view * model * vec4(vPosition, 1.0);
```
Replace with:
```glsl
    vec4 worldPos = applyWind(model * vec4(vPosition, 1.0));
    vec4 posEye = view * worldPos;
```
And find:
```glsl
    fPosLightSpace = lightSpaceTrMatrix * model * vec4(vPosition, 1.0);
```
Replace with:
```glsl
    fPosLightSpace = lightSpaceTrMatrix * worldPos;
```
The bent world position is used for both the camera and the shadow lookup, so they agree.

**9.7 Globals** in the *README features* block:
```cpp
float windStrength = 1.0f;           // [ and ] (step 9)
GLint timeLoc, windStrengthLoc;
```

**9.8 Keys.** In `keyboardCallback`, after the `GLFW_KEY_L` case, add:
```cpp

            case GLFW_KEY_LEFT_BRACKET:    // less wind
                windStrength = std::max(0.0f, windStrength - 0.5f);
                break;

            case GLFW_KEY_RIGHT_BRACKET:   // more wind
                windStrength = std::min(4.0f, windStrength + 0.5f);
                break;
```

**9.9 Uniform locations.** In `initUniforms`, after the `sceneUniforms.reflectivity` line, add:
```cpp
    sceneUniforms.sway         = glGetUniformLocation(myBasicShader.shaderProgram, "sway");
```
After the `lampColorLoc` / `glUniform3f(lampColorLoc, …)` lines, add:
```cpp
    timeLoc          = glGetUniformLocation(myBasicShader.shaderProgram, "time");
    windStrengthLoc  = glGetUniformLocation(myBasicShader.shaderProgram, "windStrength");
```

**9.10 `renderScene`.** Find:
```cpp
    shadowMap.beginDepthPass(lightSpace);
```
Add after:
```cpp
    shadowMap.setWind(elapsedTime, windStrength);
```
(`beginDepthPass` makes the depth shader the active program, so the wind uniforms land in the right program.)

After the three fog lines in the main pass, add:
```cpp
    glUniform1f(timeLoc, elapsedTime);
    glUniform1f(windStrengthLoc, windStrength);
```

**9.11 Which objects sway.** At the end of `initModels` (after the lamp loop), add:
```cpp

    // step 9: trees bend in the wind
    for (gps::SceneObject& object : scene.getObjects()) {
        if (object.modelName == "tree") object.sway = 1.0f;
    }
```

**9.12 Windmill speed follows the wind.** In `updateWorld`, find:
```cpp
    bladeAngle += 60.0f * dt;   // degrees per second (step 9 ties this to the wind)
```
Replace with:
```cpp
    // the blades turn faster in stronger wind
    bladeAngle += (20.0f + 40.0f * windStrength) * dt;
```

**Test.**
- The tree's top sways gently, and its shadow sways with it.
- Pressing **]** a few times makes the tree bend clearly and the windmill spin faster.
- **[** down to 0 stops the swaying, and the windmill keeps turning slowly.

---

### Step 10 — Collision detection

**Why.** The camera must not fly through buildings. Every object gets a **collision circle** on the ground: its centre is the object's position and its radius is set per model. The camera is a circle too (`CAMERA_RADIUS`). Two circles overlap when the distance between their centres is less than the sum of their radii, and only X and Z are compared, so walls stop you at any height.

The object's position is column 3 of its model matrix (`transform[3]`), multiplied by `sceneTransform` so it follows the Q/E rotation.

When a move collides, the code tries the X part and the Z part of the move separately. This lets the camera **slide** along a wall instead of sticking to it. `CAMERA_MIN_HEIGHT` stops the camera from going under the ground.

**10.1 `src/scene/Scene.hpp`.** In `SceneObject`, after the `sway` line, add:
```cpp
        float collisionRadius = 0.0f;   // 0 = the camera can walk through it (README step 10)
```

**10.2 Constants.** In the *settings* section of `main.cpp`, find:
```cpp
constexpr float FIELD_OF_VIEW = 55.0f;          // degrees, vertical
```
Add before it:
```cpp
constexpr float CAMERA_RADIUS = 0.5f;           // collision: the camera is a circle this wide
constexpr float CAMERA_MIN_HEIGHT = 0.5f;       // never below the ground

```

**10.3 Helper**, right above `void keyboardCallback(`:
```cpp
// step 10: is the point inside any object's collision circle (on the ground plane)?
bool collides(glm::vec3 point) {
    const glm::mat4 sceneTransform = glm::rotate(glm::mat4(1.0f), glm::radians(sceneRotation), glm::vec3(0, 1, 0));
    for (const gps::SceneObject& object : scene.getObjects()) {
        if (object.collisionRadius <= 0.0f) continue;
        const glm::vec3 centre = glm::vec3(sceneTransform * object.transform[3]);   // column 3 = position
        const float distance = glm::length(glm::vec2(point.x - centre.x, point.z - centre.z));
        if (distance < object.collisionRadius + CAMERA_RADIUS) {
            return true;
        }
    }
    return false;
}
```

**10.4 `processMovement`.** Find:
```cpp
    const float step = speed * dt;

    if (pressedKeys[GLFW_KEY_W]) myCamera.move(gps::MOVE_FORWARD,  step);
    if (pressedKeys[GLFW_KEY_S]) myCamera.move(gps::MOVE_BACKWARD, step);
    if (pressedKeys[GLFW_KEY_A]) myCamera.move(gps::MOVE_LEFT,     step);
    if (pressedKeys[GLFW_KEY_D]) myCamera.move(gps::MOVE_RIGHT,    step);
}
```
Replace with:
```cpp
    const float step = speed * dt;

    const glm::vec3 before = myCamera.getPosition();

    if (pressedKeys[GLFW_KEY_W]) myCamera.move(gps::MOVE_FORWARD,  step);
    if (pressedKeys[GLFW_KEY_S]) myCamera.move(gps::MOVE_BACKWARD, step);
    if (pressedKeys[GLFW_KEY_A]) myCamera.move(gps::MOVE_LEFT,     step);
    if (pressedKeys[GLFW_KEY_D]) myCamera.move(gps::MOVE_RIGHT,    step);

    // step 10: collision. Try the whole move, then only X, then only Z (slide along walls)
    glm::vec3 after = myCamera.getPosition();
    after.y = std::max(after.y, CAMERA_MIN_HEIGHT);
    if (collides(after)) {
        const glm::vec3 onlyX(after.x, after.y, before.z);
        const glm::vec3 onlyZ(before.x, after.y, after.z);
        if      (!collides(onlyX)) after = onlyX;
        else if (!collides(onlyZ)) after = onlyZ;
        else                       after = glm::vec3(before.x, after.y, before.z);
    }
    myCamera.setPosition(after);
}
```
The camera animation (P) returns earlier in this function, so the scripted flight is not affected by collisions.

**10.5 Radii.** At the end of `initModels`, after the sway loop, add:
```cpp

    // step 10: collision circles (radius on the ground, in world units)
    for (gps::SceneObject& object : scene.getObjects()) {
        if      (object.modelName == "stall")        object.collisionRadius = 4.0f;
        else if (object.modelName == "house")        object.collisionRadius = 5.0f;
        else if (object.modelName == "cottage")      object.collisionRadius = 6.5f;
        else if (object.modelName == "tree")         object.collisionRadius = 1.5f;
        else if (object.modelName == "teapot")       object.collisionRadius = 1.5f;
        else if (object.modelName == "windmillBody") object.collisionRadius = 2.4f;
        else if (object.modelName == "lamp")         object.collisionRadius = 0.3f;
    }
```
The radii come from the models' sizes. For example, `house.obj` is 9 × 7.2 units, so a circle of about 5 fits it. For a new model, open the `.obj` in any viewer, or look at the min/max of its `v` lines, and use about half of the larger side.

**Test.**
- Walk (W) toward the tree from the start position. The camera stops about 2 units before the trunk.
- Walk diagonally into the house wall. The camera slides along the wall instead of stopping dead.
- Fly down with the mouse. The camera stops half a unit above the ground.

---

### Step 11 — Procedural forest and rocks

**Why.** Placing 70 objects by hand would be tedious, and a generated layout counts as *objects generation*. Each item gets a random angle and distance from the village centre (a ring between `minRadius` and `maxRadius`), a random rotation and a random scale. It is accepted only if it keeps `spacing` units from everything already placed, the hand-placed buildings included. This is called *rejection sampling*.

The random generator is `std::mt19937` with a **fixed seed (42)**. The layout looks random but is the same every run, which matters for screenshots and for the presentation. Change the seed to get a different forest. Each generated tree also gets `sway` and a collision circle scaled with the tree.

**11.1 Global** in the *README features* block:
```cpp
size_t firstScatteredObject = 0;     // objects from this index on are the generated forest
```

**11.2 Function.** Put it right above the comment `// the scene content: which models exist and where they stand`, which is just above `void initModels()`:
```cpp
// step 11: trees and rocks at random spots around the village.
// Fixed seed -> the same "random" layout every run.
void scatterNature() {
    scene.loadModel("rock", "assets/models/scene/rock.obj");

    std::mt19937 rng(42);
    std::uniform_real_distribution<float> angle(0.0f, glm::two_pi<float>());
    std::uniform_real_distribution<float> rotation(0.0f, 360.0f);
    std::uniform_real_distribution<float> treeScale(0.8f, 1.4f);
    std::uniform_real_distribution<float> rockScale(0.6f, 1.8f);

    // ground positions already used: start with every object that has a collision circle
    std::vector<glm::vec3> taken;
    for (const gps::SceneObject& object : scene.getObjects()) {
        if (object.collisionRadius > 0.0f) taken.push_back(glm::vec3(object.transform[3]));
    }
    auto isFree = [&](glm::vec3 p, float minDistance) {
        for (const glm::vec3& q : taken) {
            if (glm::length(glm::vec2(p.x - q.x, p.z - q.z)) < minDistance) return false;
        }
        return true;
    };

    // tries several random spots per item; gives up on an item after 100 misses
    auto scatter = [&](const std::string& model, int count, float minRadius, float maxRadius,
                       std::uniform_real_distribution<float>& scale, float radius, float sway, float spacing) {
        std::uniform_real_distribution<float> distance(minRadius, maxRadius);
        for (int placed = 0, tries = 0; placed < count && tries < count * 100; tries++) {
            const float a = angle(rng);
            const float d = distance(rng);
            const glm::vec3 p(std::cos(a) * d, 0.0f, std::sin(a) * d);
            if (!isFree(p, spacing)) continue;

            const float s = scale(rng);
            const size_t index = scene.place(model, "", p, rotation(rng), s);
            scene.getObjects()[index].collisionRadius = radius * s;
            scene.getObjects()[index].sway = sway;
            taken.push_back(p);
            placed++;
        }
    };

    //       model   count  from  to    scale      radius sway spacing
    scatter("tree",  45,    28.0f, 75.0f, treeScale, 1.5f, 1.0f, 5.0f);
    scatter("rock",  25,    16.0f, 75.0f, rockScale, 1.2f, 0.0f, 4.0f);
}
```
The two lambdas (`[&](…) {…}`) are small local functions that can read and change the variables around them (`taken`, `rng`) by reference. They keep `scatterNature` short without adding globals.

**11.3 Call it.** At the very end of `initModels`, after the radius loop, add:
```cpp

    // step 11: procedural forest and rocks
    firstScatteredObject = scene.getObjects().size();
    scatterNature();
```
It must run *after* the radius loop, because `scatterNature` uses the collision circles to keep away from the buildings.

**Test.**
- A forest surrounds the village and fades into the fog. Rocks lie between the trees and closer to the houses.
- The trees sway in the wind, and you cannot walk through them.
- Restart the program: the layout is exactly the same.

---

### Step 12 — Rain (particle system)

**Why.** Rain is a *particle system*: many tiny independent objects, each with a position that is updated every frame. There are 6000 drops, but only in a 60 × 60 box around the camera. Wherever you go it rains around you, while the GPU only ever draws 6000 lines.

When a drop reaches the ground, or the camera moves so that it ends up outside the box, it is **recycled**: moved back to a random spot near the top. No memory is allocated after start-up.

Each drop is drawn as a short line (`GL_LINES`, two vertices per drop) pointing along its velocity, so it leans with the wind. The vertex buffer is created once with `GL_DYNAMIC_DRAW` and refilled every frame with `glBufferSubData`.

Drops are semi-transparent, which needs **blending**. They must be hidden by houses but must not hide each other or the scene, so the depth *test* stays on while depth *writing* is turned off with `glDepthMask(GL_FALSE)`.

**12.1 Create `src/effects/Rain.hpp`:**
```cpp
#ifndef Rain_hpp
#define Rain_hpp

#include "engine/Shader.hpp"

#include <glm/glm.hpp>

#include <random>
#include <string>
#include <vector>

namespace gps {

    // Rain as a particle system: every drop is a short line that falls,
    // is pushed sideways by the wind, and is moved back to the top when it
    // reaches the ground. Drops only exist in a box around the camera,
    // so a few thousand are enough to look like rain everywhere.
    class Rain {

    public:
        // load the shader and create the buffers; needs an OpenGL context
        void init(const std::string& vertexShaderPath, const std::string& fragmentShaderPath,
                  int dropCount = 6000);
        void destroy();

        // move every drop; wind = sideways speed along +X (same direction as the trees bend)
        void update(float dt, glm::vec3 cameraPosition, float wind);

        // draw the drops as lines; call after the opaque scene
        void draw(const glm::mat4& view, const glm::mat4& projection);

        bool enabled = false;

    private:
        glm::vec3 randomDrop(glm::vec3 around, bool anyHeight);

        std::vector<glm::vec3> drops;      // bottom end of every drop, world space
        std::vector<glm::vec3> vertices;   // 2 per drop, rebuilt every frame
        glm::vec3 slant = glm::vec3(0.0f, 0.6f, 0.0f);   // bottom -> top of a drop

        std::mt19937 rng{7};

        Shader shader;
        GLuint vao = 0;
        GLuint vbo = 0;
        GLint viewLoc = -1;
        GLint projectionLoc = -1;

        static constexpr float AREA   = 30.0f;   // drops within +-AREA of the camera (x and z)
        static constexpr float HEIGHT = 25.0f;   // drops start this high above the camera
        static constexpr float SPEED  = 18.0f;   // falling speed, units per second
    };
}

#endif /* Rain_hpp */
```

**12.2 Create `src/effects/Rain.cpp`:**
```cpp
#include "Rain.hpp"

#include <glm/gtc/type_ptr.hpp>

namespace gps {

    void Rain::init(const std::string& vertexShaderPath, const std::string& fragmentShaderPath,
                    int dropCount) {
        shader.loadShader(vertexShaderPath, fragmentShaderPath);
        viewLoc       = glGetUniformLocation(shader.shaderProgram, "view");
        projectionLoc = glGetUniformLocation(shader.shaderProgram, "projection");

        drops.resize(dropCount);
        for (glm::vec3& drop : drops) {
            drop = randomDrop(glm::vec3(0.0f), true);
        }
        vertices.resize(drops.size() * 2);

        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        // GL_DYNAMIC_DRAW: the data changes every frame
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(glm::vec3), nullptr, GL_DYNAMIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);
        glBindVertexArray(0);
    }

    void Rain::destroy() {
        if (vbo != 0) { glDeleteBuffers(1, &vbo);      vbo = 0; }
        if (vao != 0) { glDeleteVertexArrays(1, &vao); vao = 0; }
    }

    glm::vec3 Rain::randomDrop(glm::vec3 around, bool anyHeight) {
        std::uniform_real_distribution<float> horizontal(-AREA, AREA);
        std::uniform_real_distribution<float> vertical(0.0f, HEIGHT);
        const float y = anyHeight ? vertical(rng) : HEIGHT;
        return glm::vec3(around.x + horizontal(rng), around.y + y - 5.0f, around.z + horizontal(rng));
    }

    void Rain::update(float dt, glm::vec3 cameraPosition, float wind) {
        if (!enabled) {
            return;
        }
        const glm::vec3 velocity(wind * 4.0f, -SPEED, 0.0f);
        // the drop is drawn along its velocity, so it leans with the wind
        slant = -glm::normalize(velocity) * 0.6f;

        for (glm::vec3& drop : drops) {
            drop += velocity * dt;

            const bool belowGround = drop.y < 0.0f;
            const bool tooFar = glm::abs(drop.x - cameraPosition.x) > AREA ||
                                glm::abs(drop.z - cameraPosition.z) > AREA;
            if (belowGround || tooFar) {
                drop = randomDrop(cameraPosition, !belowGround);   // recycle: no new memory
            }
        }
    }

    void Rain::draw(const glm::mat4& view, const glm::mat4& projection) {
        if (!enabled) {
            return;
        }
        for (size_t i = 0; i < drops.size(); i++) {
            vertices[2 * i]     = drops[i];
            vertices[2 * i + 1] = drops[i] + slant;
        }

        shader.useShaderProgram();
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));

        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferSubData(GL_ARRAY_BUFFER, 0, vertices.size() * sizeof(glm::vec3), vertices.data());

        // see-through lines that are hidden by objects but do not hide anything themselves
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        glDrawArrays(GL_LINES, 0, (GLsizei)vertices.size());
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);

        glBindVertexArray(0);
    }
}
```
A drop that fell through the ground respawns at the top (`anyHeight = false`). A drop that left the box sideways respawns at a random height (`anyHeight = true`), so walking into new territory does not start with an empty sky that fills from the top.

**12.3 Create `shaders/rain.vert`:**
```glsl
#version 410 core

// rain drops: line end points already in world space

layout(location = 0) in vec3 vPosition;

uniform mat4 view;
uniform mat4 projection;

void main()
{
    gl_Position = projection * view * vec4(vPosition, 1.0);
}
```

**12.4 Create `shaders/rain.frag`:**
```glsl
#version 410 core

out vec4 fColor;

void main()
{
    fColor = vec4(0.65, 0.7, 0.8, 0.35);   // pale blue-grey, mostly see-through
}
```

**12.5 `CMakeLists.txt`.** Find:
```cmake
        #skybox
        src/engine/SkyBox.cpp
)
```
Replace with:
```cmake
        #skybox
        src/engine/SkyBox.cpp

        # effects (README step 12)
        src/effects/Rain.cpp
)
```
Then reload CMake. CLion shows a banner; otherwise use *Tools → CMake → Reload CMake Project*.

**12.6 `main.cpp`.** Find:
```cpp
#include "debug/Telemetry.hpp"
```
Add after:
```cpp
#include "effects/Rain.hpp"
```
In the *README features* block add:
```cpp
gps::Rain rain;                      // R (step 12)
```
In `initShaders`, after the `skyboxShader.loadShader(...)` line, add:
```cpp
    rain.init("shaders/rain.vert", "shaders/rain.frag");
```
In `cleanup`, after `debugDraw.destroy();`, add:
```cpp
    rain.destroy();
```
At the end of `updateWorld` (after the windmill lines), add:
```cpp

    rain.update(dt, myCamera.getPosition(), windStrength);
```
In `renderScene`, right after `mySkyBox.Draw(skyboxShader, view, projection);`, add:
```cpp

    rain.draw(view, projection);
```
It is drawn after the sky so the drops blend over the sky as well, and before the bulbs so the bulbs stay bright.

In `keyboardCallback`, after the `GLFW_KEY_RIGHT_BRACKET` case, add:
```cpp

            case GLFW_KEY_R:       // rain on / off
                rain.enabled = !rain.enabled;
                break;
```
Make the air thicker when it rains by replacing `fogDensityNow` (from step 3) with:
```cpp
float fogDensityNow() {
    if (!fogEnabled) return 0.0f;
    float density = 0.02f;
    if (rain.enabled) density += 0.015f;                 // rain makes the air thicker
    return density;
}
```
`fogDensityNow` now uses `rain`, so the `gps::Rain rain;` global must be **above** it. The *README features* block is above `keyboardCallback`, so this holds if you followed the steps.

**Test.**
- **R** starts the rain: slanted, see-through streaks over everything, including the sky, and the fog thickens.
- **]** slants the drops more.
- Walking around keeps you inside the rain, and the drops disappear behind houses.

---

### Step 13 — Day / night

**Why.** The project already has both procedural skies, `assets/skybox/night` and `assets/skybox/day`. Both are generated with the sun/moon in the same direction, `(0, 1, 1)`, which matches `lighting.sun.direction`, so the shadows point the right way in both. Switching to day changes four things together: the sky cube map (both for the background *and* for the teapot's reflections), the sun colour, the fog colour and density, and the lamps (on at night, off by day).

If `assets/skybox/day` is missing, generate it with:
```bash
python3 tools/skygen.py day 2048 assets/skybox/day
```

**13.1 Second sky.** Find:
```cpp
gps::SkyBox mySkyBox;
gps::Shader skyboxShader;
```
Replace with:
```cpp
gps::SkyBox mySkyBox;                // night sky
gps::SkyBox myDaySkyBox;             // day sky (README step 13)
gps::Shader skyboxShader;
```
In `initSkybox`, after `mySkyBox.Load(faces);`, add:
```cpp

    std::vector<const GLchar*> dayFaces = {
        "assets/skybox/day/right.png",  "assets/skybox/day/left.png",
        "assets/skybox/day/top.png",    "assets/skybox/day/bottom.png",
        "assets/skybox/day/back.png",   "assets/skybox/day/front.png"
    };
    myDaySkyBox.Load(dayFaces);
```

**13.2 Global** in the *README features* block:
```cpp
bool isNight = true;                 // M (step 13)
```

**13.3 Helpers.** Replace `fogColorNow` and `fogDensityNow` with these, and add `applyTimeOfDay` above them:
```cpp
// step 13: sun colour, fog colour and lamps for day or night
void applyTimeOfDay() {
    if (isNight) {
        lighting.sun.color = glm::vec3(0.2f, 0.2f, 0.25f);   // dim, bluish moonlight
        lampsOn = true;
    } else {
        lighting.sun.color = glm::vec3(1.0f, 0.95f, 0.85f);  // warm daylight
        lampsOn = false;
    }
}

glm::vec3 fogColorNow() {
    return isNight ? glm::vec3(0.02f, 0.025f, 0.04f)   // linear values: the framebuffer is sRGB
                   : glm::vec3(0.55f, 0.6f, 0.68f);
}

float fogDensityNow() {
    if (!fogEnabled) return 0.0f;
    float density = isNight ? 0.02f : 0.008f;
    if (rain.enabled) density += 0.015f;                 // rain makes the air thicker
    return density;
}
```

**13.4 Key.** In `keyboardCallback`, after the `GLFW_KEY_G` case, add:
```cpp

            case GLFW_KEY_M:       // day <-> night
                isNight = !isNight;
                applyTimeOfDay();
                break;
```

**13.5 Start state.** At the end of `initUniforms`, after the `lighting.flashlight.color = …` line, add:
```cpp
    applyTimeOfDay();
```

**13.6 `renderScene`.** Find the two unit-4 lines from step 2:
```cpp
    glActiveTexture(GL_TEXTURE4);                                    // new
    glBindTexture(GL_TEXTURE_CUBE_MAP, mySkyBox.GetTextureId());     // new
```
Replace with:
```cpp
    gps::SkyBox& sky = isNight ? mySkyBox : myDaySkyBox;
    glActiveTexture(GL_TEXTURE4);
    glBindTexture(GL_TEXTURE_CUBE_MAP, sky.GetTextureId());
```
And find:
```cpp
    mySkyBox.Draw(skyboxShader, view, projection);
```
Replace with:
```cpp
    sky.Draw(skyboxShader, view, projection);
```
`gps::SkyBox& sky` is a *reference*: another name for whichever of the two skyboxes is current. Nothing is copied.

**Test.**
- **M** switches to a blue sky with clouds, bright warm light, light grey haze, lamps off, and a teapot that reflects the day sky.
- **M** again returns to night with the lamps on.
- **L** still overrides the lamps in both modes.

---

### Step 14 — Select, move, rotate and scale objects

**Why.** This completes the *scaling, translation, rotation* requirement with direct user manipulation. **N** walks through the hand-placed objects (the generated forest is skipped, otherwise you would press N 70 times). The arrows, Z/X and =/- change the selected object's model matrix every frame while held, scaled by `dt`.

The *order* of the matrix multiplication decides what happens:
- `translate(…) * transform`: the translation is applied **after** the object's own matrix, so it moves the object along the **world** axes. "Right arrow" always means +X, however the object is turned.
- `transform * rotate(…)` and `transform * scale(…)`: these are applied **before** the object's matrix, in the object's own space, so the object turns and grows **around its own origin** and stays where it is.

The windmill blades are skipped by N, because their matrix is recomputed from the body every frame. Select the body instead, and the blades follow.

**14.1 Constants** in the settings section, before `CAMERA_RADIUS`:
```cpp
constexpr float OBJECT_MOVE_SPEED   = 4.0f;     // selected object: units per second (arrows)
constexpr float OBJECT_ROTATE_SPEED = 90.0f;    // degrees per second (Z / X)
constexpr float OBJECT_SCALE_SPEED  = 0.8f;     // scale factor change per second (= / -)

```

**14.2 Global** in the *README features* block:
```cpp
int selectedObject = -1;             // N (step 14): -1 = nothing selected
```

**14.3 Helper**, right above `void keyboardCallback(`:
```cpp
// step 14: N walks through the hand-placed objects, then back to "nothing"
void selectNextObject() {
    const auto& objects = scene.getObjects();
    do {
        selectedObject++;
        if (selectedObject >= static_cast<int>(firstScatteredObject)) {
            selectedObject = -1;
            std::cout << "\nSelected: nothing" << std::endl;
            return;
        }
        // the blades follow the windmill body, they are not moved on their own
    } while (static_cast<size_t>(selectedObject) == windmillBlades);
    std::cout << "\nSelected: " << objects[selectedObject].modelName << std::endl;
}
```

**14.4 Key.** In `keyboardCallback`, after the `GLFW_KEY_R` case, add:
```cpp

            case GLFW_KEY_N:       // select the next hand-placed object (then nothing)
                selectNextObject();
                break;
```

**14.5 `processMovement`.** Find the end of the collision code from step 10:
```cpp
    myCamera.setPosition(after);
}
```
Replace with:
```cpp
    myCamera.setPosition(after);

    // step 14: move / rotate / scale the selected object
    if (selectedObject >= 0) {
        gps::SceneObject& object = scene.getObjects()[selectedObject];
        const bool shift = pressedKeys[GLFW_KEY_LEFT_SHIFT];

        glm::vec3 move(0.0f);
        if (pressedKeys[GLFW_KEY_RIGHT]) move.x += 1.0f;
        if (pressedKeys[GLFW_KEY_LEFT])  move.x -= 1.0f;
        if (pressedKeys[GLFW_KEY_UP])    { if (shift) move.y += 1.0f; else move.z -= 1.0f; }   // Shift: up / down
        if (pressedKeys[GLFW_KEY_DOWN])  { if (shift) move.y -= 1.0f; else move.z += 1.0f; }
        // translate on the LEFT: moves in world axes, whatever the object's rotation
        object.transform = glm::translate(glm::mat4(1.0f), move * OBJECT_MOVE_SPEED * dt) * object.transform;

        // rotate / scale on the RIGHT: happens in the object's own space, around its own origin
        float turn = 0.0f;
        if (pressedKeys[GLFW_KEY_Z]) turn += OBJECT_ROTATE_SPEED * dt;
        if (pressedKeys[GLFW_KEY_X]) turn -= OBJECT_ROTATE_SPEED * dt;
        object.transform = glm::rotate(object.transform, glm::radians(turn), glm::vec3(0.0f, 1.0f, 0.0f));

        float factor = 1.0f;
        if (pressedKeys[GLFW_KEY_EQUAL]) factor *= 1.0f + OBJECT_SCALE_SPEED * dt;
        if (pressedKeys[GLFW_KEY_MINUS]) factor /= 1.0f + OBJECT_SCALE_SPEED * dt;
        object.transform = glm::scale(object.transform, glm::vec3(factor));
        object.collisionRadius *= factor;
    }
}
```
`glm::rotate(m, angle, axis)` returns `m * R`, and `glm::scale(m, s)` returns `m * S`, which is why they apply in the object's own space. The collision circle is scaled along with the object.

**14.6 Marker.** In `renderScene`, after the `if (lampsOn) { … }` bulbs block, add:
```cpp

    if (selectedObject >= 0) {
        // a green dot at the selected object's origin, drawn on top of everything
        const glm::vec3 position = glm::vec3(sceneTransform * scene.getObjects()[selectedObject].transform[3]);
        glDisable(GL_DEPTH_TEST);
        debugDraw.drawPoint(position + glm::vec3(0.0f, 0.3f, 0.0f), glm::vec3(0.2f, 1.0f, 0.3f), view, projection, 20.0f);
        glEnable(GL_DEPTH_TEST);
    }
```
The depth test is off for the dot because most objects' origin is inside their own geometry; the tree's, for example, is inside the trunk.

**Test.**
- **N** prints `Selected: stall` in the terminal, and a green dot appears at the stall's base.
- Holding **→** slides it to the right. **Z** turns it in place, and **=** makes it bigger.
- Pressing **N** repeatedly goes through house, tree, cottage, ground, teapot, windmillBody and the four lamps, then `nothing`.
- A moved lamp takes its light with it, and a moved windmill takes its blades.

---

### After the last step: a final check

When you have done all the steps:

1. Build from scratch (*Build → Rebuild Project*). There must be no warnings from `main.cpp`. The template files `Mesh.cpp` and `Model3D.cpp` have a few old `-Wshadow`/sign warnings; those are harmless.
2. Run and press every key in the table in section 2.
3. Watch the terminal: no `INVALID_ENUM` or `INVALID_OPERATION` lines may appear.
4. Commit and push:
   ```bash
   git add -A
   git commit -m "Village: fog, rain, wind, lamps, windmill, collisions, day/night"
   git push
   ```

---

## 8. Assets

| Asset | Source | Notes |
|---|---|---|
| ground, house, tree, rock, crate, fence, road, sand, water + textures | course / earlier labs | in `assets/models/scene` |
| stall | Lab 5 | `stall_texture.png` loaded by hand |
| cottage | downloaded (free model) | only `Cottage_Clean_Base_Color.png` is used. The 7 PBR maps (~71 MB) can be deleted to make the repo smaller. |
| teapot | course | `bricks2.jpg` diffuse, `bricks2_spec.jpg` specular (loaded, not used by the shader) |
| night / day sky | `tools/skygen.py` (procedural) | `python3 tools/skygen.py night 2048 assets/skybox/night` |
| windmill, lamp | `tools/propgen.py` (procedural) | `python3 tools/propgen.py` |

**Adding any downloaded model** (`.obj` + `.mtl` + textures):

1. Put the folder in `assets/models/<name>/`.
2. Check that the `.mtl` uses `map_Kd` with a relative texture path.
3. Call `scene.loadModel("<name>", "assets/models/<name>/<file>.obj")` and `scene.place(...)`.

If the model is huge or tiny, pass a scale to `place`. If it lies on its side, it was exported Z-up: rotate it −90° around X, or re-export it Y-up from Blender.

---

## 9. The documentation (mandatory)

The documentation follows the usual structure of the GP project report. Below is what to write in each chapter and which part of this project it describes, so the documentation can be written mostly from this README and `docs/CODEBASE.md`.

1. **Contents.**
2. **Subject specification.** Restate the requirement (photorealistic presentation of 3D objects with OpenGL, user manipulation by mouse and keyboard) and the concept from section 5.
3. **Scenario.**
   - 3.1 *Scene and objects description*: the table and map from section 5, plus screenshots at night, by day, in rain and with fog.
   - 3.2 *Functionalities*: the controls table from section 2, explained per feature.
4. **Implementation details.**
   - 4.1 *Functions and special algorithms*, one subsection each:
     - Camera and Bézier animation: the constant-speed formula.
     - Blinn-Phong in eye space: the three light types and their attenuation.
     - Shadow mapping: two passes, bias, PCF.
     - Environment mapping: reflect, then eye→world with `transpose(mat3(view))`.
     - Fog: the exp² formula.
     - Flat shading with `dFdx`/`dFdy`.
     - Component animation: `body · T · R`.
     - Wind in the vertex shader, and why `depth.vert` must match.
     - Collision: circles with sliding.
     - Procedural generation: `skygen` noise, `propgen` geometry, and rejection sampling with a fixed seed.
     - Rain: the particle system with recycling, blending and `glDepthMask`.
   - 4.2 *Possible solutions and the motivation of the chosen approach*. Examples:
     - PCF vs. hardware shadow compare vs. cascaded shadow maps.
     - Vertex-shader wind vs. CPU animation.
     - Circles vs. AABBs for collision.
     - Particles on the CPU vs. instancing.
   - 4.3 *Graphics model*: the pipeline in section 4, the coordinate spaces (model → world → eye → clip), and the texture-unit table.
   - 4.4 *Data structures*: `SceneObject`, `SceneUniforms`, the `Scene` maps/vector, and the rain drop arrays.
   - 4.5 *Class hierarchy*: a diagram of the folders in section 3 (`engine`, `scene`, `animation`, `effects`, `debug`) and who uses whom. `main.cpp` uses everything; `Scene` uses `Model3D`, which uses `Mesh`, which uses `Shader`.
5. **Graphical user interface presentation / user manual.** The controls table and screenshots of each mode.
6. **Conclusions and further developments.** What works, and what could come next: cascaded shadows, normal mapping, instanced rendering for the forest, terrain from a heightmap, snow.
7. **References.** Lab handouts 1–10, learnopengl.com (shadow mapping, cube maps, PCF), the OpenGL 4.1 specification (cube-map face table), the GLM documentation, and the sources of the downloaded models.

---

## 10. Troubleshooting

| Symptom | Cause | Fix |
|---|---|---|
| Black or pink object, "unloadable texture" warning in the terminal | a `sampler2D` reads a unit with nothing bound, or a cube map and a 2D texture share a unit | Keep the unit table in section 3; `Scene::draw` already resets `diffuseTexture` to 0 |
| A new uniform has no effect | wrong name (location −1) or the wrong program in use | The string in `glGetUniformLocation` must match the shader exactly, and `useShaderProgram()` must come first. Uniforms unused by the shader are removed by the compiler and return −1, too. |
| Object is invisible | wrong winding (culled), wrong scale, or under the ground | Press **F** for wireframe. Temporarily `glDisable(GL_CULL_FACE)`. Print `scene.getObjects()[i].transform[3]`. |
| Tree and shadow do not sway together | `depth.vert` not updated, or `shadowMap.setWind` not called | Step 9.5 and 9.10 |
| `INVALID_ENUM` once at start after step 5 | the driver lacks anisotropic filtering | Remove the three anisotropy lines in both files. Mipmaps still give the level of detail. |
| Shadows have stripes ("acne") | bias too small for steep surfaces | Raise `0.005` in `computeShadow` to `0.01` |
| Shadow far from the village missing | outside the light's ortho box (±40) | Expected; enlarge the box in `computeLightSpaceMatrix` (costs sharpness) |
| Camera gets stuck | started inside a collision circle | Move the start position, or lower that object's radius |
| Program cannot find `shaders/...` | `PROJECT_ROOT` points to an old folder | Reset the CMake cache (section 1) |
| Everything is fog-coloured | fog density too high for the scene size | Lower the values in `fogDensityNow` |

---

## 11. Appendix: final shaders

After all steps, the two main shaders should look like this. Compare them with yours if something behaves differently.

### `shaders/basic.vert`
```glsl
#version 410 core

// Per-pixel lighting (Phong shading): this shader only transforms the vertex
// and passes the eye-space position and normal on. The lighting itself is
// computed per pixel in basic.frag.

layout(location = 0) in vec3 vPosition;
layout(location = 1) in vec3 vNormal;
layout(location = 2) in vec2 vTexCoords;

out vec3 fPosEye;      // position in eye space (camera at the origin)
out vec3 fNormalEye;   // normal in eye space (normalized in the fragment shader)
out vec2 fTexCoords;
out vec4 fPosLightSpace;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat3 normalMatrix;   // mat3(inverseTranspose(view * model))
uniform mat4 lightSpaceTrMatrix;

// wind (README step 9)
uniform float time;           // seconds since start
uniform float windStrength;   // 0 = calm
uniform float sway;           // per object: 0 = rigid (houses), 1 = bends (trees)

// bends the top of an object along +X; the base (y = 0 in the model) stays put
vec4 applyWind(vec4 worldPos)
{
    float height = max(vPosition.y, 0.0);
    float phase  = time * 1.7 + worldPos.x * 0.35 + worldPos.z * 0.25;   // neighbours move out of step
    float gust   = 0.6 + 0.4 * sin(phase);
    worldPos.x  += sway * windStrength * gust * 0.02 * height * height;
    return worldPos;
}

void main()
{
    vec4 worldPos = applyWind(model * vec4(vPosition, 1.0));
    vec4 posEye = view * worldPos;

    fPosEye     = posEye.xyz;
    fNormalEye  = normalMatrix * vNormal;
    fTexCoords  = vTexCoords;
    fPosLightSpace = lightSpaceTrMatrix * worldPos;

    gl_Position = projection * posEye;
    gl_PointSize = 2.0;   // used by the point view mode (F)
}
```

### `shaders/basic.frag`
```glsl
#version 410 core

// Blinn-Phong lighting in eye space with two lights:
//   1. a global directional light (sun / moon)
//   2. a flashlight (spotlight) attached to the camera

in vec3 fPosEye;
in vec3 fNormalEye;
in vec2 fTexCoords;

in vec4 fPosLightSpace;
uniform sampler2D shadowMap;

out vec4 fColor;

uniform sampler2D diffuseTexture;

// directional light
uniform vec3 lightDir;       // eye space, pointing TOWARD the light
uniform vec3 lightColor;

// flashlight
uniform bool flashlightOn;
uniform vec3 flashColor;

const float ambientStrength  = 0.2;
const float specularStrength = 0.5;
const float shininess        = 64.0;

// flashlight cone, as cosines of the angles from the beam axis
const float innerCut = 0.9763;   // cos(12.5 deg): full brightness inside
const float outerCut = 0.9537;   // cos(17.5 deg): dark outside, smooth fade between

// flashlight attenuation: 1 / (1 + kl*d + kq*d^2), Lab 8 table, ~100 units
const float attLinear    = 0.045;
const float attQuadratic = 0.0075;

uniform samplerCube skybox;
uniform float reflectivity;
uniform mat4 view;     // same uniform as in basic.vert: one value, shared by both stages

// flat / smooth shading (README step 2)
uniform bool flatShading;

// street lamps: point lights (README step 8)
const int MAX_LAMPS = 4;
uniform int   lampCount;
uniform vec3  lampPosEye[MAX_LAMPS];      // eye space
uniform float lampIntensity[MAX_LAMPS];   // 0 = off, about 1.5 = on (the flicker changes it a little)
uniform vec3  lampColor;

// fog (README step 3)
uniform float fogDensity;   // 0 = no fog
uniform vec3  fogColor;

// diffuse + specular contribution of one light
// L = direction from the fragment toward the light (normalized)
vec3 blinnPhong(vec3 L, vec3 N, vec3 V, vec3 color, vec3 texColor)
{
    vec3 H = normalize(L + V);                       // half vector (Blinn)
    float diff = max(dot(N, L), 0.0);
    float spec = pow(max(dot(N, H), 0.0), shininess);
    return diff * color * texColor + specularStrength * spec * color;
}

float computeShadow(vec3 N, vec3 L)
{
    vec3 coords = fPosLightSpace.xyz / fPosLightSpace.w;   // perspective divide
    coords = coords * 0.5 + 0.5;                           // [-1,1] → [0,1]
    if (coords.z > 1.0) return 0.0;                        // beyond the light's far plane: lit

    float bias = max(0.005 * (1.0 - dot(N, L)), 0.0005);

    // PCF: average 3x3 depth tests around the pixel -> soft edges instead of stairs
    vec2 texel = 1.0 / vec2(textureSize(shadowMap, 0));
    float shadow = 0.0;
    for (int x = -1; x <= 1; x++) {
        for (int y = -1; y <= 1; y++) {
            float closestDepth = texture(shadowMap, coords.xy + vec2(x, y) * texel).r;
            shadow += (coords.z - bias > closestDepth) ? 1.0 : 0.0;
        }
    }
    return shadow / 9.0;
}

void main()
{
    vec3 N = normalize(fNormalEye);    // re-normalize: interpolation shortens it
    if (flatShading) {
        // one normal per triangle, from how the eye-space position changes across the screen
        N = normalize(cross(dFdx(fPosEye), dFdy(fPosEye)));
    }
    vec3 V = normalize(-fPosEye);      // toward the camera (origin in eye space)
    vec3 texColor = texture(diffuseTexture, fTexCoords).rgb;

    // 1. directional light - the only ambient term
    vec3 color = ambientStrength * lightColor * texColor;
    float shadow = computeShadow(N, normalize(lightDir));
    color += (1.0 - shadow) * blinnPhong(normalize(lightDir), N, V, lightColor, texColor);

    // 2. flashlight: at the eye-space origin, pointing down -Z
    if (flashlightOn) {
        vec3 L = normalize(-fPosEye);                    // fragment -> flashlight
        float theta = dot(-L, vec3(0.0, 0.0, -1.0));     // cos(angle to the beam axis)
        float cone  = clamp((theta - outerCut) / (innerCut - outerCut), 0.0, 1.0);

        float d   = length(fPosEye);
        float att = 1.0 / (1.0 + attLinear * d + attQuadratic * d * d);

        color += cone * att * blinnPhong(L, N, V, flashColor, texColor);
    }

    // 3. street lamps (point lights): light in every direction, fades with distance
    for (int i = 0; i < lampCount; i++) {
        vec3 toLamp = lampPosEye[i] - fPosEye;
        float d = length(toLamp);
        float att = 1.0 / (1.0 + 0.14 * d + 0.07 * d * d);   // Lab 8 table, ~32 units
        color += lampIntensity[i] * att * blinnPhong(toLamp / d, N, V, lampColor, texColor);
    }

    vec3 I = normalize(fPosEye);                    // camera → fragment (incident ray)
    vec3 R = reflect(I, N);                         // bounced ray, eye space
    vec3 Rworld = transpose(mat3(view)) * R;        // eye → world: undo the camera's rotation
    vec3 envColor = texture(skybox, Rworld).rgb;
    color = mix(color, envColor, reflectivity);

    // fog: exponential squared, by the distance to the camera
    float dist = length(fPosEye);
    float fogFactor = exp(-pow(fogDensity * dist, 2.0));   // 1 = clear, 0 = only fog
    color = mix(fogColor, color, clamp(fogFactor, 0.0, 1.0));

    fColor = vec4(min(color, 1.0), 1.0);
}
```

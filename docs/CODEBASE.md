# Project – codebase guide

This guide explains how the project is organised, what every file does, and how
to extend it. Read it top to bottom once; afterwards use it as a reference.

---

## 1. Folder layout

```
Project/
├── CMakeLists.txt          build description (which files, which libraries)
├── src/
│   ├── main.cpp            entry point: setup + main loop + input (template structure)
│   ├── engine/             low-level building blocks
│   │   ├── Window          GLFW window + OpenGL context            (template)
│   │   ├── Shader          load / compile / link GLSL programs     (template)
│   │   ├── Mesh            one VAO/VBO/EBO + its textures          (template)
│   │   ├── Model3D         .obj loader, a list of Meshes           (template)
│   │   ├── Camera          first-person camera                     (ours)
│   │   └── FrameTimer      dt measurement + FPS cap                (ours)
│   ├── scene/              what is in the world and how it is lit
│   │   ├── Scene           models, textures, placed objects, drawing
│   │   └── Lighting        directional light + flashlight settings
│   ├── animation/
│   │   ├── BezierCurve     cubic Bézier maths (points, tangents, sampling)
│   │   └── CameraAnimator  moves the Camera along a BezierCurve
│   └── debug/
│       ├── DebugDraw       unlit points/lines (paths, light positions…)
│       └── Telemetry       FPS in the title + status line in the terminal
├── shaders/
│   ├── basic.vert/.frag    scene shader: Blinn-Phong, sun + flashlight
│   └── debug.vert/.frag    DebugDraw shader: solid colour, round points
├── assets/
│   ├── models/<name>/      one folder per model: .obj + .mtl + its textures
│   └── textures/           loose textures not tied to one model
├── external/               third-party code we don't edit (tinyobjloader, stb_image)
└── docs/                   this guide
```

Rules of thumb:

- **engine/** = reusable, knows nothing about *your* scene.
- **scene/**, **animation/** = your project's features.
- **debug/** = tools for you while developing; could be removed for the final demo.
- **main.cpp** = glue: creates the objects, wires input to them, runs the loop.
  It keeps the template's function names (`initOpenGLWindow`, `initModels`,
  `initShaders`, `initUniforms`, `renderScene`, `cleanup`…), so it still reads
  like the template the lab is based on.

Everything of ours is in the `gps` namespace, like the template.

---

## 2. Building and running in CLion

1. **File → Open** → select the `Project` folder. CLion reads `CMakeLists.txt`.
2. Pick the **Release** profile (Settings → Build, Execution, Deployment → CMake)
   for speed; keep **Debug** for breakpoints.
3. Run. You don't need to set a working directory: `main()` switches to the
   project folder itself (see `PROJECT_ROOT` below), so `"shaders/…"` and
   `"assets/…"` are always found.

### CMakeLists.txt in short

| Line | What it does |
|---|---|
| `add_executable(Project …)` | every `.cpp` that is compiled. **Add new `.cpp` files here.** |
| `target_include_directories(Project PRIVATE src external)` | lets you write `#include "scene/Scene.hpp"` from anywhere, and lets the template find `tiny_obj_loader.h` / `stb_image.h` |
| `PROJECT_ROOT="${CMAKE_SOURCE_DIR}"` | passes the project folder's path into the code as a string |
| `GLM_ENABLE_EXPERIMENTAL` | required by `<glm/gtx/...>` headers (used in Camera.hpp) |
| `-Wall -Wextra -Wshadow` | extra warnings; `-Wshadow` catches the "local variable hides a global" bug we hit with `modelLoc` |

The remaining warnings in `Mesh.cpp`, `Model3D.cpp`, `Window.cpp` come from
the template's own code and are harmless.

---

## 3. What happens when the program runs

```
main()
 ├─ current_path(PROJECT_ROOT)     relative paths now start in Project/
 ├─ initOpenGLWindow()             Window::Create, vsync off
 ├─ initOpenGLState()              depth test, culling, sRGB output, clear colour
 ├─ initModels()                   load .obj files + textures, place objects
 ├─ initShaders()                  basic shader + DebugDraw's shader
 ├─ initUniforms()                 uniform locations, projection, light values
 ├─ initAnimation()                Bézier camera path
 ├─ setWindowCallbacks()           keyboard, mouse, resize; capture the cursor
 │
 ├─ loop, once per frame:
 │    dt = frameTimer.tick()       seconds since the last frame
 │    processMovement(dt)          held keys / camera animation
 │    renderScene()                draw everything
 │    glfwPollEvents()             runs the input callbacks
 │    glfwSwapBuffers()            show the finished frame
 │    telemetry.update(...)        FPS / status line
 │    frameTimer.waitForNextFrame()   cap at MAX_FPS
 │
 └─ cleanup()                      free GPU resources, destroy the window
```

### renderScene() step by step

1. Wireframe or solid (`glPolygonMode`), clear colour + depth.
2. `view = myCamera.getViewMatrix()`.
3. Use the basic shader, send `view`, then `lighting.upload(view)` sends the
   light values (converted to eye space).
4. `scene.draw(...)` draws every placed object, with the Q/E rotation applied
   on top.
5. If K is on: `debugDraw` draws the camera path (blue) and its control
   points (red).

---

## 4. The classes

### engine/Window (template)

Creates the GLFW window and the OpenGL 4.1 core context (the highest version
macOS supports), initialises GLEW on Windows/Linux, and stores the
**framebuffer** size. On Retina screens the framebuffer has 2× the window's
pixels, so viewport and aspect ratio must use this size, not the window size.

Two template settings that matter:

- `GLFW_SRGB_CAPABLE` + `glEnable(GL_FRAMEBUFFER_SRGB)` (in `initOpenGLState`):
  the GPU converts the shader's linear colours to sRGB for the screen. Textures
  are loaded as sRGB too, so colours are now gamma-correct. This is why the
  scene is **brighter** than in the old OpenGLApp project.
- It turns vsync on; `initOpenGLWindow()` turns it off again because
  `FrameTimer` caps the frame rate.

### engine/Shader (template)

`loadShader(vertPath, fragPath)` reads both files, compiles them, links them
into a program and prints compile/link errors to the terminal.
`shaderProgram` is the program's OpenGL ID; `useShaderProgram()` = `glUseProgram`.

Remember: `glUniform*` always goes to the program that is **currently in use**.

### engine/Mesh and engine/Model3D (template)

- **Model3D** reads an `.obj` with tinyobjloader. Each shape in the file becomes
  one **Mesh**. Textures listed in the `.mtl` (`map_Ka`, `map_Kd`, `map_Ks`)
  are loaded from the base path (by default the `.obj`'s folder).
- **Mesh** owns one VAO/VBO/EBO. Vertex layout: location 0 = position,
  1 = normal, 2 = texture coordinates (this is why the shaders use those
  locations). `Mesh::Draw` binds the mesh's textures to units 0, 1, 2… **in the
  order they were loaded**, sets the sampler uniforms to those units, draws,
  and unbinds them.

Known quirk: models whose `.mtl` has both `map_Ka` and `map_Kd` (house, tree…)
get the ambient texture on unit 0 and the diffuse texture on unit 1, and
`Mesh::Draw` leaves `diffuseTexture = 1` afterwards. `Scene::draw` resets it to
0 before every object, which is why that line exists.

### engine/Camera (ours)

| Member | Meaning |
|---|---|
| `cameraPosition` | where the camera is |
| `cameraFrontDirection` | unit vector it looks along |
| `cameraRightDirection` | unit vector to its right (for A/D) |
| `cameraUpDirection` | its "up" |
| `yaw`, `pitch` | the same orientation as angles (degrees) |

| Function | Use |
|---|---|
| `getViewMatrix()` | `lookAt(position, position + front, up)` → the `view` uniform |
| `move(dir, speed)` | WASD movement along front/right |
| `rotate(pitch, yaw)` | set absolute angles → recomputes front/right/up (spherical → Cartesian) |
| `rotateBy(dPitch, dYaw)` | add to the angles (mouse look) |
| `lookAt(target)` | face a point: computes yaw/pitch from the direction (Cartesian → spherical) |
| `setPosition` / `getPosition` | teleport / read the position |

**What changed from the old project:** yaw and pitch used to be globals in
`main.cpp`, and `aimCameraAt()` had to keep them in sync by hand. Now the camera
owns them. Mouse look, `lookAt()` and the animation always agree, so the view
can't snap back after an animation. Pitch is clamped to ±89° inside `rotate()`.

### engine/FrameTimer (ours)

Replaces `cap_frames()` and the `dt` code from the old main loop.

- `tick()`: `dt = now − lastTime`, capped at 0.1 s so a stall (window drag,
  breakpoint) doesn't teleport anything.
- `waitForNextFrame()`: sleeps until 2 ms before the frame budget
  (`1 / MAX_FPS`) runs out, then spins for the rest, for precision.
  `MAX_FPS = 0` → unlimited.

Everything that moves multiplies its speed by `dt`, so movement speed doesn't
depend on the frame rate.

### scene/Scene (ours) – "something separate that adds the objects"

The Scene owns three collections:

| Member | Type | What |
|---|---|---|
| `models` | `map<string, unique_ptr<Model3D>>` | loaded geometry, by name. Loaded **once** |
| `textures` | `map<string, GLuint>` | extra textures for models without an `.mtl` texture |
| `objects` | `vector<SceneObject>` | **placed instances**: which model, which texture, its model matrix |

So 20 trees = 1 `Model3D` + 20 `SceneObject`s.

**Why `unique_ptr`?** `Model3D`'s destructor deletes its OpenGL buffers. If a
`Model3D` were copied (for example while a `vector`/`map` grows), two copies
would both delete the same buffers. `std::unique_ptr<Model3D>` holds the model
on the heap, can't be copied, and deletes the model exactly once, when the map
is cleared. `SceneObject` keeps a plain pointer (`model.get()`) because it only
*uses* the model and doesn't own it.

| Function | Use |
|---|---|
| `init()` | creates a 1×1 white texture (needs the GL context) |
| `loadModel(name, objPath)` | load an `.obj` under a name |
| `loadTexture(name, path)` | load an image under a name |
| `place(model, texture, position, rotY, scale)` | add an instance; `texture = ""` → use the `.mtl` textures. Returns the object's **index** |
| `draw(shader, uniforms, view, sceneTransform)` | draws everything (see below) |
| `clear()` | frees all GPU resources; must run **before** the window is destroyed |
| `getObjects()` | access to the instances (e.g. animate `objects[i].transform`) |

`draw()` does this for each object:

1. `diffuseTexture` sampler → unit 0 (the quirk above).
2. Binds the object's texture, or **white** if it has none, to unit 0. If the mesh
   has `.mtl` textures, `Mesh::Draw` binds them on top. The shader therefore
   never samples an empty unit (that was the macOS "unloadable texture"
   warning).
3. `model = sceneTransform * object.transform`, `normalMatrix =
   mat3(inverseTranspose(view * model))`, sends both, calls `Model3D::Draw`.

`place()` builds the matrix as translate · rotate · scale, which reads right to
left: scale first, then rotate, then move into place.

### scene/Lighting (ours)

Two plain structs plus a small class:

- `DirectionalLight sun { direction, color }`: `direction` points **toward** the
  light, in world space.
- `Flashlight flashlight { enabled, color }`: a spotlight fixed to the camera.
- `init(shader)` looks up the four uniform locations once.
- `upload(view)`, called every frame after `useShaderProgram()`:
  - converts the sun direction to eye space with `mat3(view)` (a direction rotates
    with the camera but must not be translated),
  - sends the colours and the flashlight on/off flag.

The flashlight needs no position/direction uniforms: in eye space the camera
is always at the origin looking down −Z, so the shader hard-codes that.

### animation/BezierCurve (ours)

A cubic Bézier with exactly 4 control points (`std::array<glm::vec3, 4>`, so
you can't accidentally pass 5 again).

- `getPoint(t)`: the Bernstein formula, `t` in [0, 1]. The curve passes
  through P0 and P3 only; P1 and P2 pull it toward them.
- `getTangent(t)`: the derivative. Its direction is where the curve heads, its
  length is how fast the point moves per unit of `t`.
- `sample(n)`: n+1 points along the curve, for drawing it.

### animation/CameraAnimator (ours)

Holds a path, a speed (world units/second), progress `t`, and a look mode:

- `LookMode::AtTarget`: always look at one point (currently the stall). Set
  with `lookAtTarget(point)`.
- `LookMode::AlongPath`: look in the direction of travel. Set with
  `lookAlongPath()`.

`update(dt, camera)`:

```
t += speed * dt / |tangent(t)|        // constant world speed (see below)
camera.setPosition(curve.getPoint(t))
camera.lookAt(target)   or   camera.lookAt(position + tangent)
```

Dividing by the tangent's length converts "world units per second" into
"t per second". Without it the camera would rush through long stretches and
crawl through short ones.

### debug/DebugDraw (ours)

Its own tiny shader (`debug.vert/.frag`) and one dynamic vertex buffer.
`drawPath(points, color, view, projection, size, connect)` uploads the points,
draws a `GL_LINE_STRIP` (always 1 px wide on macOS core profile) and then
`GL_POINTS`. The fragment shader turns the square points into circles with
`gl_PointCoord`. Points are in **world space** (no model matrix). Uniform
locations are looked up once in `init()`.

### debug/Telemetry (ours)

The single place that prints at runtime:

- FPS averaged over one second → window title.
- Ten times per second, one terminal line overwritten in place (`\r`, no `\n`):
  frame time, FPS, camera position, yaw, pitch.

If you print something else, start it with `\n` so it doesn't overwrite the
status line.

---

## 5. The shaders

### basic.vert

Only transforms data:

- `fPosEye = (view * model * position).xyz`: position in **eye space**.
- `fNormalEye = normalMatrix * normal`: normal in eye space.
- `gl_Position = projection * posEye`.

### basic.frag: lighting per pixel (Phong shading, Blinn-Phong model)

```
N = normalize(fNormalEye)     re-normalise: interpolation shortens vectors
V = normalize(-fPosEye)       toward the camera (origin)

color  = ambient (sun only)
color += blinnPhong(sun direction)
if flashlight: color += cone * attenuation * blinnPhong(toward camera)
```

`blinnPhong(L, N, V, …)` returns diffuse `max(N·L, 0)` plus specular
`max(N·H, 0)^shininess` with the half vector `H = normalize(L + V)`.

Flashlight details:

- **Cone:** `theta` = cosine of the angle between "flashlight → pixel" and −Z.
  Inside 12.5° → full light, outside 17.5° → none, smooth fade in between
  (`innerCut`, `outerCut` are the cosines).
- **Attenuation:** `1 / (1 + 0.045·d + 0.0075·d²)` (the Lab 8 table, ~100 unit
  range). Change `attLinear` / `attQuadratic` to change the range.

### debug.vert / debug.frag

`projection * view * position`, `gl_PointSize`, and a solid colour.

---

## 6. Controls

| Key | Action |
|---|---|
| W A S D | move (Left Shift = faster) |
| Mouse | look around (cursor captured) |
| Tab | capture / release the cursor |
| Q / E | rotate the whole scene |
| P | fly along the Bézier camera path |
| C | jump to the next control point, looking at the stall |
| V | flashlight on/off |
| F | wireframe / solid |
| K | show the camera path (debug) |
| Esc | quit |

---

## 7. How to…

**…add a model**

1. Put it in `assets/models/<name>/` (`.obj`, `.mtl`, textures). Check that its
   `.mtl` has a `map_Kd` line with just the file name.
2. In `initModels()`: `scene.loadModel("name", "assets/models/<name>/file.obj");`
3. Place it: `scene.place("name", "", glm::vec3(x, y, z), rotY, scale);`

**…give a model without an .mtl texture a texture**
`scene.loadTexture("tex", "assets/…png");` then `scene.place("model", "tex", …)`.

**…animate one object** (requirement: animation of object components)
Keep the index from `place()`, then in `processMovement(dt)` change
`scene.getObjects()[index].transform` using `dt`, e.g. rotate a windmill's
blades around their own axis.

**…add a key**
`keyboardCallback` for toggles (fires once per press); `processMovement` with
`pressedKeys[...]` for things that happen while a key is held.

**…add a light**
Add a struct to `Lighting` and its uniforms, look them up in `init()`, send them
in `upload()`, and add one more `blinnPhong(...)` term in `basic.frag`.

**…add a new .cpp file**
Add it to `add_executable` in `CMakeLists.txt`, then reload CMake in CLion.

---

## 8. Differences from the old OpenGLApp project

- `OpenGLApp` is **untouched**; this is a new folder.
- `main.cpp` keeps only setup, input and the loop. The logic moved into classes:
  `cap_frames` → `FrameTimer`, `telemetry` → `Telemetry`, the `drawPath` code →
  `DebugDraw`, `place`/`loadAssets`/`ReadTextureFromFile` → `Scene`,
  `getPointAt`/`getTangentAt` → `BezierCurve`, animation state → `CameraAnimator`,
  light uniforms → `Lighting`, `yaw`/`pitch`/`aimCameraAt` → `Camera`.
- **The flashlight works now.** In OpenGLApp, `main.cpp` loaded
  `shaderPhong.frag`, but the flashlight code was in `shaderStart.frag`, so the
  `flashlightOn`/`flashColor` uniforms didn't exist in the running program.
  The flashlight shader is now `basic.frag`. Its attenuation also reaches
  further (the 100 row instead of the 50 row).
- The cottage takes its texture from its own `.mtl` (`map_Kd` is there), so it
  is no longer loaded twice.
- Window resizing works: viewport + projection are updated.
- `scene_data.h` (18 MB, unused), the broken Gouraud shader, the point light
  (`lightPos`) and leftovers like `pathLength`/`currentCamera` were not carried
  over.

---

## 9. What's still missing for the requirements

| Requirement | Status / idea |
|---|---|
| Scene transforms + camera, keyboard/mouse + animation | done (WASD, mouse, Q/E, Bézier tour) |
| ≥ 2 different lights | done (directional + spotlight). A point light is an easy third |
| Solid / wireframe, **polygonal vs smooth** | wireframe done. Polygonal (flat) shading still missing: e.g. compute the normal per face in the fragment shader with `normalize(cross(dFdx(fPosEye), dFdy(fPosEye)))`, toggled by a key |
| Textures and materials | textures done; specular maps / material values still missing |
| **Shadows** | missing: shadow mapping (render depth from the light into a texture, compare in `basic.frag`) |
| Animation of object components | missing: animate one `SceneObject`'s transform (see "How to…") |
| Photo-realism, complexity, algorithms | ground (`ground.obj` is already in assets), more objects, fog, rain, collision detection, skybox… |
| Documentation | required, with the structure the course asks for. Sections 4.3 and 4.4 can reuse sections 1 and 4 of this guide |

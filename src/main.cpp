#include "scene/ShadowMap.h"
#if defined (__APPLE__)
    #define GLFW_INCLUDE_GLCOREARB
    #define GL_SILENCE_DEPRECATION
#else
    #define GLEW_STATIC
    #include <GL/glew.h>
#endif

#include <GLFW/glfw3.h>

#include <glm/glm.hpp>                    // glm
#include <glm/gtc/matrix_transform.hpp>   // translate, rotate, scale, perspective
#include <glm/gtc/type_ptr.hpp>           // value_ptr for opengl

#include "engine/Window.h"
#include "engine/Shader.hpp"
#include "engine/Camera.hpp"
#include "engine/FrameTimer.hpp"
#include "scene/Scene.hpp"
#include "scene/Lighting.hpp"
#include "animation/BezierCurve.hpp"
#include "animation/CameraAnimator.hpp"
#include "debug/DebugDraw.hpp"
#include "debug/Telemetry.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <vector>
#include <random>


#include "engine/SkyBox.hpp"



// ---------------------------------------------------------------- settings

constexpr int   WINDOW_WIDTH        = 1200;
constexpr int   WINDOW_HEIGHT       = 900;
constexpr double MAX_FPS            = 120.0;    // 0 = unlimited

constexpr float CAMERA_NORMAL_SPEED = 7.5f;     // units per second
constexpr float CAMERA_SUPER_SPEED  = 15.0f;    // with left shift
constexpr float MOUSE_SENSITIVITY   = 0.05f;    // degrees per pixel
constexpr float CAMERA_PATH_SPEED   = 35.0f;    // units per second (P)

constexpr float FIELD_OF_VIEW = 55.0f;          // degrees, vertical
constexpr float NEAR_PLANE    = 0.1f;
constexpr float FAR_PLANE     = 1000.0f;
constexpr float CAMERA_RADIUS = 0.5f;           // for collision

float sunAngle = 45.0f;

constexpr float DAY_SPEED = 4.0f;
constexpr glm::vec3 SUN_COLOR(1.0, 0.95f, 0.85f);
constexpr glm::vec3 MOON_COLOR(0.1f, 0.11f, 0.15f);

constexpr float EYE_HEIGHT = 2.0f;
constexpr float GRAVITY = 20.0f;
constexpr float JUMP_SPEED = 7.0f;


// ---------------------------------------------------------------- window & timing

gps::Window myWindow;
gps::FrameTimer frameTimer(MAX_FPS);
gps::Telemetry telemetry("Project");

// ---------------------------------------------------------------- matrices

glm::mat4 view;
glm::mat4 projection;

// ---------------------------------------------------------------- shaders & uniforms

gps::Shader myBasicShader;

GLint viewLoc;
GLint projectionLoc;

GLint lightSpaceLoc;
GLint shadowMapLoc;
GLint skyboxLoc;

gps::SceneUniforms sceneUniforms;   // model, normalMatrix, diffuseTexture

// ---------------------------------------------------------------- camera

gps::Camera camera(
    glm::vec3(0.0f, 4.0f, 40.0f),    // on the street at the south entrance
    glm::vec3(0.0f, 4.0f, 0.0f),     // looking into the park
    glm::vec3(0.0f, 1.0f, 0.0f));    // up

gps::CameraAnimator cameraAnimator;
int currentViewpoint = 0;            // C cycles through the control points

// camera tour (P): my 5 curves cut in half, changed so the chain is C2
// at every join between A and the next curve B:
// C0 same point:      B.P0 = A.P3
// C1 same velocity:   B.P1 = 2*A.P3 - A.P2
// C2 same curvature:  B.P2 = A.P1 - 4*A.P2 + 4*A.P3
// (only off by a few mm because of rounding)
gps::BezierCurve path1a(
    glm::vec3(50.000f, 42.000f, 120.000f),
    glm::vec3(34.089f, 32.767f, 132.928f),
    glm::vec3(9.552f, 27.589f, 133.526f),
    glm::vec3(1.578f, 21.102f, 116.341f)
    );

gps::BezierCurve path1b(
    glm::vec3(1.578f, 21.102f, 116.341f),
    glm::vec3(-6.396f, 14.616f, 99.155f),
    glm::vec3(2.192f, 6.821f, 64.187f),
    glm::vec3(2.917f, 3.793f, 41.126f)
    );

gps::BezierCurve path2a(
    glm::vec3(2.917f, 3.793f, 41.126f),
    glm::vec3(3.642f, 0.764f, 18.065f),
    glm::vec3(-3.496f, 2.502f, 6.912f),
    glm::vec3(-2.382f, 2.437f, -1.654f)
    );

gps::BezierCurve path2b(
    glm::vec3(-2.382f, 2.437f, -1.654f),
    glm::vec3(-1.267f, 2.371f, -10.221f),
    glm::vec3(8.100f, 0.501f, -16.201f),
    glm::vec3(-2.500f, 5.036f, -30.969f)
    );

gps::BezierCurve path3a(
    glm::vec3(-2.500f, 5.036f, -30.969f),
    glm::vec3(-13.100f, 9.570f, -45.737f),
    glm::vec3(-43.668f, 20.509f, -69.293f),
    glm::vec3(-36.220f, 22.567f, -89.092f)
    );

gps::BezierCurve path3b(
    glm::vec3(-36.220f, 22.567f, -89.092f),
    glm::vec3(-28.772f, 24.626f, -108.891f),
    glm::vec3(16.692f, 17.804f, -124.934f),
    glm::vec3(33.774f, 13.791f, -99.295f)
    );

gps::BezierCurve path4a(
    glm::vec3(33.774f, 13.791f, -99.295f),
    glm::vec3(50.856f, 9.778f, -73.657f),
    glm::vec3(39.557f, 8.573f, -6.339f),
    glm::vec3(18.794f, 5.845f, 14.969f)
    );

gps::BezierCurve path4b(
    glm::vec3(18.794f, 5.845f, 14.969f),
    glm::vec3(-1.968f, 3.116f, 36.277f),
    glm::vec3(-32.193f, -1.136f, 11.573f),
    glm::vec3(-38.284f, 5.622f, -25.804f)
    );

gps::BezierCurve path5a(
    glm::vec3(-38.284f, 5.622f, -25.804f),
    glm::vec3(-44.374f, 12.380f, -63.181f),
    glm::vec3(-26.329f, 30.148f, -113.232f),
    glm::vec3(-3.718f, 49.914f, -121.254f)
    );

gps::BezierCurve path5b(
    glm::vec3(-3.718f, 49.914f, -121.254f),
    glm::vec3(18.892f, 69.680f, -129.275f),
    glm::vec3(46.069f, 91.442f, -95.266f),
    glm::vec3(55.000f, 125.000f, 0.000f)
    );


// ---------------------------------------------------------------- scene

gps::Scene scene;
gps::Lighting lighting;
gps::ShadowMap shadowMap;

// ---------------------------------------------------------------- debug

gps::DebugDraw debugDraw;
bool showDebug = false;
enum class PolygonView {Solid, Wireframe, Points};
PolygonView polygonView = PolygonView::Solid;
std::vector<glm::vec3> cameraPathSamples;

// ---------------------------------------------------------------- input state

bool pressedKeys[1024];
bool firstMouse = true;
double lastMouseX = 0.0;
double lastMouseY = 0.0;

// --------------------------- skybox

gps::SkyBox nightSkyBox;
gps::SkyBox daySkyBox;
gps::Shader skyboxShader;

// ---------------------- end skybox


bool dayCyclePaused = false;
float nightFactor = 0.0f; // 0 = day 1 = night between is in between
GLint nightSkyboxLoc, nightFactorLoc;

// street lamps, a point light in every lantern at night
std::vector<glm::vec3> lampLights;                    // world positions of the bulbs
GLint lampCountLoc, lampPosEyeLoc, lampColorLoc;
constexpr int   MAX_LAMPS        = 32;                // same as MAX_LAMPS in basic.frag
constexpr float LAMP_BULB_HEIGHT = 3.3f;              // center of the bulb in lamp.obj
constexpr float LAMP_BRIGHTNESS  = 2.5f;
constexpr glm::vec3 LAMP_COLOR(1.0f, 0.72f, 0.38f);   // warm light
GLint skyNightSkyboxLoc, skyNightFactorLoc;

bool fogEnabled = false;
GLint fogDensityLoc, fogColorLoc;
GLint skyFogDensityLoc, skyFogColorLoc;

int selectedObject = -1;

bool walkMode = false;
float verticalVelocity = 0.0f;

// walking with inertia: keys speed up the velocity,
// friction stops it on the ground, in the air the momentum stays
glm::vec3 walkVelocity(0.0f);                   // horizontal, units per second
constexpr float GROUND_ACCEL = 10.0f;           // how fast it reaches the keys speed on the ground (1/s)
constexpr float AIR_ACCEL    = 8.0f;            // push in the air when almost standing (m/s^2)
constexpr float AIR_TURN     = 6.0f;            // how fast the momentum turns where you look in the air (1/s)

void initSkybox() {
    const std::vector faces = {
        "assets/skybox/night/right.png",  "assets/skybox/night/left.png",
        "assets/skybox/night/top.png",    "assets/skybox/night/bottom.png",
        "assets/skybox/night/back.png",   "assets/skybox/night/front.png"
    };
    nightSkyBox.Load(faces);


    const std::vector dayFaces = {
        "assets/skybox/day/right.png",  "assets/skybox/day/left.png",
        "assets/skybox/day/top.png",    "assets/skybox/day/bottom.png",
        "assets/skybox/day/back.png",   "assets/skybox/day/front.png"
    };
    daySkyBox.Load(dayFaces);
}

float elapsed_time = 0.0f;

bool flatShading = false;
GLint flatShadingLoc;
// ---------------------------------------------

// carousel: base, a top that turns, horses going up and down
size_t carouselBase = 0;
size_t carouselTop = 0;
std::vector<size_t> carouselHorses;
float carouselAngle = 0.0f;                     // degrees
constexpr float CAROUSEL_SPEED = 25.0f;         // degrees per second
constexpr float HORSE_RADIUS = 3.4f;            // distance of the poles from the center

// park rectangle (same as tools/citygen.py)
constexpr float PARK_X0 = -40.0f, PARK_X1 = 40.0f;
constexpr float PARK_Z0 = -110.0f, PARK_Z1 = 30.0f;
constexpr glm::vec3 LAKE_CENTRE(0.0f, 0.0f, -70.0f);


float windStrength = 1.0f;
GLint timeLoc, windStrengthLoc;

GLenum glCheckError_(const char *file, int line)
{
	GLenum errorCode;
	while ((errorCode = glGetError()) != GL_NO_ERROR) {
		std::string error;
		switch (errorCode) {
            case GL_INVALID_ENUM:
                error = "INVALID_ENUM";
                break;
            case GL_INVALID_VALUE:
                error = "INVALID_VALUE";
                break;
            case GL_INVALID_OPERATION:
                error = "INVALID_OPERATION";
                break;
            case GL_OUT_OF_MEMORY:
                error = "OUT_OF_MEMORY";
                break;
            case GL_INVALID_FRAMEBUFFER_OPERATION:
                error = "INVALID_FRAMEBUFFER_OPERATION";
                break;
            default: ;
        }
		std::cout << "\n" << error << " | " << file << " (" << line << ")" << std::endl;
	}
	return errorCode;
}
#define glCheckError() glCheckError_(__FILE__, __LINE__)

// new projection for the framebuffer size
void updateProjection() {
    const auto [width, height] = myWindow.getWindowDimensions();
    projection = glm::perspective(glm::radians(FIELD_OF_VIEW),
                                  static_cast<float>(width) / static_cast<float>(height),
                                  NEAR_PLANE, FAR_PLANE);
    myBasicShader.useShaderProgram();
    glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));
}

void windowResizeCallback(GLFWwindow* window, int /*width*/, int /*height*/) {
    // width/height are in points, on retina the framebuffer is 2x
    // and the viewport needs the framebuffer size
    int fbWidth, fbHeight;
    glfwGetFramebufferSize(window, &fbWidth, &fbHeight);
    if (fbWidth == 0 || fbHeight == 0) {
        return;   // minimized
    }

    myWindow.setWindowDimensions({fbWidth, fbHeight});
    glViewport(0, 0, fbWidth, fbHeight);
    updateProjection();
}

glm::vec3 fogColorNow() {
    constexpr glm::vec3 dayFog(0.55f, 0.6f, 0.68f);
    constexpr glm::vec3 nightFog(0.02f, 0.025f, 0.04f);
    return glm::mix(dayFog, nightFog, nightFactor);
}

float fogDensityNow() {
    if (!fogEnabled) return 0.0f;
    return glm::mix(0.008f, 0.02f, nightFactor);
}

// collision box from the vertices, in model space
void computeBounds(gps::SceneObject& object) {
    glm::vec3 lo(1e9f), hi(-1e9f);
    for (const gps::Mesh& mesh : object.model->getMeshes()) {
        for (const gps::Vertex& v : mesh.vertices) {
            lo = glm::min(lo, v.Position);
            hi = glm::max(hi, v.Position);
        }
    }
    object.boundsMin = lo;
    object.boundsMax = hi;
}

// collision: the camera is a body from the feet to the eye
// so low things (fences, benches, rocks) block it too
bool collides(const glm::vec3 point) {
    constexpr float STEP_HEIGHT = 0.25f;                       // lower than this you step over
    const float feet = point.y - EYE_HEIGHT + STEP_HEIGHT;
    const float head = point.y + CAMERA_RADIUS;

    for (const gps::SceneObject& object : scene.getObjects()) {
        if (!object.solid) continue;

        // 1. point into model space, there the box is axis aligned
        const auto local = glm::vec3(glm::inverse(object.transform) * glm::vec4(point, 1.0f));

        // 2. closest point of the box (clamp)
        const glm::vec3 closestLocal = glm::clamp(local, object.boundsMin, object.boundsMax);

        // 3. back to world. closest.y is the box height near the eye,
        // if its between feet and head the box is next to the body
        // and only the horizontal distance matters
        const auto closest = glm::vec3(object.transform * glm::vec4(closestLocal, 1.0f));
        if (const bool besideBody = closest.y >= feet && closest.y <= head; besideBody && glm::length(glm::vec2(point.x - closest.x, point.z - closest.z)) < CAMERA_RADIUS) {
            return true;
        }
    }
    return false;
}

void keyboardCallback(GLFWwindow* window, int key, int /*scancode*/, int action, int /*mode*/) {
    if (action == GLFW_PRESS) {
        switch (key) {
            // ------------------------------------------------ letters
            case GLFW_KEY_B: break;   // free
            case GLFW_KEY_C: {        // next control point of the tour
                const std::vector<glm::vec3> points = cameraAnimator.getControlPoints();
                camera.setPosition(points[currentViewpoint % points.size()]);
                camera.lookAt(glm::vec3(0.0f, 0.0f, -45.0f));
                currentViewpoint++;
                break;
            }
            case GLFW_KEY_E: break;   // free
            case GLFW_KEY_F:          // fog on off
                fogEnabled = !fogEnabled;
                break;
            case GLFW_KEY_G:          // day / night switch
                sunAngle = std::fmod(sunAngle + 180.0f, 360.0f);
                break;
            case GLFW_KEY_H:       // smooth <-> flat shading
                flatShading = !flatShading;
                break;
            case GLFW_KEY_I: break;   // free
            case GLFW_KEY_J: break;   // free
            case GLFW_KEY_K:          // debug drawing (tour curve and control points)
                showDebug = !showDebug;
                break;
            case GLFW_KEY_L: break;   // free
            case GLFW_KEY_M: break;   // free
            case GLFW_KEY_N: break;   // free
            case GLFW_KEY_O: break;   // free
            case GLFW_KEY_P:          // camera tour
                cameraAnimator.start();
                break;
            case GLFW_KEY_Q:          // walk (gravity, jump) <-> fly
                walkMode = !walkMode;
                verticalVelocity = 0.0f;
                walkVelocity = glm::vec3(0.0f);
                break;
            case GLFW_KEY_R: break;   // free
            case GLFW_KEY_S: break;   // held: move back
            case GLFW_KEY_T:       // solid -> wireframe -> points -> solid
                polygonView = polygonView == PolygonView::Solid     ? PolygonView::Wireframe
                            : polygonView == PolygonView::Wireframe ? PolygonView::Points
                                                                    : PolygonView::Solid;
                break;
            case GLFW_KEY_U: break;   // free
            case GLFW_KEY_V:          // flashlight
                lighting.flashlight.enabled = !lighting.flashlight.enabled;
                break;
            case GLFW_KEY_X: break;   // free
            case GLFW_KEY_Y: {
                dayCyclePaused = !dayCyclePaused;
                break;
            }
            case GLFW_KEY_Z: break;   // free

            // ------------------------------------------------ digits
            case GLFW_KEY_0: break;   // free
            case GLFW_KEY_1: break;   // free
            case GLFW_KEY_2: break;   // free
            case GLFW_KEY_3: break;   // free
            case GLFW_KEY_4: break;   // free
            case GLFW_KEY_5: break;   // free
            case GLFW_KEY_6: break;   // free
            case GLFW_KEY_7: break;   // free
            case GLFW_KEY_8: break;   // free
            case GLFW_KEY_9: break;   // free

            // ------------------------------------------------ symbols (US key positions)
            case GLFW_KEY_EQUAL:         break;   // free (= key)
            case GLFW_KEY_MINUS:         break;   // free (- key)
            case GLFW_KEY_LEFT_BRACKET:
                windStrength = std::max(0.0f, windStrength - 0.5f);
                break;
            case GLFW_KEY_RIGHT_BRACKET:
                windStrength = std::min(4.0f, windStrength + 0.5f);
                break;
            case GLFW_KEY_SEMICOLON:     break;   // free (;)
            case GLFW_KEY_APOSTROPHE:    break;   // free (')
            case GLFW_KEY_COMMA:         break;   // free (,)
            case GLFW_KEY_PERIOD:        break;   // free (.)
            case GLFW_KEY_SLASH:         break;   // free (/)
            case GLFW_KEY_BACKSLASH:     break;   // free (\)
            case GLFW_KEY_GRAVE_ACCENT:  break;   // free (` key, left of 1)

            // ------------------------------------------------ arrows
            case GLFW_KEY_UP:    break;   // free
            case GLFW_KEY_DOWN:  break;   // free
            case GLFW_KEY_LEFT:  break;   // free
            case GLFW_KEY_RIGHT: break;   // free

            // ------------------------------------------------ special keys
            case GLFW_KEY_ESCAPE:         // quit
                glfwSetWindowShouldClose(window, GL_TRUE);
                break;
            case GLFW_KEY_TAB: {          // capture / release the mouse
                const bool captured = glfwGetInputMode(window, GLFW_CURSOR) == GLFW_CURSOR_DISABLED;
                glfwSetInputMode(window, GLFW_CURSOR, captured ? GLFW_CURSOR_NORMAL : GLFW_CURSOR_DISABLED);
                firstMouse = true;   // no jump when the mouse is captured again
                break;
            }
            case GLFW_KEY_SPACE:         break;   // held: jump (walk mode)
            case GLFW_KEY_ENTER:         break;   // free
            case GLFW_KEY_BACKSPACE:     break;   // free
            case GLFW_KEY_LEFT_SHIFT:    break;   // held: move faster
            case GLFW_KEY_RIGHT_SHIFT:   break;   // free
            case GLFW_KEY_LEFT_CONTROL:  break;   // free
            case GLFW_KEY_RIGHT_CONTROL: break;   // free
            case GLFW_KEY_LEFT_ALT:      break;   // free (Option on a Mac)
            case GLFW_KEY_RIGHT_ALT:     break;   // free
            case GLFW_KEY_CAPS_LOCK:     break;   // free (macOS may not report it reliably)

            // ------------------------------------------------ function keys (on a MacBook: hold fn)
            case GLFW_KEY_F1:  break;   // free
            case GLFW_KEY_F2:  break;   // free
            case GLFW_KEY_F3:  break;   // free
            case GLFW_KEY_F4:  break;   // free
            case GLFW_KEY_F5:  break;   // free
            case GLFW_KEY_F6:  break;   // free
            case GLFW_KEY_F7:  break;   // free
            case GLFW_KEY_F8:  break;   // free
            case GLFW_KEY_F9:  break;   // free
            case GLFW_KEY_F10: break;   // free
            case GLFW_KEY_F11: break;   // free
            case GLFW_KEY_F12: break;   // free

            default:
                break;
        }
    }

    // held keys, read every frame in processMovement()
    if (key >= 0 && key < 1024) {
        if (action == GLFW_PRESS) {
            pressedKeys[key] = true;
        } else if (action == GLFW_RELEASE) {
            pressedKeys[key] = false;
        }
    }
}

void mouseCallback(GLFWwindow* window, double xpos, double ypos) {
    if (glfwGetInputMode(window, GLFW_CURSOR) != GLFW_CURSOR_DISABLED) {
        return;   // mouse released with TAB
    }
    if (cameraAnimator.isActive()) {
        return;   // the tour controls the view
    }

    if (firstMouse) {
        lastMouseX = xpos;
        lastMouseY = ypos;
        firstMouse = false;
        return;
    }

    const float dx = static_cast<float>(xpos - lastMouseX) * MOUSE_SENSITIVITY;
    const float dy = static_cast<float>(ypos - lastMouseY) * MOUSE_SENSITIVITY;
    lastMouseX = xpos;
    lastMouseY = ypos;

    // screen y goes down, so minus
    camera.rotateBy(-dy, dx);
}

void processMovement(float dt) {

    if (cameraAnimator.isActive()) {
        cameraAnimator.update(dt, camera);
        return;   // no moving during the tour
    }

    const float speed = pressedKeys[GLFW_KEY_LEFT_SHIFT] ? CAMERA_SUPER_SPEED : CAMERA_NORMAL_SPEED;
    const float step = speed * dt;

    const glm::vec3 before = camera.getPosition(); // position before the frame


    if (walkMode) {
        glm::vec3 forward = camera.getFrontDirection();
        forward.y = 0.0f;
        forward = glm::normalize(forward);
        const glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3(0.0f, 1.0f, 0.0f)));

        glm::vec3 position = camera.getPosition();

        // the direction the keys ask for
        glm::vec3 wish(0.0f);
        if (pressedKeys[GLFW_KEY_W]) wish += forward;
        if (pressedKeys[GLFW_KEY_S]) wish -= forward;
        if (pressedKeys[GLFW_KEY_A]) wish -= right;
        if (pressedKeys[GLFW_KEY_D]) wish += right;
        if (glm::length(wish) > 0.0f) wish = glm::normalize(wish);

        const bool onGround = position.y <= EYE_HEIGHT + 0.001f;

        if (onGround) {
            // ease the velocity to the target: speeds up with a key, slides to a stop without one
            // 1 - e^(-k*dt) so its the same at any fps
            const float blend = 1.0f - std::exp(-GROUND_ACCEL * dt);
            walkVelocity += (wish * speed - walkVelocity) * blend;
        } else {
            // in the air no friction - the momentum is kept
            const float airSpeed = glm::length(walkVelocity);
            if (const bool steering = glm::length(wish) > 0.0f; steering && airSpeed > 0.5f) {
                // turn the momentum where the keys + mouse point, same speed
                // (hold W and move the mouse, the jump curves where you look)
                const float blend = 1.0f - std::exp(-AIR_TURN * dt);
                if (const glm::vec3 turned = glm::mix(walkVelocity / airSpeed, wish, blend); glm::length(turned) > 0.001f) {
                    walkVelocity = glm::normalize(turned) * airSpeed;
                }
            } else if (steering) {
                // almost no momentum (jump from standing): small push, max walking speed
                walkVelocity += wish * AIR_ACCEL * dt;
                if (glm::length(walkVelocity) > speed) walkVelocity = glm::normalize(walkVelocity) * speed;
            }
        }
        position += walkVelocity * dt;

        if (onGround && pressedKeys[GLFW_KEY_SPACE]) {
            verticalVelocity = JUMP_SPEED;
        }

        verticalVelocity -= GRAVITY * dt;
        position.y += verticalVelocity * dt;

        if (position.y < EYE_HEIGHT) {
            position.y = EYE_HEIGHT;
            verticalVelocity = 0.0f;
        }

        camera.setPosition(position);
    } else {
        if (pressedKeys[GLFW_KEY_W]) camera.move(gps::MOVE_FORWARD,  step);
        if (pressedKeys[GLFW_KEY_S]) camera.move(gps::MOVE_BACKWARD, step);
        if (pressedKeys[GLFW_KEY_A]) camera.move(gps::MOVE_LEFT,     step);
        if (pressedKeys[GLFW_KEY_D]) camera.move(gps::MOVE_RIGHT,    step);
    }

    if (glm::vec3 after = camera.getPosition(); collides(after)) {
        const glm::vec3 onlyX(after.x, after.y, before.z);
        const glm::vec3 onlyZ(before.x, after.y, after.z);
        // blocked on one axis: slide on the other one and lose the speed into the wall
        if      (!collides(onlyX)) { after = onlyX; walkVelocity.z = 0.0f; }
        else if (!collides(onlyZ)) { after = onlyZ; walkVelocity.x = 0.0f; }
        else                       { after = glm::vec3(before.x, after.y, before.z); walkVelocity = glm::vec3(0.0f); }
        camera.setPosition(after);
    }

}


void updateWorld(const float dt) {

    elapsed_time += dt;

    if (!dayCyclePaused) {
        sunAngle += DAY_SPEED * dt;
        if (sunAngle >= 360.0f) sunAngle -= 360.0f;
    }

    const float a = glm::radians(sunAngle);
    const glm::vec3 sunDirection(std::cos(a), std::sin(a), 0.4f);
    const float sunHeight = std::sin(a);

    nightFactor = glm::clamp(0.5f - sunHeight * 2.5f, 0.0f, 1.0f);

    lighting.sun.direction = sunHeight >= 0.0f ? sunDirection : -sunDirection;
    lighting.sun.color = glm::mix(SUN_COLOR, MOON_COLOR, nightFactor);

    // carousel: top = base * spin, horse = top * place on the ring * up-down
    carouselAngle = std::fmod(carouselAngle + CAROUSEL_SPEED * dt, 360.0f);
    std::vector<gps::SceneObject>& objects = scene.getObjects();
    const glm::mat4 top = objects[carouselBase].transform
                        * glm::rotate(glm::mat4(1.0f), glm::radians(carouselAngle), glm::vec3(0.0f, 1.0f, 0.0f));
    objects[carouselTop].transform = top;
    for (size_t k = 0; k < carouselHorses.size(); k++) {
        const float slot = 360.0f * k / carouselHorses.size();                    // place on the ring
        const float bob  = 0.35f * std::sin(elapsed_time * 2.5f + k * 1.3f);     // up and down, not all at the same time
        objects[carouselHorses[k]].transform = top
            * glm::rotate(glm::mat4(1.0f), glm::radians(slot), glm::vec3(0.0f, 1.0f, 0.0f))
            * glm::translate(glm::mat4(1.0f), glm::vec3(HORSE_RADIUS, 1.6f + bob, 0.0f))
            * glm::rotate(glm::mat4(1.0f), glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f));   // face along the ring
    }
}

void initOpenGLWindow() {
    myWindow.Create(WINDOW_WIDTH, WINDOW_HEIGHT, "Project");
    glfwSwapInterval(0);   // no vsync, FrameTimer limits the fps
}

void setWindowCallbacks() {
	glfwSetWindowSizeCallback(myWindow.getWindow(), windowResizeCallback);
    glfwSetKeyCallback(myWindow.getWindow(), keyboardCallback);
    glfwSetCursorPosCallback(myWindow.getWindow(), mouseCallback);
    glfwSetInputMode(myWindow.getWindow(), GLFW_CURSOR, GLFW_CURSOR_DISABLED);
}

void initOpenGLState() {
	glClearColor(0.8f, 0.8f, 0.8f, 1.0f);
	glViewport(0, 0, myWindow.getWindowDimensions().width, myWindow.getWindowDimensions().height);
    glEnable(GL_FRAMEBUFFER_SRGB);   // gamma correct (textures are sRGB)
	glEnable(GL_DEPTH_TEST);         // enable depth-testing
	glDepthFunc(GL_LESS);            // depth-testing interprets a smaller value as "closer"
	glEnable(GL_CULL_FACE);          // cull face
	glCullFace(GL_BACK);             // cull back face
	glFrontFace(GL_CCW);             // GL_CCW for counter clock-wise
}

// is (x, z) on a path, in the lake or near a building? (for trees and rocks)
bool parkSpotTaken(float x, float z, const std::vector<glm::vec3>& taken, float spacing) {
    const float lx = (x - LAKE_CENTRE.x) / 33.0f, lz = (z - LAKE_CENTRE.z) / 31.0f;
    if (lx * lx + lz * lz < 1.0f) return true;                        // lake and the path around it
    if (std::abs(x) < 10.0f && z > -50.0f) return true;                // main path and the terrace
    if (std::abs(z + 20.0f) < 4.0f) return true;                       // cross path
    for (const glm::vec3& q : taken) {
        if (glm::length(glm::vec2(x - q.x, z - q.z)) < spacing) return true;
    }
    return false;
}

// the scene: Central Park with streets and skyscrapers around it
void initModels() {
    scene.init();
    std::mt19937    rng(42);                                              // fixed seed, same park every run
    std::uniform_real_distribution<float> turn(0.0f, 360.0f);

    // ------------------------------------------------ models
    scene.loadModel("ground",   "assets/models/scene/ground.obj");
    scene.loadModel("streets",  "assets/models/city/streets.obj");     // made with tools/citygen.py
    scene.loadModel("paths",    "assets/models/city/paths.obj");
    scene.loadModel("buildingA", "assets/models/city/building_a.obj");
    scene.loadModel("buildingB", "assets/models/city/building_b.obj");
    scene.loadModel("buildingC", "assets/models/city/building_c.obj");
    scene.loadModel("buildingD", "assets/models/city/building_d.obj");
    scene.loadModel("bench",    "assets/models/city/bench.obj");
    scene.loadModel("tree",     "assets/models/tree/tree_lite.obj");   // tools/treegen.py lite (3460 triangles)
    scene.loadModel("lamp",     "assets/models/lamp/lamp.obj");        // tools/propgen.py
    scene.loadModel("bulb",     "assets/models/lamp/bulb.obj");        // glowing bulb in the lantern
    scene.loadModel("fence",    "assets/models/scene/fence.obj");
    scene.loadModel("rock",     "assets/models/scene/rock.obj");
    scene.loadModel("crate",    "assets/models/scene/crate.obj");
    scene.loadModel("water",    "assets/models/scene/water.obj");
    scene.loadModel("sand",     "assets/models/scene/sand.obj");
    scene.loadModel("house",    "assets/models/scene/house.obj");
    scene.loadModel("cottage",  "assets/models/cottage/Cottage.obj");
    scene.loadModel("stall",    "assets/models/stall/stall.obj");
    scene.loadModel("teapot",   "assets/models/teapot/teapot20segUT.obj");
    scene.loadModel("carouselBase", "assets/models/carousel/carousel_base.obj");
    scene.loadModel("carouselTop",  "assets/models/carousel/carousel_top.obj");
    scene.loadModel("horse",        "assets/models/carousel/horse.obj");
    scene.loadTexture("stall", "assets/models/stall/stall_texture.png");   // stall .obj has no .mtl

    // ------------------------------------------------ ground, streets, paths
    scene.place("ground",  "", glm::vec3(0.0f, -0.01f, 0.0f));
    scene.place("streets", "", glm::vec3(0.0f));
    scene.place("paths",   "", glm::vec3(0.0f));

    // ------------------------------------------------ skyscrapers on all 4 sides facing the park
    const char* types[] = {"buildingA", "buildingB", "buildingC", "buildingD"};
    std::uniform_int_distribution<int> pickType(0, 3);
    std::uniform_real_distribution<float> buildingSize(0.85f, 1.2f);
    auto placeBuilding = [&](glm::vec3 position, float rotation) {
        const size_t index = scene.place(types[pickType(rng)], "", position, rotation, buildingSize(rng));
        scene.getObjects()[index].emissive = 0.75f;                    // windows light up at night
    };
    const float street = 19.0f + 17.0f;                                // sidewalk + road, then half a building
    for (float z = PARK_Z0 - 10.0f; z <= PARK_Z1 + 10.0f; z += 32.0f) {
        placeBuilding(glm::vec3(PARK_X0 - street, 0.0f, z), 90.0f);    // west row
        placeBuilding(glm::vec3(PARK_X1 + street, 0.0f, z), -90.0f);   // east row
    }
    for (float x = PARK_X0 - 30.0f; x <= PARK_X1 + 30.0f; x += 32.0f) {
        placeBuilding(glm::vec3(x, 0.0f, PARK_Z0 - street), 0.0f);     // north row
        if (std::abs(x) > 12.0f) {                                     // keep the view into the park open
            placeBuilding(glm::vec3(x, 0.0f, PARK_Z1 + street), 180.0f);   // south row
        }
    }

    // ------------------------------------------------ fence around the park with gates
    const float piece = 4.16f;                                         // length of one fence.obj
    for (float x = PARK_X0 + piece / 2; x < PARK_X1; x += piece) {
        scene.place("fence", "", glm::vec3(x, 0.0f, PARK_Z0));                          // north side
        if (std::abs(x) > 5.0f) scene.place("fence", "", glm::vec3(x, 0.0f, PARK_Z1));  // south side, gate at the main path
    }
    for (float z = PARK_Z0 + piece / 2; z < PARK_Z1; z += piece) {
        if (std::abs(z + 20.0f) < 4.0f) continue;                      // gates at the cross path
        scene.place("fence", "", glm::vec3(PARK_X0, 0.0f, z), 90.0f);  // west side
        scene.place("fence", "", glm::vec3(PARK_X1, 0.0f, z), 90.0f);  // east side
    }

    // lamp = post + bulb that glows at night + point light at the bulb
    auto placeLamp = [&](glm::vec3 position) {
        scene.place("lamp", "", position);
        const size_t bulb = scene.place("bulb", "", position);
        scene.getObjects()[bulb].emissive = 1.5f;
        if (lampLights.size() < MAX_LAMPS) {
            lampLights.push_back(position + glm::vec3(0.0f, LAMP_BULB_HEIGHT, 0.0f));
        }
    };

    // ------------------------------------------------ main path: trees, lamps, benches
    for (float z = 24.0f; z >= -32.0f; z -= 8.0f) {
        scene.place("tree", "", glm::vec3(-7.5f, 0.0f, z), turn(rng), 0.9f);
        scene.place("tree", "", glm::vec3( 7.5f, 0.0f, z), turn(rng), 0.9f);
    }
    for (float z = 20.0f; z >= -30.0f; z -= 24.0f) {                   // 3 lamps per side at z = 20, -4, -28
        placeLamp(glm::vec3(-4.2f, 0.0f, z));
        placeLamp(glm::vec3( 4.2f, 0.0f, z));
    }
    for (float z = 20.0f; z >= -30.0f; z -= 16.0f) {
        scene.place("bench", "", glm::vec3(-4.2f, 0.0f, z - 4.0f),  90.0f);    // facing the path
        scene.place("bench", "", glm::vec3( 4.2f, 0.0f, z - 4.0f), -90.0f);
    }

    // ------------------------------------------------ terrace: teapot on a plinth like a fountain
    scene.place("crate", "", glm::vec3(0.0f, 0.0f, -42.0f), 0.0f, 1.6f);
    const size_t teapot = scene.place("teapot", "", glm::vec3(0.0f, 0.98f, -48.0f), 180.0f, 2.0f);
    scene.getObjects()[teapot].reflectivity = 0.85f;

    // ------------------------------------------------ lake with lamps around it
    scene.place("sand",  "", LAKE_CENTRE, 0.0f, 0.9f);
    const size_t water = scene.place("water", "", LAKE_CENTRE + glm::vec3(0.0f, 0.02f, 0.0f), 0.0f, 0.9f);
    scene.getObjects()[water].reflectivity = 0.6f;                    // reflects the sky day and night
    for (int k = 0; k < 12; k++) {
        const float a = glm::two_pi<float>() * k / 12;
        placeLamp(LAKE_CENTRE + glm::vec3(std::cos(a) * 31.0f, 0.0f, std::sin(a) * 29.0f));
    }

    // ------------------------------------------------ park buildings
    scene.place("house",   "",      glm::vec3( 35.0f, 0.0f, -66.0f), -90.0f);   // boathouse facing the lake
    scene.place("cottage", "",      glm::vec3(-25.0f, 0.0f,  15.0f),  90.0f);   // cafe
    scene.place("stall",   "stall", glm::vec3( 19.0f, 0.0f,  20.0f), -90.0f);   // food stand at the entrance

    // ------------------------------------------------ carousel (animated in updateWorld)
    carouselBase = scene.place("carouselBase", "", glm::vec3(-22.0f, 0.0f, -6.0f));
    carouselTop  = scene.place("carouselTop",  "", glm::vec3(-22.0f, 0.0f, -6.0f));
    for (int k = 0; k < 8; k++) {
        carouselHorses.push_back(scene.place("horse", "", glm::vec3(0.0f)));   // transform set every frame
    }

    // ------------------------------------------------ trees and rocks on the grass
    std::vector<glm::vec3> taken = {
        {35.0f, 0.0f, -66.0f}, {-25.0f, 0.0f, 15.0f}, {19.0f, 0.0f, 20.0f}, {-22.0f, 0.0f, -6.0f}};
    std::uniform_real_distribution parkX(PARK_X0 + 4.0f, PARK_X1 - 4.0f);
    std::uniform_real_distribution parkZ(PARK_Z0 + 4.0f, PARK_Z1 - 4.0f);
    std::uniform_real_distribution treeSize(0.8f, 1.3f);
    std::uniform_real_distribution rockSize(2.0f, 4.0f);
    for (int placed = 0, tries = 0; placed < 36 && tries < 4000; tries++) {
        const float x = parkX(rng), z = parkZ(rng);
        if (parkSpotTaken(x, z, taken, 7.0f)) continue;
        scene.place("tree", "", glm::vec3(x, 0.0f, z), turn(rng), treeSize(rng));
        taken.emplace_back(x, 0.0f, z);
        placed++;
    }
    for (int placed = 0, tries = 0; placed < 8 && tries < 4000; tries++) {
        const float x = parkX(rng), z = parkZ(rng);
        if (parkSpotTaken(x, z, taken, 9.0f)) continue;
        scene.place("rock", "", glm::vec3(x, -0.3f, z), turn(rng), rockSize(rng));   // rocks like in central park
        taken.emplace_back(x, 0.0f, z);
        placed++;
    }

    // ------------------------------------------------ collision boxes, flat or moving things are not solid
    for (gps::SceneObject& object : scene.getObjects()) {
        const std::string& n = object.modelName;
        if (n == "ground" || n == "streets" || n == "paths" || n == "water" || n == "sand" ||
            n == "carouselTop" || n == "horse" || n == "bulb") continue;
        object.solid = true;
        computeBounds(object);
        if (n == "tree") {   // trees sway and only the trunk blocks the camera
            object.sway = 1.0f;
            object.boundsMin.x = object.boundsMin.z = -0.4f;
            object.boundsMax.x = object.boundsMax.z = 0.4f;
        }
    }
}

void initShaders() {
	myBasicShader.loadShader("shaders/basic.vert", "shaders/basic.frag");
    debugDraw.init("shaders/debug.vert", "shaders/debug.frag");
    shadowMap.init(2048, 2048, "shaders/depth.vert", "shaders/depth.frag");
    skyboxShader.loadShader("shaders/skyboxShader.vert", "shaders/skyboxShader.frag");
}

void initUniforms() {
	myBasicShader.useShaderProgram();

    lightSpaceLoc = glGetUniformLocation(myBasicShader.shaderProgram, "lightSpaceTrMatrix");
    shadowMapLoc  = glGetUniformLocation(myBasicShader.shaderProgram, "shadowMap");
    glUniform1i(shadowMapLoc, 3);

    skyboxLoc = glGetUniformLocation(myBasicShader.shaderProgram, "skybox");
    glUniform1i(skyboxLoc, 4);

    viewLoc       = glGetUniformLocation(myBasicShader.shaderProgram, "view");
    projectionLoc = glGetUniformLocation(myBasicShader.shaderProgram, "projection");

    sceneUniforms.model          = glGetUniformLocation(myBasicShader.shaderProgram, "model");
    sceneUniforms.normalMatrix   = glGetUniformLocation(myBasicShader.shaderProgram, "normalMatrix");
    sceneUniforms.diffuseTexture = glGetUniformLocation(myBasicShader.shaderProgram, "diffuseTexture");
    sceneUniforms.reflectivity = glGetUniformLocation(myBasicShader.shaderProgram, "reflectivity");
    timeLoc          = glGetUniformLocation(myBasicShader.shaderProgram, "time");
    windStrengthLoc  = glGetUniformLocation(myBasicShader.shaderProgram, "windStrength");


    sceneUniforms.sway = glGetUniformLocation(myBasicShader.shaderProgram, "sway");
    sceneUniforms.emissive = glGetUniformLocation(myBasicShader.shaderProgram, "emissive");

    flatShadingLoc =  glGetUniformLocation(myBasicShader.shaderProgram, "flatShading");
    nightSkyboxLoc = glGetUniformLocation(myBasicShader.shaderProgram, "skyboxNight");
    glUniform1i(nightSkyboxLoc, 5);
    nightFactorLoc = glGetUniformLocation(myBasicShader.shaderProgram, "nightFactor");
    fogDensityLoc  = glGetUniformLocation(myBasicShader.shaderProgram, "fogDensity");
    fogColorLoc    = glGetUniformLocation(myBasicShader.shaderProgram, "fogColor");
    lampCountLoc   = glGetUniformLocation(myBasicShader.shaderProgram, "lampCount");
    lampPosEyeLoc  = glGetUniformLocation(myBasicShader.shaderProgram, "lampPosEye");   // first element of the array
    lampColorLoc   = glGetUniformLocation(myBasicShader.shaderProgram, "lampColor");

    skyboxShader.useShaderProgram();
    skyNightSkyboxLoc = glGetUniformLocation(skyboxShader.shaderProgram, "skyboxNight");
    glUniform1i(skyNightSkyboxLoc, 5);
    skyNightFactorLoc = glGetUniformLocation(skyboxShader.shaderProgram, "nightFactor");
    skyFogDensityLoc  = glGetUniformLocation(skyboxShader.shaderProgram, "fogDensity");
    skyFogColorLoc    = glGetUniformLocation(skyboxShader.shaderProgram, "fogColor");
    myBasicShader.useShaderProgram();

    updateProjection();

    // lights
    lighting.init(myBasicShader);
    lighting.sun.direction = glm::vec3(0.0f, 1.0f, 1.0f);
    lighting.sun.color     = glm::vec3(0.2f, 0.2f, 0.25f);
    lighting.flashlight.color = glm::vec3(1.0f, 0.95f, 0.8f);
}

void initAnimation() {
    cameraAnimator.setShots({{path1a}, {path1b}, {path2a}, {path2b}, {path3a},
                             {path3b}, {path4a}, {path4b}, {path5a}, {path5b}});
    cameraAnimator.setSpeed(CAMERA_PATH_SPEED);
    cameraAnimator.lookAtTarget(glm::vec3(0,0,-38));

    cameraPathSamples = cameraAnimator.sample(50);    // whole tour for debug drawing (K)
}

void renderScene() {

    view = camera.getViewMatrix();
    const glm::vec3 eye = camera.getPosition();
    const float s = glm::clamp((eye.y - EYE_HEIGHT) / 60.0f, 0.0f, 1.0f);
    const float halfSize = glm::mix(30.0f, 150.0f, s);
    const glm::vec3 shadowCentre = glm::floor(glm::mix(glm::vec3(eye.x, 0.0f, eye.z),
                                                       glm::vec3(0.0f, 0.0f, -42.0f), s));
    const glm::mat4 lightSpace = gps::ShadowMap::computeLightSpaceMatrix(lighting.sun.direction, shadowCentre, halfSize);

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);            // always solid here, also in wireframe
    shadowMap.beginDepthPass(lightSpace);
    shadowMap.setWind(elapsed_time, windStrength);
    scene.draw(shadowMap.getShader(), shadowMap.getUniforms(), view);
    shadowMap.endDepthPass();

    const auto [width, height] = myWindow.getWindowDimensions();
    glViewport(0, 0, width, height);

    const GLenum polygonMode = polygonView == PolygonView::Wireframe ? GL_LINE : GL_FILL;

    glPolygonMode(GL_FRONT_AND_BACK, polygonMode);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    myBasicShader.useShaderProgram();
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
    lighting.upload(view);

    glUniformMatrix4fv(lightSpaceLoc, 1, GL_FALSE, glm::value_ptr(lightSpace));   // same matrix as the shadow pass
    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_2D, shadowMap.getDepthTexture());

    glActiveTexture(GL_TEXTURE4);
    glBindTexture(GL_TEXTURE_CUBE_MAP, daySkyBox.GetTextureId());
    glActiveTexture(GL_TEXTURE5);
    glBindTexture(GL_TEXTURE_CUBE_MAP, nightSkyBox.GetTextureId());

    glUniform1i(flatShadingLoc, flatShading ? 1 : 0);

    const glm::vec3 fogColor = fogColorNow();
    glUniform1f(nightFactorLoc, nightFactor);
    glUniform1f(fogDensityLoc, fogDensityNow());
    glUniform3fv(fogColorLoc, 1, glm::value_ptr(fogColor));

    // street lamps to eye space every frame (the view changes)
    // color * nightFactor so they are off during the day
    std::vector<glm::vec3> lampsEye;
    for (const glm::vec3& p : lampLights) {
        lampsEye.emplace_back(view * glm::vec4(p, 1.0f));
    }
    const glm::vec3 lampColor = LAMP_COLOR * LAMP_BRIGHTNESS * nightFactor;
    glUniform1i(lampCountLoc, static_cast<GLint>(lampsEye.size()));
    if (!lampsEye.empty()) {
        glUniform3fv(lampPosEyeLoc, static_cast<GLsizei>(lampsEye.size()), glm::value_ptr(lampsEye[0]));
    }
    glUniform3fv(lampColorLoc, 1, glm::value_ptr(lampColor));

    glUniform1f(timeLoc, elapsed_time);
    glUniform1f(windStrengthLoc, windStrength);

    scene.draw(myBasicShader, sceneUniforms, view, glm::mat4(1.0f), polygonView == PolygonView::Points);

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    skyboxShader.useShaderProgram();
    glUniform1f(skyNightFactorLoc, nightFactor);
    glUniform1f(skyFogDensityLoc, fogDensityNow());
    glUniform3fv(skyFogColorLoc, 1, glm::value_ptr(fogColor));
    daySkyBox.Draw(skyboxShader, view, projection);

    if (showDebug) {
        debugDraw.drawPath(cameraPathSamples, glm::vec3(0.2f, 0.6f, 1.0f), view, projection, 6.0f);
        debugDraw.drawPath(cameraAnimator.getControlPoints(),
                           glm::vec3(1.0f, 0.3f, 0.3f), view, projection, 16.0f);
    }
}

void cleanup() {
    std::cout << std::endl;   // new line after the telemetry line
    debugDraw.destroy();
    shadowMap.destroy();
    scene.clear();            // free the gpu stuff while the context still exists
    myWindow.Delete();
}

int main(const int argc, const char * argv[]) {
    (void)argc;

    // find shaders/ and assets/: next to the executable (the app folder),
    // else the project folder from cmake, else stay where we were started
    namespace fs = std::filesystem;
    std::error_code error;
    const fs::path exeDir = fs::canonical(fs::path(argv[0]), error).parent_path();
    if (!error && fs::exists(exeDir / "shaders")) {
        fs::current_path(exeDir);
    }
#ifdef PROJECT_ROOT
    else if (fs::exists(PROJECT_ROOT)) {
        fs::current_path(PROJECT_ROOT);
    }
#endif

    try {
        initOpenGLWindow();
    } catch (const std::exception& e) {
        std::cerr << e.what() << std::endl;
        return EXIT_FAILURE;
    }


    try {
        initOpenGLState();
        initModels();
        initSkybox();
        initShaders();
        initUniforms();
        initAnimation();
        setWindowCallbacks();
    } catch (const std::exception& e) {
        std::cerr << e.what() << std::endl;
        cleanup();
        return EXIT_FAILURE;
    }

	glCheckError();

    frameTimer.start();

	while (!glfwWindowShouldClose(myWindow.getWindow())) {
        const float dt = frameTimer.tick();

        processMovement(dt);
	    updateWorld(dt); // updates time elapsed since program start
	    renderScene();

		glfwPollEvents();
		glfwSwapBuffers(myWindow.getWindow());

        telemetry.update(dt, myWindow.getWindow(), camera, elapsed_time);
		glCheckError();

        frameTimer.waitForNextFrame();
	}

	cleanup();

    return EXIT_SUCCESS;
}

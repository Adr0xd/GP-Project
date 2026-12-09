#include "scene/ShadowMap.h"
#if defined (__APPLE__)
    #define GLFW_INCLUDE_GLCOREARB
    #define GL_SILENCE_DEPRECATION
#else
    #define GLEW_STATIC
    #include <GL/glew.h>
#endif

#include <GLFW/glfw3.h>

#include <glm/glm.hpp>                    // core glm functionality
#include <glm/gtc/matrix_transform.hpp>   // translate, rotate, scale, perspective
#include <glm/gtc/type_ptr.hpp>           // value_ptr: glm types -> float* for OpenGL
#include <glm/gtc/constants.hpp>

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

constexpr float CAMERA_NORMAL_SPEED = 5.0f;     // world units per second
constexpr float CAMERA_SUPER_SPEED  = 10.0f;    // with Left Shift
constexpr float MOUSE_SENSITIVITY   = 0.05f;    // degrees per pixel
constexpr float CAMERA_PATH_SPEED   = 15.0f;    // world units per second (P)

constexpr float FIELD_OF_VIEW = 55.0f;          // degrees, vertical
constexpr float NEAR_PLANE    = 0.1f;
constexpr float FAR_PLANE     = 1000.0f;
constexpr float CAMERA_RADIUS = 0.5f;           // collision

float sunAngle = 45.0f;

constexpr float DAY_SPEED = 5.0f;
const glm::vec3 SUN_COLOR(1.0, 0.95f, 0.85f);
const glm::vec3 MOON_COLOR(0.2f, 0.22f, 0.3f);

constexpr float OBJECT_MOVE_SPEED = 4.0f;
constexpr float OBJECT_ROTATE_SPEED = 90.0f;
constexpr float OBJECT_SCALE_SPEED = 0.8f;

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
    glm::vec3(0.0f, 4.0f, 15.0f),    // position
    glm::vec3(0.0f, 5.0f, -10.0f),   // target
    glm::vec3(0.0f, 1.0f, 0.0f));    // up

gps::CameraAnimator cameraAnimator;
int currentViewpoint = 0;            // C key: cycles through the path's control points

// ---------------------------------------------------------------- scene

gps::Scene scene;
gps::Lighting lighting;
gps::ShadowMap shadowMap;

// ---------------------------------------------------------------- debug

gps::DebugDraw debugDraw;
bool showDebug = false;              // K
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
GLint skyNightSkyboxLoc, skyNightFactorLoc;

bool fogEnabled = false;
GLint fogDensityLoc, fogColorLoc;
GLint skyFogDensityLoc, skyFogColorLoc;

int selectedObject = -1;

bool walkMode = false;
float verticalVelocity = 0.0f;

void initSkybox() {
    std::vector faces = {
        "assets/skybox/night/right.png",  "assets/skybox/night/left.png",
        "assets/skybox/night/top.png",    "assets/skybox/night/bottom.png",
        "assets/skybox/night/back.png",   "assets/skybox/night/front.png"
    };
    nightSkyBox.Load(faces);


    std::vector dayFaces = {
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

size_t windmillBody = 0;
size_t windmillBlades = 0;
float bladeAngle = 0.0f;
const glm::vec3 HUB_OFFSET(0.0f, 8.6f, 2.1f);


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
        }
		std::cout << "\n" << error << " | " << file << " (" << line << ")" << std::endl;
	}
	return errorCode;
}
#define glCheckError() glCheckError_(__FILE__, __LINE__)

// recompute the projection matrix for the current framebuffer size and send it
void updateProjection() {
    const WindowDimensions dims = myWindow.getWindowDimensions();
    projection = glm::perspective(glm::radians(FIELD_OF_VIEW),
                                  static_cast<float>(dims.width) / static_cast<float>(dims.height),
                                  NEAR_PLANE, FAR_PLANE);
    myBasicShader.useShaderProgram();
    glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));
}

void windowResizeCallback(GLFWwindow* window, int /*width*/, int /*height*/) {
    // width/height are in screen points; on Retina the framebuffer has 2x the pixels,
    // and the viewport / aspect ratio need the framebuffer size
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
    const glm::vec3 dayFog(0.55f, 0.6f, 0.68f);
    const glm::vec3 nightFog(0.02f, 0.025f, 0.04f);
    return glm::mix(dayFog, nightFog, nightFactor);
}

float fogDensityNow() {
    if (!fogEnabled) return 0.0f;
    return glm::mix(0.008f, 0.02f, nightFactor);
}

// collision: the box around a model, from its vertices, in the model's own space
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

// collision
bool collides(glm::vec3 point) {
    for (const gps::SceneObject& object : scene.getObjects()) {
        if (!object.solid) continue;

        // 1. bring the point into the model's own space: there the box is axis-aligned,
        //    whatever the object's rotation and scale
        const glm::vec3 local = glm::vec3(glm::inverse(object.transform) * glm::vec4(point, 1.0f));

        // 2. the point of the box closest to it (clamp = push each coordinate inside the box)
        const glm::vec3 closestLocal = glm::clamp(local, object.boundsMin, object.boundsMax);

        // 3. back to the world, and measure there, so the radius is in world units
        const glm::vec3 closest = glm::vec3(object.transform * glm::vec4(closestLocal, 1.0f));
        if (glm::length(point - closest) < CAMERA_RADIUS) {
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
            case GLFW_KEY_C: {        // jump to the next control point, looking at the stall
                const std::vector<glm::vec3> points = cameraAnimator.getPath().getControlPoints();
                camera.setPosition(points[currentViewpoint % points.size()]);
                camera.lookAt(glm::vec3(0.0f, 2.0f, 0.0f));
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
            case GLFW_KEY_K:          // debug drawing (camera path, control points)
                showDebug = !showDebug;
                break;
            case GLFW_KEY_L: break;   // free
            case GLFW_KEY_M: break;   // free
            case GLFW_KEY_N: break;   // free
            case GLFW_KEY_O: break;   // free
            case GLFW_KEY_P:          // fly along the camera path
                cameraAnimator.start();
                break;
            case GLFW_KEY_Q:          // walk (gravity, jumping) <-> fly
                walkMode = !walkMode;
                verticalVelocity = 0.0f;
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
            case GLFW_KEY_W: break;   // held: move forward
            case GLFW_KEY_X: break;   // free
            case GLFW_KEY_Y: {
                dayCyclePaused = !dayCyclePaused;
                break;
            }
            case GLFW_KEY_Z: break;   // planned, held: rotate selected object (counter-clockwise)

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
            case GLFW_KEY_EQUAL:         break;   // planned, held: scale selected object up   (= key, right of 0)
            case GLFW_KEY_MINUS:         break;   // planned, held: scale selected object down (- key, right of 0)
            case GLFW_KEY_LEFT_BRACKET:  break;   // free ([ key, right of P)
            case GLFW_KEY_RIGHT_BRACKET: break;   // free (])
            case GLFW_KEY_SEMICOLON:     break;   // free (;)
            case GLFW_KEY_APOSTROPHE:    break;   // free (')
            case GLFW_KEY_COMMA:         break;   // free (,)
            case GLFW_KEY_PERIOD:        break;   // free (.)
            case GLFW_KEY_SLASH:         break;   // free (/)
            case GLFW_KEY_BACKSLASH:     break;   // free (\)
            case GLFW_KEY_GRAVE_ACCENT:  break;   // free (` key, left of 1)

            // ------------------------------------------------ arrows
            case GLFW_KEY_UP:    break;   // planned, held: move selected object -Z (Shift: up)
            case GLFW_KEY_DOWN:  break;   // planned, held: move selected object +Z (Shift: down)
            case GLFW_KEY_LEFT:  break;   // planned, held: move selected object -X
            case GLFW_KEY_RIGHT: break;   // planned, held: move selected object +X

            // ------------------------------------------------ special keys
            case GLFW_KEY_ESCAPE:         // quit
                glfwSetWindowShouldClose(window, GL_TRUE);
                break;
            case GLFW_KEY_TAB: {          // capture / release the mouse cursor
                const bool captured = glfwGetInputMode(window, GLFW_CURSOR) == GLFW_CURSOR_DISABLED;
                glfwSetInputMode(window, GLFW_CURSOR, captured ? GLFW_CURSOR_NORMAL : GLFW_CURSOR_DISABLED);
                firstMouse = true;   // avoid a jump when the cursor is captured again
                break;
            }
            case GLFW_KEY_SPACE:         break;   // planned, held: jump (walk mode)
            case GLFW_KEY_ENTER:         break;   // free
            case GLFW_KEY_BACKSPACE:     break;   // free
            case GLFW_KEY_LEFT_SHIFT:    break;   // held: move faster; with arrows: move selected object up / down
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
        return;   // cursor released with TAB
    }
    if (cameraAnimator.isActive()) {
        return;   // the animation controls the view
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

    // screen y grows downward, looking up should increase pitch -> minus
    camera.rotateBy(-dy, dx);
}

void processMovement(float dt) {
    // if (pressedKeys[GLFW_KEY_Q]) sceneRotation += SCENE_ROTATION_SPEED * dt;
    // if (pressedKeys[GLFW_KEY_E]) sceneRotation -= SCENE_ROTATION_SPEED * dt;

    if (cameraAnimator.isActive()) {
        cameraAnimator.update(dt, camera);
        return;   // no manual movement during the animation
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

        if (pressedKeys[GLFW_KEY_W]) position += forward * step;
        if (pressedKeys[GLFW_KEY_S]) position -= forward * step;
        if (pressedKeys[GLFW_KEY_A]) position -= right * step;
        if (pressedKeys[GLFW_KEY_D]) position += right * step;

        const bool onGround = position.y <= EYE_HEIGHT + 0.001f;
        if (onGround && pressedKeys[GLFW_KEY_SPACE]) verticalVelocity = JUMP_SPEED;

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

    glm::vec3 after = camera.getPosition(); // position after the frame

    if (collides(after)) {
        const glm::vec3 onlyX(after.x, after.y, before.z);
        const glm::vec3 onlyZ(before.x, after.y, after.z);
        if      (!collides(onlyX)) after = onlyX;
        else if (!collides(onlyZ)) after = onlyZ;
        else                       after = glm::vec3(before.x, after.y, before.z);
        camera.setPosition(after);
    }




}


void updateWorld(float dt) {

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

    bladeAngle += 120.0f * dt;
    std::vector<gps::SceneObject> & objects = scene.getObjects();

    objects[windmillBlades].transform = objects[windmillBody].transform
                                  * glm::translate(glm::mat4(1.0f), HUB_OFFSET)
                                  * glm::rotate(glm::mat4(1.0f), glm::radians(bladeAngle), glm::vec3(0.0f, 0.0f, 1.0f));
}

void initOpenGLWindow() {
    myWindow.Create(WINDOW_WIDTH, WINDOW_HEIGHT, "Project");
    glfwSwapInterval(0);   // no vsync: the frame rate is limited by FrameTimer (MAX_FPS)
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
    glEnable(GL_FRAMEBUFFER_SRGB);   // gamma-correct output (textures are loaded as sRGB)
	glEnable(GL_DEPTH_TEST);         // enable depth-testing
	glDepthFunc(GL_LESS);            // depth-testing interprets a smaller value as "closer"
	glEnable(GL_CULL_FACE);          // cull face
	glCullFace(GL_BACK);             // cull back face
	glFrontFace(GL_CCW);             // GL_CCW for counter clock-wise
}

// the scene content: which models exist and where they stand
void initModels() {
    scene.init();

    scene.loadModel("stall",   "assets/models/stall/stall.obj");
    scene.loadModel("house",   "assets/models/scene/house.obj");
    scene.loadModel("tree",    "assets/models/scene/tree.obj");
    scene.loadModel("cottage", "assets/models/cottage/Cottage.obj");

    //ground
    scene.loadModel("ground", "assets/models/scene/ground.obj");


    // the stall's .obj has no .mtl, so its texture is loaded separately
    scene.loadTexture("stall", "assets/models/stall/stall_texture.png");

    //          model      texture   position                   rotation Y
    scene.place("stall",   "stall",  glm::vec3(  0.0f, 0.0f, 0.0f), 180.0f);
    scene.place("house",   "",       glm::vec3(-12.0f, 0.0f, 0.0f),  90.0f);
    scene.place("tree",    "",       glm::vec3( 0.0f, 0.0f, 8.0f));
    scene.place("cottage", "",       glm::vec3( 12.0f, 0.0f, 0.0f), 180.0f);
    scene.place("ground", "", glm::vec3(0.0f, -0.01f, 0.0f));

    // refelctive object
    scene.loadModel("teapot", "assets/models/teapot/teapot20segUT.obj");
    size_t teapot = scene.place("teapot", "", glm::vec3(4.0f, 0.5f, 6.0f), 180.0f, 1.5f);
    scene.getObjects()[teapot].reflectivity = 0.85f;

    scene.loadModel("windmillBody", "assets/models/windmill/windmill_body.obj");
    scene.loadModel("windmillBlades", "assets/models/windmill/windmill_blades.obj");
    windmillBody   = scene.place("windmillBody",   "", glm::vec3(-10.0f, 0.0f, -22.0f), 20.0f);
    windmillBlades = scene.place("windmillBlades", "", glm::vec3(0.0f));   // transform set every frame


    // collision boxes: everything except the ground is solid
    for (gps::SceneObject& object : scene.getObjects()) {
        if (object.modelName == "ground" || object.modelName == "windmillBlades") continue;
        object.solid = true;
        computeBounds(object);
    }
}

void initShaders() {
	myBasicShader.loadShader("shaders/basic.vert", "shaders/basic.frag");
    debugDraw.init("shaders/debug.vert", "shaders/debug.frag");
    shadowMap.init(4096, 4096, "shaders/depth.vert", "shaders/depth.frag");
    skyboxShader.loadShader("shaders/skyboxShader.vert", "shaders/skyboxShader.frag");
}

void initUniforms() {
	myBasicShader.useShaderProgram();

    lightSpaceLoc = glGetUniformLocation(myBasicShader.shaderProgram, "lightSpaceTrMatrix");
    shadowMapLoc  = glGetUniformLocation(myBasicShader.shaderProgram, "shadowMap");
    glUniform1i(shadowMapLoc, 3);   // the sampler reads texture unit 3: set once, never changes

    skyboxLoc = glGetUniformLocation(myBasicShader.shaderProgram, "skybox");
    glUniform1i(skyboxLoc, 4);

    viewLoc       = glGetUniformLocation(myBasicShader.shaderProgram, "view");
    projectionLoc = glGetUniformLocation(myBasicShader.shaderProgram, "projection");

    sceneUniforms.model          = glGetUniformLocation(myBasicShader.shaderProgram, "model");
    sceneUniforms.normalMatrix   = glGetUniformLocation(myBasicShader.shaderProgram, "normalMatrix");
    sceneUniforms.diffuseTexture = glGetUniformLocation(myBasicShader.shaderProgram, "diffuseTexture");
    sceneUniforms.reflectivity = glGetUniformLocation(myBasicShader.shaderProgram, "reflectivity");
    flatShadingLoc =  glGetUniformLocation(myBasicShader.shaderProgram, "flatShading");


    nightSkyboxLoc = glGetUniformLocation(myBasicShader.shaderProgram, "skyboxNight");
    glUniform1i(nightSkyboxLoc, 5);
    nightFactorLoc = glGetUniformLocation(myBasicShader.shaderProgram, "nightFactor");
    fogDensityLoc  = glGetUniformLocation(myBasicShader.shaderProgram, "fogDensity");
    fogColorLoc    = glGetUniformLocation(myBasicShader.shaderProgram, "fogColor");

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
    lighting.sun.color     = glm::vec3(0.2f, 0.2f, 0.25f);   // dim, bluish: night
    lighting.flashlight.color = glm::vec3(1.0f, 0.95f, 0.8f);
}

void initAnimation() {
    cameraAnimator.setPath(gps::BezierCurve(
        glm::vec3(  0.0f,  14.0f,  30.0f),
        glm::vec3(-63.0f,  23.0f,  15.0f),
        glm::vec3( 24.0f, -18.0f, -16.0f),
        glm::vec3( 35.0f,  50.0f, -36.0f)));
    cameraAnimator.setSpeed(CAMERA_PATH_SPEED);
    cameraAnimator.lookAtTarget(glm::vec3(0.0f, 2.0f, 0.0f));   // the stall

    cameraPathSamples = cameraAnimator.getPath().sample(50);    // for debug drawing
}

void renderScene() {

    view = camera.getViewMatrix();
    const glm::mat4 lightSpace = shadowMap.computeLightSpaceMatrix(lighting.sun.direction);

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);            // always solid here, even in wireframe mode
    shadowMap.beginDepthPass(lightSpace);
    scene.draw(shadowMap.getShader(), shadowMap.getUniforms(), view);
    shadowMap.endDepthPass();

    const auto [width, height] = myWindow.getWindowDimensions();
    glViewport(0, 0, width, height);

    const GLenum polygonMode = polygonView == PolygonView::Wireframe ? GL_LINE : polygonView == PolygonView::Points ? GL_POINT : GL_FILL;

    glPolygonMode(GL_FRONT_AND_BACK, polygonMode);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    myBasicShader.useShaderProgram();
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
    lighting.upload(view);

    glUniformMatrix4fv(lightSpaceLoc, 1, GL_FALSE, glm::value_ptr(lightSpace));   // same matrix as pass 1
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

    scene.draw(myBasicShader, sceneUniforms, view);

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    skyboxShader.useShaderProgram();
    glUniform1f(skyNightFactorLoc, nightFactor);
    glUniform1f(skyFogDensityLoc, fogDensityNow());
    glUniform3fv(skyFogColorLoc, 1, glm::value_ptr(fogColor));
    daySkyBox.Draw(skyboxShader, view, projection);

    if (showDebug) {
        debugDraw.drawPath(cameraPathSamples, glm::vec3(0.2f, 0.6f, 1.0f), view, projection, 6.0f);
        debugDraw.drawPath(cameraAnimator.getPath().getControlPoints(),
                           glm::vec3(1.0f, 0.3f, 0.3f), view, projection, 16.0f);
    }
}

void cleanup() {
    std::cout << std::endl;   // move past the telemetry status line
    debugDraw.destroy();
    shadowMap.destroy();
    scene.clear();            // GPU resources must be freed while the context still exists
    myWindow.Delete();
}

int main(const int argc, const char * argv[]) {
    (void)argc;
    (void)argv;

#ifdef PROJECT_ROOT
    // run from the project folder, so "shaders/..." and "assets/..." are found
    // no matter which folder CLion starts the program in
    std::filesystem::current_path(PROJECT_ROOT);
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

#include "Telemetry.hpp"

#define GLFW_INCLUDE_NONE   // only window functions are needed here, no OpenGL headers
#include <GLFW/glfw3.h>

#include <cmath>
#include <cstdio>
#include <utility>

namespace gps {

    Telemetry::Telemetry(std::string windowTitle) : baseTitle(std::move(windowTitle)) {}

    void Telemetry::update(float dt, GLFWwindow* window, const Camera& camera, float elapsed_time) {
        frames++;
        fpsAccumulator += dt;
        printAccumulator += dt;

        // FPS averaged over one second -> stable number in the title bar
        if (fpsAccumulator >= 1.0f) {
            fps = frames;
            frameMs = fpsAccumulator * 1000.0 / frames;

            char title[128];
            std::snprintf(title, sizeof(title), "%s - %d FPS", baseTitle.c_str(), fps);
            glfwSetWindowTitle(window, title);

            frames = 0;
            fpsAccumulator = 0.0f;
        }

        // terminal: \r returns to the start of the line, no \n -> the line is overwritten
        if (printAccumulator >= 0.1f) {
            const glm::vec3 p = camera.getPosition();
            const float yawDisplay = std::fmod(camera.getYaw() + 360.0f, 360.0f);

            std::printf("\r%6.2f ms | %4d FPS | cam (%7.2f, %7.2f, %7.2f) yaw %6.1f pitch %6.1f | Time Elapsed (sec): %7.2f",
                        frameMs, fps, p.x, p.y, p.z, yawDisplay, camera.getPitch(), elapsed_time);
            std::fflush(stdout);

            printAccumulator = 0.0f;
        }
    }
}

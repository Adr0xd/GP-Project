#include "FrameTimer.hpp"

#define GLFW_INCLUDE_NONE   // only the timer is needed here, no OpenGL headers
#include <GLFW/glfw3.h>

#include <chrono>
#include <thread>

namespace gps {

    FrameTimer::FrameTimer(double fps) : maxFps(fps) {}

    void FrameTimer::start() {
        lastTime = glfwGetTime();
        frameStart = lastTime;
    }

    float FrameTimer::tick() {
        const double now = glfwGetTime();
        float dt = static_cast<float>(now - lastTime);
        lastTime = now;
        frameStart = now;

        if (dt > MAX_DT) {
            dt = MAX_DT;
        }
        return dt;
    }

    void FrameTimer::waitForNextFrame() const {
        if (maxFps <= 0.0) {
            return;   // unlimited
        }

        const double frameEnd = frameStart + 1.0 / maxFps;
        const double remaining = frameEnd - glfwGetTime();

        // sleep for most of the remaining time (cheap but imprecise)...
        if (remaining > 0.002) {
            std::this_thread::sleep_for(std::chrono::duration<double>(remaining - 0.002));
        }
        // ...then spin for the last ~2 ms (precise)
        while (glfwGetTime() < frameEnd) {
        }
    }

    void FrameTimer::setMaxFps(double fps) {
        maxFps = fps;
    }

    double FrameTimer::getMaxFps() const {
        return maxFps;
    }
}

#ifndef Telemetry_hpp
#define Telemetry_hpp

#include "engine/Camera.hpp"

#include <string>

struct GLFWwindow;   // forward declaration: no need to include GLFW in the header

namespace gps {

    // The single place that writes runtime status to the terminal:
    // FPS in the window title (once per second) and one status line in the
    // terminal that is overwritten in place (10 times per second).
    class Telemetry {

    public:
        explicit Telemetry(std::string windowTitle = "OpenGL Project");

        // call once per frame
        void update(float dt, GLFWwindow* window, const Camera& camera, float elapsed_time);

    private:
        std::string baseTitle;

        int frames = 0;
        int fps = 0;
        float fpsAccumulator = 0.0f;
        float printAccumulator = 0.0f;
        double frameMs = 0.0;
    };
}

#endif /* Telemetry_hpp */

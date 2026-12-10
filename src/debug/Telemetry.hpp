#ifndef Telemetry_hpp
#define Telemetry_hpp

#include "engine/Camera.hpp"

#include <string>

struct GLFWwindow;   // forward declaration

namespace gps {

    // fps in the title and a status line in the terminal
    class Telemetry {

    public:
        explicit Telemetry(std::string windowTitle = "OpenGL Project");

        // every frame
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

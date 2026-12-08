#ifndef Lighting_hpp
#define Lighting_hpp

#include "engine/Shader.hpp"

#include <glm/glm.hpp>

namespace gps {

    // global light, infinitely far away (the sun / moon)
    struct DirectionalLight {
        glm::vec3 direction = glm::vec3(1.0f, 1.0f, 1.0f);   // world space, pointing TOWARD the light
        glm::vec3 color     = glm::vec3(1.0f, 1.0f, 1.0f);
    };

    // spotlight fixed to the camera. Its position and direction are constant
    // in eye space (origin, looking down -Z), so they live in the shader.
    struct Flashlight {
        bool enabled    = false;
        glm::vec3 color = glm::vec3(1.0f, 0.95f, 0.8f);       // slightly warm
    };

    // Holds the light settings and sends them to the shader.
    class Lighting {

    public:
        DirectionalLight sun;
        Flashlight flashlight;

        // look up the uniform locations once, after the shader is loaded
        void init(const Shader& shader);

        // send the current values; the shader must be in use (useShaderProgram)
        // and "view" must be this frame's view matrix
        void upload(const glm::mat4& view) const;

    private:
        GLint lightDirLoc = -1;
        GLint lightColorLoc = -1;
        GLint flashlightOnLoc = -1;
        GLint flashColorLoc = -1;
    };
}

#endif /* Lighting_hpp */

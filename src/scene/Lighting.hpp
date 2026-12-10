#ifndef Lighting_hpp
#define Lighting_hpp

#include "engine/Shader.hpp"

#include <glm/glm.hpp>

namespace gps {

    // sun / moon, infinitely far
    struct DirectionalLight {
        glm::vec3 direction = glm::vec3(1.0f, 1.0f, 1.0f);   // world space, towards the light
        glm::vec3 color     = glm::vec3(1.0f, 1.0f, 1.0f);
    };

    // flashlight on the camera
    // position and direction are fixed in eye space so they are in the shader
    struct Flashlight {
        bool enabled    = false;
        glm::vec3 color = glm::vec3(1.0f, 0.95f, 0.8f);       // a bit warm
    };

    // light settings, sends them to the shader
    class Lighting {

    public:
        DirectionalLight sun;
        Flashlight flashlight;

        // get the locations once after loading the shader
        void init(const Shader& shader);

        // send the values, shader must be in use
        // and view = this frames view matrix
        void upload(const glm::mat4& view) const;

    private:
        GLint lightDirLoc = -1;
        GLint lightColorLoc = -1;
        GLint flashlightOnLoc = -1;
        GLint flashColorLoc = -1;
    };
}

#endif /* Lighting_hpp */

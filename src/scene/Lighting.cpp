#include "Lighting.hpp"

#include <glm/gtc/type_ptr.hpp>

namespace gps {

    void Lighting::init(const Shader& shader) {
        lightDirLoc     = glGetUniformLocation(shader.shaderProgram, "lightDir");
        lightColorLoc   = glGetUniformLocation(shader.shaderProgram, "lightColor");
        flashlightOnLoc = glGetUniformLocation(shader.shaderProgram, "flashlightOn");
        flashColorLoc   = glGetUniformLocation(shader.shaderProgram, "flashColor");
    }

    void Lighting::upload(const glm::mat4& view) const {
        // the shader lights in eye space, so the direction must be converted too.
        // mat3(view): a direction must rotate with the camera but not move with it
        const glm::vec3 lightDirEye = glm::mat3(view) * sun.direction;

        // fade the sun out as it goes below the horizon, so it never lights through the ground
        const float aboveHorizon = glm::clamp(glm::normalize(sun.direction).y * 5.0f, 0.0f, 1.0f);
        const glm::vec3 color = sun.color * glm::max(aboveHorizon, 0.25f); // still have some moonlight

        glUniform3fv(lightDirLoc, 1, glm::value_ptr(lightDirEye));
        glUniform3fv(lightColorLoc, 1, glm::value_ptr(color));
        glUniform1i(flashlightOnLoc, flashlight.enabled ? 1 : 0);
        glUniform3fv(flashColorLoc, 1, glm::value_ptr(flashlight.color));
    }
}

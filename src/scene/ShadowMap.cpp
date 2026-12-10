#include "ShadowMap.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

namespace gps {

    void ShadowMap::init(int mapWidth, int mapHeight,
                         const std::string& vertexShaderPath, const std::string& fragmentShaderPath) {
        width = mapWidth;
        height = mapHeight;

        // 1. framebuffer object                       → handout 2.1.1, glGenFramebuffers
        // 2. depth texture + its parameters           → handout 2.1.1, glGenTextures ... GL_CLAMP_TO_BORDER
        // 3. attach texture to FBO, no colour buffer  → glBindFramebuffer, glFramebufferTexture2D,
        //                                               glDrawBuffer(GL_NONE), glReadBuffer(GL_NONE),
        //                                               glBindFramebuffer(GL_FRAMEBUFFER, 0)

        glGenFramebuffers(1, &fbo);

        glGenTextures(1, &depthTexture);
        glBindTexture(GL_TEXTURE_2D, depthTexture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, width, height, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);   // texture() now returns "lit" 0..1
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
        const float borderColor[] = {1.0f, 1.0f, 1.0f, 1.0f};
        glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);

        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthTexture, 0);
        glDrawBuffer(GL_NONE);
        glReadBuffer(GL_NONE);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);

        // 4. depth shader + its two uniform locations:
        depthShader.loadShader(vertexShaderPath, fragmentShaderPath);
        lightSpaceLoc = glGetUniformLocation(depthShader.shaderProgram, "lightSpaceTrMatrix");
        modelLoc      = glGetUniformLocation(depthShader.shaderProgram, "model");

        timeLoc = glGetUniformLocation(depthShader.shaderProgram, "time");
        windStrengthLoc = glGetUniformLocation(depthShader.shaderProgram, "windStrength");
        swayLoc = glGetUniformLocation(depthShader.shaderProgram, "sway");
    }

    void ShadowMap::destroy() {
        if (depthTexture != 0) { glDeleteTextures(1, &depthTexture); depthTexture = 0; }
        if (fbo != 0)          { glDeleteFramebuffers(1, &fbo);      fbo = 0; }
    }

    glm::mat4 ShadowMap::computeLightSpaceMatrix(const glm::vec3 lightDirection, const glm::vec3 centre, float halfSize) {
        const glm::vec3 lightPos = centre + glm::normalize(lightDirection) * 200.0f;   // far enough to see the tallest towers
        const glm::mat4 lightView = glm::lookAt(lightPos, centre, glm::vec3(0.0f, 1.0f, 0.0f));
        const glm::mat4 lightProjection = glm::ortho(-halfSize, halfSize, -halfSize, halfSize, 1.0f, 400.0f);
        return lightProjection * lightView;
    }

    void ShadowMap::beginDepthPass(const glm::mat4& lightSpaceMatrix) {
        glDisable(GL_CULL_FACE); // fix for the sun
        depthShader.useShaderProgram();
        glUniformMatrix4fv(lightSpaceLoc, 1, GL_FALSE, glm::value_ptr(lightSpaceMatrix));
        glViewport(0, 0, width, height);
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glClear(GL_DEPTH_BUFFER_BIT);
    }

    void ShadowMap::endDepthPass() {
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glEnable(GL_CULL_FACE); // normal culling for the main pass with the objects
    }

    void ShadowMap::setWind(float time, float windStrength) {
        glUniform1f(timeLoc, time);
        glUniform1f(windStrengthLoc, windStrength);
    }

    Shader& ShadowMap::getShader() {
        return depthShader;
    }

    SceneUniforms ShadowMap::getUniforms() const {
        SceneUniforms uniforms;          // normalMatrix and diffuseTexture stay -1 → ignored
        uniforms.model = modelLoc;
        uniforms.sway = swayLoc;
        return uniforms;
    }

    GLuint ShadowMap::getDepthTexture() const {
        return depthTexture;
    }
}
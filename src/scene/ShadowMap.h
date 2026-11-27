#ifndef ShadowMap_hpp
#define ShadowMap_hpp

#include "engine/Shader.hpp"
#include "scene/Scene.hpp"        // for SceneUniforms

#include <glm/glm.hpp>
#include <string>

namespace gps {

    // Depth map of the scene as seen from the sun (shadow mapping, pass 1).
    class ShadowMap {

    public:
        void init(int width, int height, const std::string& vertexShaderPath, const std::string& fragmentShaderPath);
        void destroy();

        glm::mat4 computeLightSpaceMatrix(glm::vec3 lightDirection) const;

        void beginDepthPass(const glm::mat4& lightSpaceMatrix);
        void endDepthPass();

        Shader& getShader();
        SceneUniforms getUniforms() const;
        GLuint getDepthTexture() const;

    private:
        int width = 2048;
        int height = 2048;

        GLuint fbo = 0;
        GLuint depthTexture = 0;

        Shader depthShader;
        GLint lightSpaceLoc = -1;
        GLint modelLoc = -1;
    };
}

#endif /* ShadowMap_hpp */
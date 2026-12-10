#ifndef DebugDraw_hpp
#define DebugDraw_hpp

#include "engine/Shader.hpp"

#include <glm/glm.hpp>

#include <string>
#include <vector>

namespace gps {

    // draws points and lines in world space for debugging
    // (paths, control points), not for the final scene
    class DebugDraw {

    public:
        // loads the shader and the buffer, needs a context
        void init(const std::string& vertexShaderPath, const std::string& fragmentShaderPath);
        void destroy();

        // points with a line between them (connect = true)
        void drawPath(const std::vector<glm::vec3>& points,
                      glm::vec3 color,
                      const glm::mat4& view,
                      const glm::mat4& projection,
                      float pointSize = 10.0f,
                      bool connect = true);

        void drawPoint(glm::vec3 point,
                       glm::vec3 color,
                       const glm::mat4& view,
                       const glm::mat4& projection,
                       float pointSize = 10.0f);

    private:
        Shader shader;
        GLuint vao = 0;
        GLuint vbo = 0;

        GLint viewLoc = -1;
        GLint projectionLoc = -1;
        GLint colorLoc = -1;
        GLint pointSizeLoc = -1;
        GLint roundPointsLoc = -1;
    };
}

#endif /* DebugDraw_hpp */

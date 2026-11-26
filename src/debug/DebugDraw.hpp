#ifndef DebugDraw_hpp
#define DebugDraw_hpp

#include "engine/Shader.hpp"

#include <glm/glm.hpp>

#include <string>
#include <vector>

namespace gps {

    // Draws unlit points and lines in world space - for visualising paths,
    // light positions, control points etc. Not meant for the final scene.
    class DebugDraw {

    public:
        // load the debug shader and create the vertex buffer; needs an OpenGL context
        void init(const std::string& vertexShaderPath, const std::string& fragmentShaderPath);
        void destroy();

        // points connected by a 1 px line (connect = true), with round dots on top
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

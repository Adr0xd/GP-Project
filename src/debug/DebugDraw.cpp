#include "DebugDraw.hpp"

#include <glm/gtc/type_ptr.hpp>

namespace gps {

    void DebugDraw::init(const std::string& vertexShaderPath, const std::string& fragmentShaderPath) {
        shader.loadShader(vertexShaderPath, fragmentShaderPath);

        // uniform locations never change after linking: look them up once
        viewLoc        = glGetUniformLocation(shader.shaderProgram, "view");
        projectionLoc  = glGetUniformLocation(shader.shaderProgram, "projection");
        colorLoc       = glGetUniformLocation(shader.shaderProgram, "color");
        pointSizeLoc   = glGetUniformLocation(shader.shaderProgram, "pointSize");
        roundPointsLoc = glGetUniformLocation(shader.shaderProgram, "roundPoints");

        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        // location 0 = one vec3 per vertex, tightly packed
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), nullptr);
        glEnableVertexAttribArray(0);
        glBindVertexArray(0);

        glEnable(GL_PROGRAM_POINT_SIZE);   // lets the vertex shader set gl_PointSize
    }

    void DebugDraw::destroy() {
        if (vbo != 0) { glDeleteBuffers(1, &vbo); vbo = 0; }
        if (vao != 0) { glDeleteVertexArrays(1, &vao); vao = 0; }
        if (shader.shaderProgram != 0) { glDeleteProgram(shader.shaderProgram); shader.shaderProgram = 0; }
    }

    void DebugDraw::drawPath(const std::vector<glm::vec3>& points,
                             glm::vec3 color,
                             const glm::mat4& view,
                             const glm::mat4& projection,
                             float pointSize,
                             bool connect) {
        if (points.empty()) {
            return;
        }

        shader.useShaderProgram();
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));
        glUniform3fv(colorLoc, 1, glm::value_ptr(color));
        glUniform1f(pointSizeLoc, pointSize);

        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER,
                     static_cast<GLsizeiptr>(points.size() * sizeof(glm::vec3)),
                     points.data(),
                     GL_DYNAMIC_DRAW);

        const GLsizei count = static_cast<GLsizei>(points.size());
        if (connect && count > 1) {
            glUniform1i(roundPointsLoc, 0);
            glDrawArrays(GL_LINE_STRIP, 0, count);
        }
        glUniform1i(roundPointsLoc, 1);
        glDrawArrays(GL_POINTS, 0, count);

        glBindVertexArray(0);
    }

    void DebugDraw::drawPoint(glm::vec3 point,
                              glm::vec3 color,
                              const glm::mat4& view,
                              const glm::mat4& projection,
                              float pointSize) {
        drawPath({point}, color, view, projection, pointSize, false);
    }
}

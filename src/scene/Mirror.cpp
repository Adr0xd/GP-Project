#include "Mirror.hpp"

#include <glm/gtc/type_ptr.hpp>

#include <stdexcept>

namespace gps {

    void Mirror::init(int w, int h, const std::string& vertexShaderPath, const std::string& fragmentShaderPath) {
        shader.loadShader(vertexShaderPath, fragmentShaderPath);
        modelLoc      = glGetUniformLocation(shader.shaderProgram, "model");
        viewLoc       = glGetUniformLocation(shader.shaderProgram, "view");
        projectionLoc = glGetUniformLocation(shader.shaderProgram, "projection");
        reflectionLoc = glGetUniformLocation(shader.shaderProgram, "reflection");
        screenSizeLoc = glGetUniformLocation(shader.shaderProgram, "screenSize");

        // the glass: two triangles, counter-clockwise seen from the front (+Z of the frame)
        const float x0 = -GLASS_HALF_WIDTH, x1 = GLASS_HALF_WIDTH;
        const float y0 = GLASS_BOTTOM, y1 = GLASS_TOP, z = GLASS_DEPTH;
        const float vertices[] = {
            x0, y0, z,   x1, y0, z,   x1, y1, z,
            x0, y0, z,   x1, y1, z,   x0, y1, z,
        };
        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
        glBindVertexArray(0);

        resize(w, h);
    }

    void Mirror::resize(int w, int h) {
        if (w <= 0 || h <= 0 || (w == width && h == height)) {
            return;
        }
        width = w;
        height = h;
        deleteTargets();
        createTargets();
    }

    void Mirror::createTargets() {
        // colour texture: sRGB, like the screen, so dark colours keep their precision
        glGenTextures(1, &colorTexture);
        glBindTexture(GL_TEXTURE_2D, colorTexture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_SRGB8_ALPHA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

        // depth: a renderbuffer, because nobody reads it as a texture
        glGenRenderbuffers(1, &depthBuffer);
        glBindRenderbuffer(GL_RENDERBUFFER, depthBuffer);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, width, height);

        glGenFramebuffers(1, &fbo);
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, colorTexture, 0);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depthBuffer);
        const GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        if (status != GL_FRAMEBUFFER_COMPLETE) {
            throw std::runtime_error("Mirror: reflection framebuffer is incomplete");
        }
    }

    void Mirror::deleteTargets() {
        if (fbo != 0)          { glDeleteFramebuffers(1, &fbo);          fbo = 0; }
        if (colorTexture != 0) { glDeleteTextures(1, &colorTexture);     colorTexture = 0; }
        if (depthBuffer != 0)  { glDeleteRenderbuffers(1, &depthBuffer); depthBuffer = 0; }
    }

    void Mirror::destroy() {
        deleteTargets();
        if (vbo != 0) { glDeleteBuffers(1, &vbo);      vbo = 0; }
        if (vao != 0) { glDeleteVertexArrays(1, &vao); vao = 0; }
    }

    glm::vec4 Mirror::plane(const glm::mat4& frameModel) {
        // a point of the glass and its normal (+Z of the frame), moved into the world
        const glm::vec3 point  = glm::vec3(frameModel * glm::vec4(0.0f, GLASS_BOTTOM, GLASS_DEPTH, 1.0f));
        const glm::vec3 normal = glm::normalize(glm::vec3(frameModel * glm::vec4(0.0f, 0.0f, 1.0f, 0.0f)));
        return glm::vec4(normal, -glm::dot(normal, point));
    }

    glm::mat4 Mirror::reflectionMatrix(const glm::mat4& frameModel) {
        // reflect(x) = x - 2 (n . x + d) n   ->   [ I - 2 n n^T  |  -2 d n ]
        const glm::vec4 p = plane(frameModel);
        const glm::vec3 n = glm::vec3(p);
        const float d = p.w;

        glm::mat4 m(1.0f);
        for (int column = 0; column < 3; column++) {
            for (int row = 0; row < 3; row++) {
                m[column][row] = (column == row ? 1.0f : 0.0f) - 2.0f * n[row] * n[column];
            }
            m[3][column] = -2.0f * d * n[column];   // translation (last column)
        }
        return m;
    }

    bool Mirror::isFacing(const glm::mat4& frameModel, glm::vec3 point) {
        const glm::vec4 p = plane(frameModel);
        return glm::dot(glm::vec3(p), point) + p.w > 0.0f;
    }

    void Mirror::beginReflectionPass() {
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glViewport(0, 0, width, height);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // a reflection turns every triangle's corner order around: front faces become clockwise
        glFrontFace(GL_CW);
        // cut away everything behind the glass (basic.vert writes gl_ClipDistance[0])
        glEnable(GL_CLIP_DISTANCE0);
    }

    void Mirror::endReflectionPass() {
        glDisable(GL_CLIP_DISTANCE0);
        glFrontFace(GL_CCW);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }

    void Mirror::draw(const glm::mat4& view, const glm::mat4& projection, const glm::mat4& frameModel, glm::vec2 screenSize) {
        shader.useShaderProgram();
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(frameModel));
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));
        glUniform2fv(screenSizeLoc, 1, glm::value_ptr(screenSize));

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, colorTexture);
        glUniform1i(reflectionLoc, 0);

        glBindVertexArray(vao);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glBindVertexArray(0);
    }
}

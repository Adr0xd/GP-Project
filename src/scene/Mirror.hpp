#ifndef Mirror_hpp
#define Mirror_hpp

#include "engine/Shader.hpp"

#include <glm/glm.hpp>

#include <string>

namespace gps {

    // A flat mirror with a real reflection of the scene (planar reflection).
    //
    // Every frame the scene is drawn a second time, mirrored across the glass's
    // plane, into a texture of the same size as the window. The glass then shows
    // that texture: each pixel of the glass reads the texture at its own screen
    // position, so it shows exactly what lies "behind" the glass in the mirror world.
    //
    // The glass is a rectangle in the frame model's own space (see GLASS_* below,
    // the same numbers as tools/propgen.py). Pass the frame's model matrix to the
    // functions, so the mirror follows the frame when it is moved or rotated.
    //
    // Typical use, every frame:
    //     if (mirror.isFacing(model, cameraPos)) {
    //         mirror.beginReflectionPass();
    //         ... draw the scene with view * Mirror::reflectionMatrix(model), clip plane = Mirror::plane(model)
    //         mirror.endReflectionPass();
    //     }
    //     ... draw the scene normally
    //     mirror.draw(view, projection, model, screenSize);
    class Mirror {

    public:
        // the glass, in the frame's own space: x in [-HALF_WIDTH, HALF_WIDTH], y in [BOTTOM, TOP], at z = DEPTH
        static constexpr float GLASS_HALF_WIDTH = 0.9f;
        static constexpr float GLASS_BOTTOM     = 0.4f;
        static constexpr float GLASS_TOP        = 2.6f;
        static constexpr float GLASS_DEPTH      = 0.03f;

        // load the shader and create the reflection framebuffer; needs an OpenGL context
        void init(int width, int height, const std::string& vertexShaderPath, const std::string& fragmentShaderPath);
        // the reflection texture always matches the window's framebuffer size
        void resize(int width, int height);
        void destroy();

        // the glass's plane in world space, as (normal, d) with normal . x + d = 0; the normal points out of the glass
        static glm::vec4 plane(const glm::mat4& frameModel);
        // the matrix that mirrors any world point across the glass's plane
        static glm::mat4 reflectionMatrix(const glm::mat4& frameModel);
        // true when the point (the camera) is on the glass's side: otherwise the reflection cannot be seen
        static bool isFacing(const glm::mat4& frameModel, glm::vec3 point);

        // render into the reflection texture: mirrored winding, clipping on
        void beginReflectionPass();
        void endReflectionPass();

        // draw the glass, showing the reflection texture
        void draw(const glm::mat4& view, const glm::mat4& projection, const glm::mat4& frameModel, glm::vec2 screenSize);

    private:
        void createTargets();
        void deleteTargets();

        Shader shader;
        GLint modelLoc = -1, viewLoc = -1, projectionLoc = -1, reflectionLoc = -1, screenSizeLoc = -1;

        GLuint vao = 0, vbo = 0;            // the glass rectangle
        GLuint fbo = 0;                     // where the mirrored scene is drawn
        GLuint colorTexture = 0;            // ... its colours, read by the glass
        GLuint depthBuffer = 0;             // ... and its depth buffer (needed for the depth test)
        int width = 0, height = 0;
    };
}

#endif /* Mirror_hpp */

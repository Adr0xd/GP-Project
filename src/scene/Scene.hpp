#ifndef Scene_hpp
#define Scene_hpp

#include "engine/Model3D.hpp"

#include <glm/glm.hpp>

#include <map>
#include <memory>
#include <string>
#include <vector>

namespace gps {

    // One placed instance of a model. The same model can be placed many times
    // (e.g. 20 trees) - the geometry is loaded once and shared.
    struct SceneObject {
        std::string modelName;   // for debugging / lookups
        Model3D* model;          // not owned: the Scene owns all models
        GLuint texture;          // 0 = use the textures from the model's .mtl file
        glm::mat4 transform;     // model matrix: position, rotation, scale
        float reflectivity = 0.0f;
        float sway = 0.0f;
        float emissive = 0.0f;          // > 0: the texture's alpha glows at night (lit windows)
        bool solid = false;             // true = the camera cannot pass through it
        glm::vec3 boundsMin = glm::vec3(0.0f);   // box around the model, in the model's own space
        glm::vec3 boundsMax = glm::vec3(0.0f);
    };

    // uniform locations the Scene needs to draw objects with a shader
    struct SceneUniforms {
        GLint model = -1;
        GLint normalMatrix = -1;
        GLint diffuseTexture = -1;
        GLint reflectivity = -1;
        GLint sway = -1;
        GLint emissive = -1;
    };

    // Owns all models, textures and placed objects, and draws them.
    //
    // Typical use:
    //     scene.init();
    //     scene.loadModel("tree", "assets/models/scene/tree.obj");
    //     scene.place("tree", "", glm::vec3(-5, 0, 8));
    //     ...
    //     scene.draw(shader, uniforms, view);      // every frame
    //     scene.clear();                           // before the window is destroyed
    class Scene {

    public:
        // creates the fallback texture; needs an OpenGL context
        void init();

        // load an .obj (+ its .mtl and textures) under a name
        void loadModel(const std::string& name, const std::string& objPath);

        // load an image as a texture under a name (for models without an .mtl texture)
        void loadTexture(const std::string& name, const std::string& imagePath);

        // place an instance of a loaded model in the world
        // textureName: "" = use the model's own .mtl textures
        // returns the index of the new object in getObjects()
        size_t place(const std::string& modelName,
                     const std::string& textureName,
                     glm::vec3 position,
                     float rotationYDegrees = 0.0f,
                     float scale = 1.0f);

        // draw every object; shader must use the uniforms in "uniforms"
        // sceneTransform is applied on top of every object (Q/E rotation)
        void draw(Shader& shader,
                  const SceneUniforms& uniforms,
                  const glm::mat4& view,
                  const glm::mat4& sceneTransform = glm::mat4(1.0f),
                  bool asPoints = false) const;

        // free all GPU resources; call before the OpenGL context is destroyed
        void clear();

        std::vector<SceneObject>& getObjects();

    private:
        static GLuint readTextureFromFile(const std::string& path);
        static GLuint createSolidTexture(unsigned char r, unsigned char g, unsigned char b);

        std::map<std::string, std::unique_ptr<Model3D>> models;
        std::map<std::string, GLuint> textures;
        std::vector<SceneObject> objects;

        // bound when an object has no texture, so the shader never samples an empty unit
        GLuint whiteTexture = 0;
    };
}

#endif /* Scene_hpp */

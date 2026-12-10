#ifndef Scene_hpp
#define Scene_hpp

#include "engine/Model3D.hpp"

#include <glm/glm.hpp>

#include <map>
#include <memory>
#include <string>
#include <vector>

namespace gps {

    // one placed copy of a model
    // same model can be placed many times, loaded once
    struct SceneObject {
        std::string modelName;   // name of the model
        Model3D* model;          // Scene owns the models
        GLuint texture;          // 0 = textures from the .mtl
        glm::mat4 transform;     // model matrix
        float reflectivity = 0.0f;
        float sway = 0.0f;
        float emissive = 0.0f;          // > 0 = alpha glows at night
        bool solid = false;             // camera collides with it
        glm::vec3 boundsMin = glm::vec3(0.0f);   // collision box in model space
        glm::vec3 boundsMax = glm::vec3(0.0f);
    };

    // uniform locations for drawing objects
    struct SceneUniforms {
        GLint model = -1;
        GLint normalMatrix = -1;
        GLint diffuseTexture = -1;
        GLint reflectivity = -1;
        GLint sway = -1;
        GLint emissive = -1;
    };

    // all models, textures and placed objects
    // use:
    //     scene.init();
    //     scene.loadModel("tree", "assets/models/scene/tree.obj");
    // scene.loadModel("tree", "assets/models/tree/tree_lite.obj");
    //     ...
    //     scene.draw(shader, uniforms, view);      // every frame
    //     scene.clear();                           // before the window is destroyed
    class Scene {

    public:
        // white fallback texture, needs a context
        void init();

        // load an .obj with a name
        void loadModel(const std::string& name, const std::string& objPath);

        // load an image as a texture with a name
        void loadTexture(const std::string& name, const std::string& imagePath);

        // place a copy of a model
        // "" = textures from the .mtl
        // returns the index in getObjects()
        size_t place(const std::string& modelName,
                     const std::string& textureName,
                     glm::vec3 position,
                     float rotationYDegrees = 0.0f,
                     float scale = 1.0f);

        // draw every object
        // sceneTransform goes on top of every object
        void draw(Shader& shader,
                  const SceneUniforms& uniforms,
                  const glm::mat4& view,
                  const glm::mat4& sceneTransform = glm::mat4(1.0f),
                  bool asPoints = false) const;

        // free everything before the context is gone
        void clear();

        std::vector<SceneObject>& getObjects();

    private:
        static GLuint readTextureFromFile(const std::string& path);
        static GLuint createSolidTexture(unsigned char r, unsigned char g, unsigned char b);

        std::map<std::string, std::unique_ptr<Model3D>> models;
        std::map<std::string, GLuint> textures;
        std::vector<SceneObject> objects;

        // for objects with no texture
        GLuint whiteTexture = 0;
    };
}

#endif /* Scene_hpp */

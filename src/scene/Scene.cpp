#include "Scene.hpp"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <cstdio>
#include <stdexcept>

namespace gps {

    void Scene::init() {
        whiteTexture = createSolidTexture(255, 255, 255);
    }

    void Scene::loadModel(const std::string& name, const std::string& objPath) {
        auto model = std::make_unique<Model3D>();
        model->LoadModel(objPath);   // base path for textures = the .obj's folder
        models[name] = std::move(model);
    }

    void Scene::loadTexture(const std::string& name, const std::string& imagePath) {
        textures[name] = readTextureFromFile(imagePath);
    }

    size_t Scene::place(const std::string& modelName,
                        const std::string& textureName,
                        glm::vec3 position,
                        float rotationYDegrees,
                        float scale) {
        auto modelIt = models.find(modelName);
        if (modelIt == models.end()) {
            throw std::runtime_error("Scene::place: model '" + modelName + "' was not loaded");
        }

        GLuint texture = 0;
        if (!textureName.empty()) {
            auto textureIt = textures.find(textureName);
            if (textureIt == textures.end()) {
                throw std::runtime_error("Scene::place: texture '" + textureName + "' was not loaded");
            }
            texture = textureIt->second;
        }

        // read right to left: scale first, then rotate, then move into place
        glm::mat4 transform = glm::translate(glm::mat4(1.0f), position);
        transform = glm::rotate(transform, glm::radians(rotationYDegrees), glm::vec3(0.0f, 1.0f, 0.0f));
        transform = glm::scale(transform, glm::vec3(scale));

        objects.push_back({modelName, modelIt->second.get(), texture, transform});
        return objects.size() - 1;
    }

    void Scene::draw(Shader& shader,
                     const SceneUniforms& uniforms,
                     const glm::mat4& view,
                     const glm::mat4& sceneTransform,
                     bool asPoints) const {
        shader.useShaderProgram();

        for (const SceneObject& object : objects) {
            // Mesh::Draw of models whose .mtl has map_Ka + map_Kd sets the
            // "diffuseTexture" sampler to unit 1 and leaves it there.
            // Point it back at unit 0 before every object.
            glUniform1i(uniforms.diffuseTexture, 0);

            // our texture (or white) on unit 0; if the mesh has its own .mtl
            // textures, Mesh::Draw binds those on top of this
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, object.texture != 0 ? object.texture : whiteTexture);

            const glm::mat4 model = sceneTransform * object.transform;
            const glm::mat3 normalMatrix = glm::mat3(glm::inverseTranspose(view * model));

            glUniformMatrix4fv(uniforms.model, 1, GL_FALSE, glm::value_ptr(model));
            glUniformMatrix3fv(uniforms.normalMatrix, 1, GL_FALSE, glm::value_ptr(normalMatrix));
            glUniform1f(uniforms.reflectivity, object.reflectivity);
            glUniform1f(uniforms.sway, object.sway);
            glUniform1f(uniforms.emissive, object.emissive);
            
            object.model->Draw(shader, asPoints);
        }
    }

    void Scene::clear() {
        objects.clear();
        models.clear();   // unique_ptr deletes each Model3D -> its destructor frees VAOs/VBOs/textures

        for (auto& entry : textures) {
            glDeleteTextures(1, &entry.second);
        }
        textures.clear();

        if (whiteTexture != 0) {
            glDeleteTextures(1, &whiteTexture);
            whiteTexture = 0;
        }
    }

    std::vector<SceneObject>& Scene::getObjects() {
        return objects;
    }

    GLuint Scene::readTextureFromFile(const std::string& path) {
        int width, height, channels;

        stbi_set_flip_vertically_on_load(true);    // OpenGL UV (0,0) = bottom-left
        unsigned char* data = stbi_load(path.c_str(), &width, &height, &channels, 4);
        stbi_set_flip_vertically_on_load(false);   // global setting: reset it (Model3D flips by hand)

        if (!data) {
            throw std::runtime_error("Could not load texture " + path);
        }

        GLuint id;
        glGenTextures(1, &id);
        glBindTexture(GL_TEXTURE_2D, id);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_SRGB8_ALPHA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glBindTexture(GL_TEXTURE_2D, 0);

        stbi_image_free(data);   // the pixels now live on the GPU
        return id;
    }

    GLuint Scene::createSolidTexture(unsigned char r, unsigned char g, unsigned char b) {
        const unsigned char pixel[4] = {r, g, b, 255};

        GLuint id;
        glGenTextures(1, &id);
        glBindTexture(GL_TEXTURE_2D, id);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
        // no mipmaps -> must not use a MIPMAP filter, or the texture is "incomplete"
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glBindTexture(GL_TEXTURE_2D, 0);
        return id;
    }
}

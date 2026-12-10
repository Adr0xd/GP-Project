#ifndef Camera_hpp
#define Camera_hpp

#include <glm/glm.hpp>
#include <glm/gtx/transform.hpp>

namespace gps {

    enum MOVE_DIRECTION {MOVE_FORWARD, MOVE_BACKWARD, MOVE_RIGHT, MOVE_LEFT};

    // fps camera
    // keeps its own yaw/pitch so mouse, lookAt and the tour agree
    class Camera {

    public:
        Camera(glm::vec3 position, glm::vec3 target, glm::vec3 up);

        // view matrix (glm::lookAt)
        glm::mat4 getViewMatrix() const;

        // move front/right by speed units
        void move(MOVE_DIRECTION direction, float speed);

        // set the angles in degrees
        // yaw   - around Y (-90 = looking down -Z)
        // pitch - around X (clamped to -89..89)
        void rotate(float pitch, float yaw);

        // add to the angles (mouse)
        void rotateBy(float deltaPitch, float deltaYaw);

        // face a point in world space
        void lookAt(glm::vec3 target);

        void setPosition(glm::vec3 position);
        glm::vec3 getPosition() const;
        glm::vec3 getFrontDirection() const;
        float getYaw() const;
        float getPitch() const;

    private:
        glm::vec3 cameraPosition;
        glm::vec3 cameraTarget;
        glm::vec3 cameraFrontDirection;
        glm::vec3 cameraRightDirection;
        glm::vec3 cameraUpDirection;
        glm::vec3 worldUp;

        float yaw;     // degrees
        float pitch;   // degrees
    };
}

#endif /* Camera_hpp */

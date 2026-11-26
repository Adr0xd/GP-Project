#ifndef Camera_hpp
#define Camera_hpp

#include <glm/glm.hpp>
#include <glm/gtx/transform.hpp>

namespace gps {

    enum MOVE_DIRECTION {MOVE_FORWARD, MOVE_BACKWARD, MOVE_RIGHT, MOVE_LEFT};

    // First-person camera.
    // The camera stores its own yaw/pitch, so mouse look, lookAt() and the
    // Bezier camera animation always agree on where the camera is facing.
    class Camera {

    public:
        Camera(glm::vec3 position, glm::vec3 target, glm::vec3 up);

        // view matrix for the shaders, built with glm::lookAt()
        glm::mat4 getViewMatrix() const;

        // move along the front / right direction by "speed" world units
        void move(MOVE_DIRECTION direction, float speed);

        // set the orientation to absolute angles, in degrees
        // yaw   - rotation around the Y axis (-90 = looking down -Z)
        // pitch - rotation around the X axis (clamped to [-89, 89])
        void rotate(float pitch, float yaw);

        // add to the current angles (used by mouse look)
        void rotateBy(float deltaPitch, float deltaYaw);

        // turn the camera so it faces a point in world space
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

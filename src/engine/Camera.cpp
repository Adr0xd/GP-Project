#include "Camera.hpp"

#include <cmath>

namespace gps {

    Camera::Camera(glm::vec3 position, glm::vec3 target, glm::vec3 up) {
        cameraPosition = position;
        worldUp = glm::normalize(up);
        yaw = -90.0f;
        pitch = 0.0f;

        // yaw/pitch from the first target
        lookAt(target);
    }

    glm::mat4 Camera::getViewMatrix() const {
        return glm::lookAt(cameraPosition, cameraPosition + cameraFrontDirection, cameraUpDirection);
    }

    void Camera::move(const MOVE_DIRECTION direction, const float speed) {
        switch (direction) {
            case MOVE_FORWARD:  cameraPosition += cameraFrontDirection * speed; break;
            case MOVE_BACKWARD: cameraPosition -= cameraFrontDirection * speed; break;
            case MOVE_RIGHT:    cameraPosition += cameraRightDirection * speed; break;
            case MOVE_LEFT:     cameraPosition -= cameraRightDirection * speed; break;
        }
        cameraTarget = cameraPosition + cameraFrontDirection;
    }

    void Camera::rotate(float newPitch, float newYaw) {
        // at 90 front is parallel to up and the cross is 0, camera flips
        pitch = glm::clamp(newPitch, -89.0f, 89.0f);
        yaw   = std::fmod(newYaw, 360.0f);

        // spherical to cartesian
        glm::vec3 front;
        front.x = std::cos(glm::radians(yaw)) * std::cos(glm::radians(pitch));
        front.y = std::sin(glm::radians(pitch));
        front.z = std::sin(glm::radians(yaw)) * std::cos(glm::radians(pitch));

        cameraFrontDirection = glm::normalize(front);
        cameraRightDirection = glm::normalize(glm::cross(cameraFrontDirection, worldUp));
        cameraUpDirection    = glm::normalize(glm::cross(cameraRightDirection, cameraFrontDirection));
        cameraTarget         = cameraPosition + cameraFrontDirection;
    }

    void Camera::rotateBy(float deltaPitch, float deltaYaw) {
        rotate(pitch + deltaPitch, yaw + deltaYaw);
    }

    void Camera::lookAt(glm::vec3 target) {
        glm::vec3 direction = target - cameraPosition;
        if (glm::length(direction) < 1e-6f) {
            return;   // target is on the camera, nothing to look at
        }
        direction = glm::normalize(direction);

        // cartesian to spherical (inverse of rotate)
        float newPitch = glm::degrees(std::asin(glm::clamp(direction.y, -1.0f, 1.0f)));
        float newYaw   = glm::degrees(std::atan2(direction.z, direction.x));
        rotate(newPitch, newYaw);
    }

    void Camera::setPosition(glm::vec3 position) {
        cameraPosition = position;
        cameraTarget   = cameraPosition + cameraFrontDirection;   // keep the same direction
    }

    glm::vec3 Camera::getPosition() const {
        return cameraPosition;
    }

    glm::vec3 Camera::getFrontDirection() const {
        return cameraFrontDirection;
    }

    float Camera::getYaw() const {
        return yaw;
    }

    float Camera::getPitch() const {
        return pitch;
    }
}

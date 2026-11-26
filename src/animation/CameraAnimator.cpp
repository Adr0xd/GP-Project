#include "CameraAnimator.hpp"

namespace gps {

    void CameraAnimator::setPath(const BezierCurve& curve) {
        path = curve;
        t = 0.0f;
    }

    const BezierCurve& CameraAnimator::getPath() const {
        return path;
    }

    void CameraAnimator::setSpeed(float unitsPerSecond) {
        speed = unitsPerSecond;
    }

    void CameraAnimator::lookAtTarget(glm::vec3 point) {
        lookMode = LookMode::AtTarget;
        target = point;
    }

    void CameraAnimator::lookAlongPath() {
        lookMode = LookMode::AlongPath;
    }

    void CameraAnimator::start() {
        t = 0.0f;
        active = true;
    }

    void CameraAnimator::stop() {
        active = false;
    }

    bool CameraAnimator::isActive() const {
        return active;
    }

    float CameraAnimator::getProgress() const {
        return t;
    }

    void CameraAnimator::update(float dt, Camera& camera) {
        if (!active) {
            return;
        }

        // t does not advance proportionally to distance on a Bezier curve.
        // |tangent| = world units moved per unit of t, so dividing by it gives
        // (approximately) a constant speed in world units per second.
        // The minimum avoids a division by ~0 if two control points coincide.
        const float tangentLength = glm::max(glm::length(path.getTangent(t)), 0.001f);
        t += speed * dt / tangentLength;

        if (t >= 1.0f) {
            t = 1.0f;
            active = false;
        }

        const glm::vec3 position = path.getPoint(t);
        camera.setPosition(position);

        if (lookMode == LookMode::AtTarget) {
            camera.lookAt(target);
        } else {
            const glm::vec3 tangent = path.getTangent(t);
            if (glm::length(tangent) > 1e-4f) {
                camera.lookAt(position + glm::normalize(tangent));
            }
        }
    }
}

#include "CameraAnimator.hpp"

#include <cmath>

namespace gps {

    // how fast the view turns toward a new look target (bigger = snappier)
    constexpr float LOOK_EASE = 2.5f;

    void CameraAnimator::setPath(const BezierCurve& curve) {
        setShots({Shot{curve, shots.front().look, shots.front().target}});
    }

    void CameraAnimator::setShots(const std::vector<Shot>& newShots) {
        if (newShots.empty()) {
            return;
        }
        shots = newShots;
        current = 0;
        t = 0.0f;
    }

    const BezierCurve& CameraAnimator::getPath() const {
        return shots[current].curve;
    }

    std::vector<glm::vec3> CameraAnimator::getControlPoints() const {
        std::vector<glm::vec3> points;
        for (const Shot& shot : shots) {
            for (const glm::vec3& p : shot.curve.getControlPoints()) {
                points.push_back(p);
            }
        }
        return points;
    }

    std::vector<glm::vec3> CameraAnimator::sample(int perShot) const {
        std::vector<glm::vec3> points;
        for (const Shot& shot : shots) {
            for (const glm::vec3& p : shot.curve.sample(perShot)) {
                points.push_back(p);
            }
        }
        return points;
    }

    void CameraAnimator::setSpeed(float unitsPerSecond) {
        speed = unitsPerSecond;
    }

    void CameraAnimator::lookAtTarget(glm::vec3 point) {
        for (Shot& shot : shots) {
            shot.look = LookMode::AtTarget;
            shot.target = point;
        }
    }

    void CameraAnimator::lookAlongPath() {
        for (Shot& shot : shots) {
            shot.look = LookMode::AlongPath;
        }
    }

    void CameraAnimator::start() {
        current = 0;
        t = 0.0f;
        active = true;
        // first frame: look straight at the wanted direction, no easing in from the old view
        lookDirection = wantedDirection(shots[0], shots[0].curve.getPoint(0.0f));
    }

    void CameraAnimator::stop() {
        active = false;
    }

    bool CameraAnimator::isActive() const {
        return active;
    }

    float CameraAnimator::getProgress() const {
        return (static_cast<float>(current) + t) / static_cast<float>(shots.size());
    }

    size_t CameraAnimator::getCurrentShot() const {
        return current;
    }

    glm::vec3 CameraAnimator::wantedDirection(const Shot& shot, glm::vec3 position) const {
        glm::vec3 direction = shot.look == LookMode::AtTarget
                                  ? shot.target - position
                                  : shot.curve.getTangent(t);
        if (glm::length(direction) < 1e-4f) {
            return lookDirection;   // no clear direction (on the target, or a still point): keep the old one
        }
        return glm::normalize(direction);
    }

    void CameraAnimator::update(float dt, Camera& camera) {
        if (!active) {
            return;
        }

        // t does not advance proportionally to distance on a Bezier curve.
        // |tangent| = world units moved per unit of t, so dividing by it gives
        // (approximately) a constant speed in world units per second.
        // The minimum avoids a division by ~0 if two control points coincide.
        const float tangentLength = glm::max(glm::length(shots[current].curve.getTangent(t)), 0.001f);
        t += speed * dt / tangentLength;

        // past the end of this shot: continue on the next one, or stop after the last
        if (t >= 1.0f) {
            if (current + 1 < shots.size()) {
                current++;
                t = 0.0f;
            } else {
                t = 1.0f;
                active = false;
            }
        }

        const Shot& shot = shots[current];
        const glm::vec3 position = shot.curve.getPoint(t);
        camera.setPosition(position);

        // Ease the view toward the wanted direction instead of snapping to it, so a
        // change of look target between two shots becomes a smooth pan.
        // 1 - e^(-k*dt) is the same amount of easing per second at any frame rate.
        const float blend = 1.0f - std::exp(-LOOK_EASE * dt);
        lookDirection = glm::normalize(glm::mix(lookDirection, wantedDirection(shot, position), blend));
        camera.lookAt(position + lookDirection);
    }
}

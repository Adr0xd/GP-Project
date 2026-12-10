#ifndef CameraAnimator_hpp
#define CameraAnimator_hpp

#include "BezierCurve.hpp"
#include "engine/Camera.hpp"

#include <vector>

namespace gps {

    // where the camera looks on the path
    enum class LookMode {
        AtTarget,    // one fixed point
        AlongPath    // where its going
    };

    // one piece of the tour, curve + where to look
    struct Shot {
        BezierCurve curve;
        LookMode look = LookMode::AlongPath;
        glm::vec3 target = glm::vec3(0.0f);   // only for AtTarget
    };

    // moves the camera along the shots at constant speed
    class CameraAnimator {

    public:
        // one curve (old code)
        void setPath(const BezierCurve& curve);
        // whole tour
        void setShots(const std::vector<Shot>& shots);

        const BezierCurve& getPath() const;           // curve flown now
        std::vector<glm::vec3> getControlPoints() const;   // all control points for debug
        std::vector<glm::vec3> sample(int perShot) const;  // points on the whole tour

        // units per second
        void setSpeed(float unitsPerSecond);

        void lookAtTarget(glm::vec3 target);   // all shots look at this point
        void lookAlongPath();                  // all shots look where they go

        void start();        // start from the beginning
        void stop();
        bool isActive() const;
        float getProgress() const;   // 0..1 for the whole tour
        size_t getCurrentShot() const;

        // every frame, nothing if not active
        void update(float dt, Camera& camera);

    private:
        glm::vec3 wantedDirection(const Shot& shot, glm::vec3 position) const;

        std::vector<Shot> shots{Shot{}};
        size_t current = 0;     // current shot
        float t = 0.0f;         // t inside the shot
        float speed = 5.0f;
        bool active = false;

        glm::vec3 lookDirection = glm::vec3(0.0f, 0.0f, -1.0f);   // eased to the wanted direction
    };
}

#endif /* CameraAnimator_hpp */

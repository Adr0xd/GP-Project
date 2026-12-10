#ifndef CameraAnimator_hpp
#define CameraAnimator_hpp

#include "BezierCurve.hpp"
#include "engine/Camera.hpp"

#include <vector>

namespace gps {

    // where the camera looks while it flies along the path
    enum class LookMode {
        AtTarget,    // always at one fixed point (showcase shot)
        AlongPath    // in the direction of travel (riding on the path)
    };

    // One piece of a camera tour: a curve and where to look while flying it.
    struct Shot {
        BezierCurve curve;
        LookMode look = LookMode::AlongPath;
        glm::vec3 target = glm::vec3(0.0f);   // used when look == AtTarget
    };

    // Moves a Camera along a chain of Bezier curves ("shots") at a constant speed.
    // Shot k runs while the progress is in [k, k + 1).
    class CameraAnimator {

    public:
        // a single curve: kept so older code still works
        void setPath(const BezierCurve& curve);
        // a whole tour, played in order
        void setShots(const std::vector<Shot>& shots);

        const BezierCurve& getPath() const;           // the curve being flown right now
        std::vector<glm::vec3> getControlPoints() const;   // of every shot, for debug drawing
        std::vector<glm::vec3> sample(int perShot) const;  // points along the whole tour

        // world units per second
        void setSpeed(float unitsPerSecond);

        void lookAtTarget(glm::vec3 target);   // every shot looks at this point
        void lookAlongPath();                  // every shot looks where it is going

        void start();        // restart from the beginning of the tour
        void stop();
        bool isActive() const;
        float getProgress() const;   // 0..1 over the whole tour
        size_t getCurrentShot() const;

        // call once per frame; does nothing when not active
        void update(float dt, Camera& camera);

    private:
        glm::vec3 wantedDirection(const Shot& shot, glm::vec3 position) const;

        std::vector<Shot> shots{Shot{}};
        size_t current = 0;     // index of the shot being flown
        float t = 0.0f;         // position inside that shot, 0..1
        float speed = 5.0f;
        bool active = false;

        glm::vec3 lookDirection = glm::vec3(0.0f, 0.0f, -1.0f);   // eased toward the wanted direction
    };
}

#endif /* CameraAnimator_hpp */

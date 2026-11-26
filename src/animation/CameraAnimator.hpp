#ifndef CameraAnimator_hpp
#define CameraAnimator_hpp

#include "BezierCurve.hpp"
#include "engine/Camera.hpp"

namespace gps {

    // where the camera looks while it flies along the path
    enum class LookMode {
        AtTarget,    // always at one fixed point (showcase shot)
        AlongPath    // in the direction of travel (riding on the path)
    };

    // Moves a Camera along a BezierCurve at a constant speed.
    class CameraAnimator {

    public:
        void setPath(const BezierCurve& curve);
        const BezierCurve& getPath() const;

        // world units per second
        void setSpeed(float unitsPerSecond);

        void lookAtTarget(glm::vec3 target);   // switches to LookMode::AtTarget
        void lookAlongPath();                  // switches to LookMode::AlongPath

        void start();        // restart from the beginning of the path
        void stop();
        bool isActive() const;
        float getProgress() const;   // current t, 0..1

        // call once per frame; does nothing when not active
        void update(float dt, Camera& camera);

    private:
        BezierCurve path;
        float t = 0.0f;
        float speed = 5.0f;
        bool active = false;

        LookMode lookMode = LookMode::AtTarget;
        glm::vec3 target = glm::vec3(0.0f);
    };
}

#endif /* CameraAnimator_hpp */

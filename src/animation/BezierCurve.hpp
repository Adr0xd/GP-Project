#ifndef BezierCurve_hpp
#define BezierCurve_hpp

#include <glm/glm.hpp>

#include <array>
#include <vector>

namespace gps {

    // cubic bezier with 4 control points
    // goes through P0 and P3, P1 and P2 only pull it
    class BezierCurve {

    public:
        BezierCurve();
        BezierCurve(glm::vec3 p0, glm::vec3 p1, glm::vec3 p2, glm::vec3 p3);

        void setControlPoints(glm::vec3 p0, glm::vec3 p1, glm::vec3 p2, glm::vec3 p3);
        std::vector<glm::vec3> getControlPoints() const;

        // point on the curve, t from 0 to 1
        glm::vec3 getPoint(float t) const;

        // derivative, direction of the curve
        // and how fast it moves with t
        glm::vec3 getTangent(float t) const;

        // segments + 1 points, for drawing
        std::vector<glm::vec3> sample(int segments) const;

        // next curve in a chain, smooth join with previous
        // P0 = previous P3 (no gap)
        // P1 = 2 * previous P3 - previous P2 (no corner)
        // only P2 and P3 are free
        static BezierCurve continueFrom(const BezierCurve& previous, glm::vec3 p2, glm::vec3 p3);

    private:
        std::array<glm::vec3, 4> points;
    };
}

#endif /* BezierCurve_hpp */

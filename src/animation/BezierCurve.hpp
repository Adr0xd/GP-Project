#ifndef BezierCurve_hpp
#define BezierCurve_hpp

#include <glm/glm.hpp>

#include <array>
#include <vector>

namespace gps {

    // Cubic Bezier curve defined by 4 control points.
    // The curve passes through P0 (t = 0) and P3 (t = 1).
    // P1 and P2 only pull the curve toward them; it does not go through them.
    class BezierCurve {

    public:
        BezierCurve();
        BezierCurve(glm::vec3 p0, glm::vec3 p1, glm::vec3 p2, glm::vec3 p3);

        void setControlPoints(glm::vec3 p0, glm::vec3 p1, glm::vec3 p2, glm::vec3 p3);
        std::vector<glm::vec3> getControlPoints() const;

        // position on the curve, t in [0, 1]
        glm::vec3 getPoint(float t) const;

        // derivative of getPoint(): its direction is where the curve is heading,
        // its length is how fast the point moves when t increases
        glm::vec3 getTangent(float t) const;

        // (segments + 1) evenly spaced points in t, e.g. for drawing the curve
        std::vector<glm::vec3> sample(int segments) const;

        // The next curve of a chain, joined smoothly to `previous`:
        //   P0 = previous P3                 -> no gap (the curves touch)
        //   P1 = 2 * previous P3 - previous P2 -> no corner (same direction and speed at the join)
        // Only P2 and P3 are free; P1 is the mirror of the previous P2 through the join point.
        static BezierCurve continueFrom(const BezierCurve& previous, glm::vec3 p2, glm::vec3 p3);

    private:
        std::array<glm::vec3, 4> points;
    };
}

#endif /* BezierCurve_hpp */

#include "BezierCurve.hpp"

namespace gps {

    BezierCurve::BezierCurve()
        : points{glm::vec3(0.0f), glm::vec3(0.0f), glm::vec3(0.0f), glm::vec3(0.0f)} {}

    BezierCurve::BezierCurve(glm::vec3 p0, glm::vec3 p1, glm::vec3 p2, glm::vec3 p3)
        : points{p0, p1, p2, p3} {}

    void BezierCurve::setControlPoints(glm::vec3 p0, glm::vec3 p1, glm::vec3 p2, glm::vec3 p3) {
        points = {p0, p1, p2, p3};
    }

    std::vector<glm::vec3> BezierCurve::getControlPoints() const {
        return std::vector<glm::vec3>(points.begin(), points.end());
    }

    glm::vec3 BezierCurve::getPoint(float t) const {
        t = glm::clamp(t, 0.0f, 1.0f);
        const float u = 1.0f - t;

        // Bernstein polynomials of degree 3
        return points[0] * (u * u * u)
             + points[1] * (3.0f * t * u * u)
             + points[2] * (3.0f * t * t * u)
             + points[3] * (t * t * t);
    }

    glm::vec3 BezierCurve::getTangent(float t) const {
        t = glm::clamp(t, 0.0f, 1.0f);
        const float u = 1.0f - t;

        return (points[1] - points[0]) * (3.0f * u * u)
             + (points[2] - points[1]) * (6.0f * u * t)
             + (points[3] - points[2]) * (3.0f * t * t);
    }

    std::vector<glm::vec3> BezierCurve::sample(int segments) const {
        std::vector<glm::vec3> result;
        if (segments < 1) {
            return result;
        }
        result.reserve(segments + 1);
        for (int i = 0; i <= segments; i++) {
            result.push_back(getPoint(static_cast<float>(i) / static_cast<float>(segments)));
        }
        return result;
    }

    BezierCurve BezierCurve::continueFrom(const BezierCurve& previous, glm::vec3 p2, glm::vec3 p3) {
        const glm::vec3 joint = previous.points[3];
        const glm::vec3 mirrored = 2.0f * joint - previous.points[2];
        return BezierCurve(joint, mirrored, p2, p3);
    }
}

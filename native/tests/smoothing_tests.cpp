#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <stdexcept>

#include "beyond_the_stars/motion/trajectory/smoothing_settings.h"
#include "beyond_the_stars/navigation/foundation/navigation_domain.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"

namespace {
using namespace beyond_the_stars;
void check(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
class Space final : public TrajectoryConstraint {
public:
    Aabb bounds{{-10000, -10000, -10000}, {10000, 10000, 10000}};
    TrajectoryConstraintStamp stamp() const override {
        return {navigation_domains::volume, 1, 1};
    }
    bool contains(Vec3 point) const override {
        return point.finite() && bounds.contains(point);
    }
    bool permitsSegment(Vec3 a, Vec3 b, float radius) const override {
        const Vec3 inset{radius, radius, radius};
        return a.finite() && b.finite() && radius >= 0
               && Aabb{bounds.min + inset, bounds.max - inset}.contains(a)
               && Aabb{bounds.min + inset, bounds.max - inset}.contains(b);
    }
};
void nonuniformKnots() {
    Space space;
    for (float scale : {.1F, 1.F, 10.F}) {
        for (bool reverse : {false, true}) {
            Path path;
            for (float x : {0.F, 100.F, 101.F})
                path.points.push_back({Vec3{x * scale, 0, 0}});
            if (reverse)
                std::reverse(path.points.begin(), path.points.end());
            auto fitted = NavigationTrajectory::build(path, space);
            check(static_cast<bool>(fitted), "nonuniform collinear fit rejected");
            float previous = fitted.trajectory->sampleNormalized(0)->position.x;
            for (int sample = 1; sample <= 2048; ++sample) {
                const float x =
                    fitted.trajectory->sampleNormalized(static_cast<float>(sample) / 2048)
                        ->position.x;
                check(x >= 0 && x <= 101 * scale && (reverse ? x <= previous : x >= previous),
                      "nonuniform tangents invented an overshoot or a backward loop");
                previous = x;
            }
        }
    }
}
float bending(const NavigationTrajectory& curve) {
    float result = 0;
    for (int i = 0; i <= 1024; ++i) {
        const auto sample = curve.sampleNormalized(static_cast<float>(i) / 1024);
        check(sample && sample->valid(), "invalid native curve sample");
        result += sample->curvature * sample->curvature * curve.length() / 1024;
    }
    return result;
}
} // namespace
int main() {
    try {
        nonuniformKnots();
        Space space;
        for (float scale : {.1F, 1.F, 100.F}) {
            for (bool reverse : {false, true}) {
                Path path;
                for (Vec3 point : {Vec3{0, 0, 0}, {3, 3, 1}, {6, -3, 2}, {9, 0, 3}})
                    path.points.push_back({point * scale + Vec3{10, -20, 30}});
                if (reverse)
                    std::reverse(path.points.begin(), path.points.end());
                NavigationTrajectorySettings fitting;
                fitting.maximumChordLength *= scale;
                fitting.maximumCurveDeviation *= scale;
                const auto rounded = NavigationTrajectory::build(path, space, fitting);
                SmoothingSettings smoothing;
                smoothing.mode = SmoothingMode::comfort;
                smoothing.maximumKnotOffset = 1.5F * scale;
                smoothing.preferredClearance = 0;
                smoothing.curvatureWeight = 8;
                const auto comfort = NavigationTrajectory::build(path, space, fitting, smoothing);
                check(rounded && comfort, "rounded/comfort fit failed in free 3D space");
                check(bending(*comfort.trajectory) < bending(*rounded.trajectory),
                      "comfort did not reduce bending energy");
                check(comfort.trajectory->sourcePath().points.size() == path.points.size(),
                      "source route was rewritten");
                check(distance(comfort.trajectory->sampleNormalized(0)->position,
                               path.points.front().position)
                              < 1.e-5F * scale
                          && distance(comfort.trajectory->sampleNormalized(1)->position,
                                      path.points.back().position)
                                 < 1.e-5F * scale,
                      "comfort moved an endpoint");
                smoothing.iterations = 65;
                check(!NavigationTrajectory::build(path, space, fitting, smoothing),
                      "unbounded optimization accepted");
                smoothing.iterations = 8;
                fitting.maximumSamples = 2;
                check(!NavigationTrajectory::build(path, space, fitting, smoothing),
                      "sample budget ignored");
            }
        }
        std::cout
            << "Smoothing: 3D, both directions, three scales, endpoints and work budgets passed\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return EXIT_FAILURE;
    }
}

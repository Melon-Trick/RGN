#include <beyond_the_stars/motion/following/steering_visibility.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <array>
#include <cstddef>
#include <exception>
#include <iostream>
#include <optional>
#include <stdexcept>

using namespace beyond_the_stars;
namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
// Convex half-space: endpoint inclusion certifies the complete swept segment.
class HalfSpace final : public TrajectoryConstraint {
public:
    Vec3 normal;
    float limit{};
    mutable std::size_t checks{};
    TrajectoryConstraintStamp stamp() const override {
        return {};
    }
    bool contains(Vec3 p) const override {
        return p.finite() && dot(p, normal) <= limit;
    }
    bool permitsSegment(Vec3 a, Vec3 b, float radius) const override {
        ++checks;
        return contains(a + normal * radius) && contains(b + normal * radius);
    }
};
struct Sample {
    Vec3 position;
    float arc;
};
void checkOriginFallback() {
    for (const auto axis : std::array{Vec3{1, 0, 0}, Vec3{0, 1, 0}, Vec3{0, 0, 1}})
        for (const float sign : {-1.F, 1.F})
            for (const float scale : {.01F, 1.F, 100.F})
                for (const std::size_t budget : {0U, 1U, 8U, 32U}) {
                    HalfSpace constraint;
                    constraint.normal = axis * sign;
                    const auto origin = constraint.normal * (4 * scale);
                    const float radius = scale / 2;
                    constraint.limit = dot(origin + constraint.normal * radius, constraint.normal);
                    const auto position = origin - constraint.normal * scale;
                    const auto sample = [&](float arc) -> std::optional<Sample> {
                        // Every forward sample lies beyond the support; the exact origin is safe.
                        return Sample{origin + constraint.normal * (arc - 7 * scale), arc};
                    };
                    const auto found = motion_detail::visibleSteeringTarget(
                        &constraint, position, radius, 7 * scale, 9 * scale, budget, sample);
                    require(constraint.checks <= budget + 1, "visibility work stays bounded");
                    if (budget == 0) {
                        require(!found, "zero refinement budget does not authorize another query");
                    } else {
                        require(found
                                    && constraint.permitsSegment(position, found->position, radius),
                                "return an accessible route connector instead of false refusal");
                    }
                    constraint.limit = dot(position, constraint.normal) - radius;
                    constraint.checks = 0;
                    require(
                        !motion_detail::visibleSteeringTarget(
                            &constraint, position, radius, 7 * scale, 9 * scale, budget, sample),
                        "a blocked origin must never become an uncertified fallback");
                    require(constraint.checks <= budget + 1, "refusal stays bounded too");
                }
}
} // namespace
int main() {
    try {
        checkOriginFallback();
        std::cout << "Steering visibility contracts passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

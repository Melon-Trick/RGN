#include <rgn/motion/following/steering_visibility.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <array>
#include <cstddef>
#include <exception>
#include <iostream>
#include <optional>
#include <stdexcept>

using namespace rgn;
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
void checkBudgetedRejoin() {
    for (const auto axis : std::array{Vec3{1, 0, 0}, Vec3{0, 1, 0}, Vec3{0, 0, 1}})
        for (const float sign : {-1.F, 1.F})
            for (const float scale : {.01F, 1.F, 100.F})
                for (const std::size_t budget : {0U, 1U, 2U, 8U, 32U}) {
                    HalfSpace constraint;
                    constraint.normal = axis * sign;
                    const auto blocked = [&](float arc) -> std::optional<Sample> {
                        return Sample{constraint.normal * ((1 + arc) * scale), arc};
                    };
                    const std::optional<Sample> rejoin = Sample{-constraint.normal * scale, -1};
                    const auto found = motion_detail::visibleSteeringTarget(
                        &constraint, {}, 0, 0, 2, budget, blocked, rejoin);
                    require(bool(found) == (budget > 0),
                            "an explicit route origin replaces only the already permitted origin "
                            "probe");
                    require(!found || found->position == rejoin->position,
                            "only the certified consumed connector is returned");
                    require(constraint.checks <= budget + 1, "rejoin adds no visibility queries");
                    constraint.checks = 0;
                    const auto accessible = [&](float arc) -> std::optional<Sample> {
                        return Sample{-constraint.normal * ((1 + arc) * scale), arc};
                    };
                    const auto original = motion_detail::visibleSteeringTarget(
                        &constraint, {}, 0, 0, 2, budget, accessible, rejoin);
                    require(original && original->arc == 2,
                            "an accessible forward sample precedes the route origin");
                    require(constraint.checks <= budget + 1, "origin preference stays bounded");
                    constraint.checks = 0;
                    const std::optional<Sample> refused = Sample{constraint.normal * scale, -1};
                    require(!motion_detail::visibleSteeringTarget(
                                &constraint, {}, 0, 0, 2, budget, blocked, refused),
                            "an inaccessible rejoin is never published");
                    require(constraint.checks <= budget + 1, "refused rejoin stays bounded");
                }
}
} // namespace
int main() {
    try {
        checkOriginFallback();
        checkBudgetedRejoin();
        std::cout << "Steering visibility contracts passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

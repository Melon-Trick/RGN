#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <cstddef>
#include <exception>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <vector>

#include <bts_editor/actors/behavior/behavior.h>

#include "assertions.h"

namespace {
using namespace bts_editor;
using beyond_the_stars::Vec3;
using editor_tests::require;

void destinations() {
    const Vec3 start{1, 2, 3}, goal{4, 5, 6}, a{7, 8, 9}, b{10, 11, 12};
    Behavior behavior;
    for (const auto kind : {BehaviorKind::once,
                            BehaviorKind::pingPong,
                            BehaviorKind::patrol,
                            BehaviorKind::loop,
                            BehaviorKind::circle,
                            BehaviorKind::idle}) {
        behavior.kind = kind;
        require(behavior.valid(), "registered behavior is valid");
        const auto points = behaviorTargets(behavior, start, goal);
        require((kind == BehaviorKind::idle) == points.empty(), "idle alone has no target");
        require(behavior.repeats() == (kind != BehaviorKind::once && kind != BehaviorKind::idle),
                "repeat semantics changed");
    }
    behavior.kind = BehaviorKind::once;
    require(behaviorTargets(behavior, start, goal) == std::vector<Vec3>{goal}, "single target");
    behavior.kind = BehaviorKind::pingPong;
    require(behaviorTargets(behavior, start, goal) == std::vector<Vec3>{goal, start}, "round trip");
    for (const auto kind : {BehaviorKind::loop, BehaviorKind::patrol}) {
        behavior.kind = kind;
        behavior.points.clear();
        require(behaviorTargets(behavior, start, goal) == std::vector<Vec3>{goal, start},
                "empty waypoint fallback");
        behavior.points = {a};
        require(behaviorTargets(behavior, start, goal) == std::vector<Vec3>{a, start},
                "single waypoint must not be duplicated");
        behavior.points = {a, b, goal};
        const auto expected = kind == BehaviorKind::loop
                                  ? std::vector<Vec3>{a, b, goal, start}
                                  : std::vector<Vec3>{a, b, goal, b, a, start};
        const auto original = behavior.points;
        require(behaviorTargets(behavior, start, goal) == expected, "waypoint order");
        require(behavior.points == original, "generator mutated borrowed input");
        behavior.cycles = 42;
        behavior.pauseSeconds = 3;
        require(behaviorTargets(behavior, start, goal) == expected, "scheduling changed geometry");
    }
    behavior.kind = BehaviorKind::circle;
    behavior.center = {7, -9, 3};
    behavior.radius = 2;
    behavior.samples = 4;
    for (const bool clockwise : {false, true}) {
        behavior.clockwise = clockwise;
        const float direction = clockwise ? -1.F : 1.F;
        const std::vector<Vec3> expected{
            {7, -9 + 2 * direction, 3}, {5, -9, 3}, {7, -9 - 2 * direction, 3}, {9, -9, 3}};
        const auto actual = behaviorTargets(behavior, start, goal);
        require(actual.size() == expected.size(), "circle resolution");
        for (std::size_t index = 0; index < actual.size(); ++index)
            require((actual[index] - expected[index]).length() < 2.e-6F,
                    "circle winding, center or plane changed");
    }
}
void admission() {
    const auto rejected = [](const Behavior& behavior, Vec3 start = {}, Vec3 goal = {}) {
        try {
            (void)behaviorTargets(behavior, start, goal);
        } catch (const std::runtime_error&) {
            return true;
        }
        return false;
    };
    Behavior behavior;
    for (const int invalid : {-1, static_cast<int>(BehaviorKind::count), 9999}) {
        behavior.kind = static_cast<BehaviorKind>(invalid);
        require(rejected(behavior), "unknown generator identity accepted");
    }
    behavior = {};
    const Vec3 invalid{std::numeric_limits<float>::quiet_NaN(), 0, 0};
    require(rejected(behavior, invalid, {}), "nonfinite start accepted");
    require(rejected(behavior, {}, invalid), "nonfinite goal accepted");
    behavior.points = {invalid};
    require(rejected(behavior), "nonfinite waypoint accepted");
    behavior = {};
    behavior.points.resize(257);
    require(rejected(behavior), "waypoint bound accepted");
    behavior = {};
    behavior.kind = BehaviorKind::circle;
    behavior.samples = 129;
    require(rejected(behavior), "circle resolution bound accepted");
}
} // namespace
int main() {
    try {
        destinations();
        admission();
        std::cout << "Six behavior generators: destinations, scheduling independence and admission "
                     "passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

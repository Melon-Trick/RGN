#include <rgn/motion/avoidance/intents/intent_forecast_collision.h>
#include <rgn/motion/avoidance/intents/motion_intent_cache.h>
#include <rgn/motion/avoidance/physical_avoidance_intents.h>
#include <rgn/motion/avoidance/reciprocal/reciprocal_simulator.h>
#include <rgn/motion/constraints/axial_body_projection.h>
#include <rgn/navigation/foundation/navigation_shape.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <atomic>
#include <cstdint>
#include <cstddef>
#include <exception>
#include <iostream>
#include <memory>
#include <memory_resource>
#include <stdexcept>

using namespace rgn;
using namespace rgn::avoidance_detail;
namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
Vec3 permute(Vec3 point, std::uint8_t axis) {
    if (axis == 0)
        return {point.z, point.x, point.y};
    if (axis == 1)
        return {point.x, point.z, point.y};
    return point;
}
struct Pair {
    std::pmr::monotonic_buffer_resource resource;
    IntentForecast a{&resource}, b{&resource};
    Pair() {
        a.id = 1;
        b.id = 2;
        a.observation.radius = b.observation.radius = .6F;
        a.observation.axialProjection = b.observation.axialProjection =
            motion_detail::AxialBodyProjection{2, .3F};
        a.points = {{{0, 0, 0}, 0}, {{1, 0, 0}, 1}};
        b.points = {{{0, .8F, 0}, 0}, {{1, .8F, 0}, 1}};
    }
    bool certify(AvoidanceIntentResult& result, const AvoidanceIntentSettings& settings = {}) const {
        return certifyIntentPair(a, b, .1F, settings, result);
    }
};
void unsafeIntervals() {
    for (const bool reverse : {false, true}) {
        Pair pair;
        pair.a.points = {{{-1, 0, 0}, 0}, {{1, 0, 0}, 1}};
        pair.b.points = {{{1, 0, 0}, 0}, {{-1, 0, 0}, 1}};
        AvoidanceIntentResult result;
        require(
            !(reverse ? certifyIntentPair(pair.b, pair.a, .1F, {}, result) : pair.certify(result)),
            "safe endpoints cannot hide crossing chords");
        require(result.status == AvoidanceIntentStatus::conflict,
                "crossing forecasts keep an explicit conflict");
    }
    Pair terminal;
    terminal.a.points = {{{0, 0, 0}, 0}, {{0, 0, 0}, .25}};
    terminal.b.points = {{{2, 0, 0}, 0}, {{0, 0, 0}, 1}};
    AvoidanceIntentResult result;
    require(!terminal.certify(result) && result.status == AvoidanceIntentStatus::conflict,
            "early terminal rest remains occupied through the longer forecast");
    Pair contact;
    contact.b.points = {{{0, .6F, 0}, 0}, {{1, .6F, 0}, 1}};
    result = {};
    require(!contact.certify(result), "touching projected discs are not separated");
}
void conservativeFallbacks() {
    Pair pair;
    pair.b.observation.axialProjection.reset();
    AvoidanceIntentResult result;
    require(!pair.certify(result), "unknown partner keeps its full sphere disc");
    pair.b.points = {{{0, 1.F, 0}, 0}, {{1, 1.F, 0}, 1}};
    result = {};
    require(pair.certify(result), "one capsule and an enclosing sphere may prove separation");
    pair.a.observation.axialProjection.reset();
    result = {};
    require(!pair.certify(result) && result.pairChecks == 1,
            "without a shape envelope the old sphere refusal and work remain");
    Pair rounding;
    for (auto* actor : {&rounding.a, &rounding.b})
        for (auto& point : actor->points)
            point.position.x += 100000.F;
    result = {};
    require(!rounding.certify(result),
            "projection must retain the original world rounding reserve");
    Pair knots;
    knots.b.points.insert(knots.b.points.begin() + 1, {{.25F, .8F, 0}, .25});
    result = {};
    require(knots.certify(result), "different knot clocks preserve continuous separation");
    Pair different;
    different.b.observation.axialProjection = motion_detail::AxialBodyProjection{1, .3F};
    different.a.points = {{{0, 0, 0}, 0}, {{0, 0, 0}, 1}};
    different.b.points = {{{1, 0, 0}, 0}, {{1, 0, 0}, 1}};
    result = {};
    require(different.certify(result), "different axes use the other body's enclosing sphere");
}
void budgetsAndCancellation() {
    Pair pair;
    for (std::size_t maximum = 0; maximum <= 4; ++maximum) {
        AvoidanceIntentSettings settings;
        settings.checks(maximum);
        AvoidanceIntentResult result;
        require(pair.certify(result, settings) == (maximum == 4),
                "each sphere/projection call consumes one unit including terminal rest");
        require(result.pairChecks == maximum, "pair accounting never exceeds the caller quota");
        if (maximum != 4)
            require(result.status == AvoidanceIntentStatus::budgetExhausted
                        && result.forecastStatus == PathStatus::budgetExceeded,
                    "projection cannot hide budget exhaustion as a collision or success");
    }
    AvoidanceIntentSettings settings;
    settings.execution.cancellationFlag = std::make_shared<const std::atomic_bool>(true);
    AvoidanceIntentResult result;
    require(!pair.certify(result, settings) && result.pairChecks == 0
                && result.status == AvoidanceIntentStatus::interrupted,
            "cancellation precedes geometric work");
    result = {};
    require(
        !certifyProjectedIntentSeparation({pair.a.points[0], pair.a.points[1], pair.a.observation},
                                          {pair.b.points[0], pair.b.points[1], pair.b.observation},
                                          0,
                                          settings,
                                          result)
                .has_value()
            && result.status == AvoidanceIntentStatus::interrupted,
        "the extra oracle boundary checks cancellation too");
}
void envelopeContracts() {
    using motion_detail::AxialBodyProjection;
    using motion_detail::exactCoordinateAxis;
    using motion_detail::preservesAxialProjection;
    for (std::uint8_t axis = 0; axis < 3; ++axis) {
        require(exactCoordinateAxis(permute({0, 0, 1}, axis)) == axis,
                "positive cardinal axes are recognized exactly");
        require(exactCoordinateAxis(permute({0, 0, -1}, axis)) == axis,
                "negative cardinal axes are recognized exactly");
    }
    require(!exactCoordinateAxis({.000001F, 0, 1}), "near-axis is not exact-axis capability");
    require(!exactCoordinateAxis({0, 0, 0}), "zero is not an axis");
    const AxialBodyProjection old{2, .3F};
    require(!preservesAxialProjection(old, {}, .6F),
            "a wider sphere cannot replace an old narrow capsule certificate");
    require(preservesAxialProjection(old, {}, .25F), "a small sphere preserves the disc");
    require(preservesAxialProjection(old, AxialBodyProjection{2, .2F}, .6F),
            "same-axis narrower capsule preserves the envelope");
    require(!preservesAxialProjection(old, AxialBodyProjection{1, .2F}, .6F),
            "rotated capsule cannot inherit an unrelated plane certificate");
    require(!AxialBodyProjection{3, .3F}.valid() && !AxialBodyProjection{2, -.1F}.valid(),
            "malformed envelopes are rejected");
}
void observedShapeCapabilities() {
    ReciprocalSimulator simulator(.1F, 10, 8, 2, .6F, 2);
    const auto id = simulator.addAgent({0, 0, 0});
    require(!simulator.axialProjection(id),
            "a newly observed sphere has no tighter plane envelope");
    const auto shape = [&](NavigationShapeType type, float radius, Vec3 up) {
        simulator.setAgentShape(id,
                                static_cast<int>(type),
                                radius,
                                .6F,
                                {.3F, .3F, .6F},
                                {1, 0, 0},
                                {up.x, up.y, up.z});
    };
    for (std::uint8_t axis = 0; axis < 3; ++axis)
        for (const float sign : {-1.F, 1.F}) {
            shape(NavigationShapeType::capsule, .3F, permute({0, 0, sign}, axis));
            require(simulator.axialProjection(id) == motion_detail::AxialBodyProjection{axis, .3F},
                    "metadata comes from the actual capsule radius and normalized world axis");
        }
    shape(NavigationShapeType::capsule, .6F, {0, 0, 1});
    require(!simulator.axialProjection(id), "sphere-equivalent capsules add no redundant work");
    shape(NavigationShapeType::orientedBox, .3F, {0, 0, 1});
    require(!simulator.axialProjection(id), "boxes cannot claim the capsule projection");
    shape(NavigationShapeType::capsule, .3F, {.001F, 0, 1});
    require(!simulator.axialProjection(id), "tilted capsules retain the sphere certificate");
    shape(NavigationShapeType::capsule, .3F, {0, 0, 1});
    simulator.setAgentRadius(id, .2F);
    require(!simulator.axialProjection(id), "radius mutation is observed without stale metadata");
}
void separatedCapsules() {
    std::size_t cases{};
    for (const float scale : {.25F, 1.F, 4.F})
        for (std::uint8_t axis = 0; axis < 3; ++axis)
            for (const bool reverse : {false, true})
                for (const bool bounds : {false, true}) {
                    std::pmr::monotonic_buffer_resource resource;
                    IntentForecast a(&resource), b(&resource);
                    a.id = 1;
                    b.id = 2;
                    a.observation.radius = b.observation.radius = .6F * scale;
                    a.observation.axialProjection = b.observation.axialProjection =
                        motion_detail::AxialBodyProjection{axis, .3F * scale};
                    a.points = {{permute({0, 0, 0}, axis), 0}, {permute({scale, 0, 0}, axis), 1}};
                    b.points = {{permute({0, .8F * scale, 0}, axis), 0},
                                {permute({scale, .8F * scale, 0}, axis), 1}};
                    if (bounds) {
                        sealIntentBounds(a);
                        sealIntentBounds(b);
                    }
                    AvoidanceIntentResult result;
                    const bool safe = reverse ? certifyIntentPair(b, a, .1F, {}, result)
                                              : certifyIntentPair(a, b, .1F, {}, result);
                    require(safe,
                            "nonoverlapping capsule projections must not be rejected as enclosing "
                            "spheres");
                    ++cases;
                }
    require(cases == 36, "complete geometry/scale/order/bounds matrix");
    std::cout << "projected_capsule_variants=" << cases << '\n';
}
} // namespace
int main() {
    try {
        separatedCapsules();
        unsafeIntervals();
        conservativeFallbacks();
        budgetsAndCancellation();
        envelopeContracts();
        observedShapeCapabilities();
        std::cout << "crossing_terminal_fallback_budget_cancellation_substitution=passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

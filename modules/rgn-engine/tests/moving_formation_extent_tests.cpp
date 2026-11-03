#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/control/formation/moving/layout_envelope.h>
#include <rgn/motion/control/formation/moving/layout_support.h>
#include <rgn/motion/control/formation/moving/work.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/motion/control/navigation_moving_formation.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/query_failure.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <exception>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <vector>

#include "rgn/navigation/foundation/navigation_transform.h"
#include "rgn/navigation/foundation/navigation_types.h"
#include "rgn/planning/coordination/navigation_formation.h"
#include "rgn/planning/core/navigation_pathing_types.h"
using namespace rgn;
namespace {
void require(bool condition, const char* reason) {
    if (!condition)
        throw std::runtime_error(reason);
}
class Window final : public TrajectoryConstraint {
public:
    NavigationTransform frame;
    float scale;
    bool blocked{};
    Window(NavigationTransform value, float size) : frame(value), scale(size) {}
    TrajectoryConstraintStamp stamp() const override {
        return {navigation_domains::volume, 1, 0};
    }
    bool contains(Vec3 p) const override {
        return permitsSegment(p, p, 0);
    }
    bool permitsSegment(Vec3 a, Vec3 b, float radius) const override {
        const auto inside = [&](Vec3 p) {
            const auto local = frame.inverseTransformPoint(p);
            return p.finite() && std::abs(local.x) + radius <= 1.2F * scale
                   && std::abs(local.y) + radius <= scale && std::abs(local.z) + radius <= scale;
        };
        return !blocked && inside(a) && inside(b);
    }
};
void supportedPlacement() {
    using namespace moving_formation_detail;
    for (const float scale : {.01F, 1.F, 100.F})
        for (const auto forward : {Vec3{2, 0, 0}, Vec3{-2, 0, 0}, Vec3{0, 2, 0}})
            for (const float sign : {1.F, -1.F}) {
                NavigationTransform frame{{}, forward, {0, 0, 1}};
                auto terrain = std::make_shared<Window>(frame, scale);
                std::vector<NavigationMovingFormationAgent> agents(3);
                for (auto& agent : agents) {
                    agent.terrain = terrain;
                    agent.clearanceRadius = .1F * scale;
                }
                NavigationMovingFormationSettings settings;
                settings.behavior(NavigationMovingFormationMode::adaptive);
                settings.formation.separation(scale).clearanceMargin = 0;
                QueryControl execution;
                Work work{settings, execution, agents, NavigationMovingFormationResult{}, {}};
                for (const auto& agent : agents)
                    work.stamps.push_back(agent.terrain->stamp());
                auto targets = work.storage<Vec3>();
                for (int i = 0; i < 3; ++i)
                    targets.push_back(frame.transformPoint({sign * float(i) * scale, 0, 0}));
                const auto original = targets;
                fitLayoutSupport(work, frame, .1F * scale, targets);
                require(targets != original, "outside footprint translated onto retained support");
                for (std::size_t i = 0; i < targets.size(); ++i) {
                    require(
                        terrain->permitsSegment(targets[i], targets[i], agents[i].clearanceRadius),
                        "every member has body clearance");
                    require(distance(targets[i] - targets[0], original[i] - original[0])
                                < scale * 1.e-5F,
                            "identities and relative placement preserved");
                }
                const auto accepted = targets;
                fitLayoutSupport(work, frame, .1F * scale, targets);
                require(targets == accepted, "supported layout unchanged");
                targets = original;
                settings.mode = NavigationMovingFormationMode::rigid;
                fitLayoutSupport(work, frame, .1F * scale, targets);
                require(targets == original, "rigid guide placement unchanged");
                settings.mode = NavigationMovingFormationMode::adaptive;
                terrain->blocked = true;
                bool refused{};
                try {
                    fitLayoutSupport(work, frame, .1F * scale, targets);
                } catch (const query_detail::QueryFailure& e) {
                    refused = e.status == PathStatus::noPath;
                }
                require(refused && targets == original,
                        "unfit layout refused without partial mutation");
                settings.maximumChecks = work.result.checks + 1;
                refused = false;
                try {
                    fitLayoutSupport(work, frame, .1F * scale, targets);
                } catch (const query_detail::QueryFailure& e) {
                    refused = e.status == PathStatus::budgetExceeded;
                }
                require(refused && targets == original,
                        "support search obeys common quota with rollback");
            }
}
void generatedBounds() {
    const std::array directions{Vec3{1, 0, 0},
                                Vec3{-1, 0, 0},
                                Vec3{0, 1, 0},
                                Vec3{0, -1, 0},
                                Vec3{0, 0, 1},
                                Vec3{0, 0, -1},
                                Vec3{1, 2, 3},
                                Vec3{-3, 2, -1},
                                Vec3{std::numeric_limits<float>::max(), 0, 0},
                                Vec3{std::numeric_limits<float>::denorm_min(), 0, 0}};
    const std::array orientations{NavigationTransform{},
                                  NavigationTransform{{}, {0, 1, 0}, {0, 0, 1}},
                                  NavigationTransform{{}, {0, 0, 1}, {0, 1, 0}},
                                  NavigationTransform{{}, {.5F, 0, 0}, {0, 0, 2}},
                                  NavigationTransform{{}, {0, 2, 0}, {0, 0, .5F}}};
    std::size_t checks{};
    for (const auto shape : {NavigationFormationShape::line,
                             NavigationFormationShape::column,
                             NavigationFormationShape::grid,
                             NavigationFormationShape::wedge,
                             NavigationFormationShape::circle})
        for (const auto count : {1U, 2U, 8U, 16U})
            for (const auto& frame : orientations) {
                const auto layout = generateFormationLayout(
                    count,
                    .2F,
                    frame,
                    NavigationFormationSettings{}.layout(shape).gridColumns(3).separation(.5F));
                require(layout.status == PathStatus::success, "actual generated layout");
                moving_formation_detail::LayoutEnvelope envelope;
                const auto local = generateFormationLayout(
                    count,
                    .2F,
                    {},
                    NavigationFormationSettings{}.layout(shape).gridColumns(3).separation(.5F));
                require(local.status == PathStatus::success, "local generated layout");
                for (const auto& slot : local.slots)
                    envelope.extend(slot.position);
                require(envelope.extent(frame, {}) == 0,
                        "stationary guide has no leading projection");
                for (const auto direction : directions) {
                    const double length =
                        std::hypot(double(direction.x), double(direction.y), double(direction.z));
                    const double bound = envelope.extent(frame, direction);
                    require(std::isfinite(bound) && bound >= 0,
                            "finite nonnegative extent for extreme finite directions");
                    for (const auto& slot : layout.slots) {
                        const auto offset = slot.position - frame.translation;
                        const double projection = (double(offset.x) * double(direction.x)
                                                   + double(offset.y) * double(direction.y)
                                                   + double(offset.z) * double(direction.z))
                                                  / length;
                        require(projection <= bound + 1e-6,
                                "all generated centres bounded along actual travel");
                        ++checks;
                    }
                }
            }
    moving_formation_detail::LayoutEnvelope column;
    column.extend({-3, 0, 0});
    require(column.extent({}, Vec3{-1, 0, 0}) == 3,
            "backward travel turns nominal tail into leading footprint");
    require(column.extent({}, Vec3{1, 0, 0}) == 0, "forward column retains existing anticipation");
    std::cout << "generated footprint projections=" << checks << '\n';
}
// Synthetic progress and mapped world motion share this suite. World support,
// derivatives and separation remain certified independently of scalar arrival.
float scalarEndpoint(moving_formation_detail::Work& work,
                     float length,
                     const NavigationAgentProfile& driver) {
    auto points = work.storage<NavigationTimedPoint>();
    const auto forecast = work.progress(length, driver, points);
    require(forecast.status == PathStatus::success && forecast.terminal.position.x == length
                && forecast.terminal.velocity == Vec3{} && forecast.terminal.acceleration == Vec3{}
                && points.size() >= 2 && points.back().seconds > points.front().seconds,
            "positive scalar length reaches its exact endpoint and rest without spatial slack");
    return forecast.terminal.position.x;
}
void progressQuota(moving_formation_detail::Work& work,
                   float length,
                   const NavigationAgentProfile& driver) {
    auto points = work.storage<NavigationTimedPoint>();
    bool refused{};
    try {
        static_cast<void>(work.progress(length, driver, points));
    } catch (const query_detail::QueryFailure& error) {
        refused = error.status == PathStatus::budgetExceeded;
    }
    require(refused && work.result.steps == 1,
            "progress exhaustion preserves its exact spent step and typed quota refusal");
}
void blockedLeg(moving_formation_detail::Work& work, Window& support, Vec3 origin) {
    std::array targets{origin};
    work.leg(targets);
    require(work.result.steps == 0 && work.result.tracks[0].points.size() == 1,
            "zero world displacement never creates a synthetic forecast");
    support.blocked = true;
    targets[0] += support.frame.forward * (.5F * support.scale);
    bool refused{};
    try {
        work.leg(targets);
    } catch (const query_detail::QueryFailure& error) {
        refused = error.status == PathStatus::noPath
                  && work.result.failure == NavigationMovingFormationFailure::terrain;
    }
    require(refused && work.result.steps == 0 && work.result.tracks[0].points.size() == 1,
            "world support refusal precedes scalar progress and publishes no track prefix");
}
float adjacentLeg(moving_formation_detail::Work& work, Vec3 origin, std::size_t variant) {
    std::array targets{origin};
    const auto axis = variant % 3;
    float& coordinate = axis == 0 ? targets[0].x : axis == 1 ? targets[0].y : targets[0].z;
    coordinate = std::nextafter(coordinate,
                                variant >= 3 ? -std::numeric_limits<float>::infinity()
                                             : std::numeric_limits<float>::infinity());
    work.leg(targets);
    require(work.result.tracks[0].points.back().position == targets[0] && work.result.steps > 0,
            "translated one-ULP world corrections keep their exact endpoint and finite time");
    return distance(targets[0], origin);
}
void progressCase(int category, std::size_t variant) {
    using namespace moving_formation_detail;
    const float scale = std::array{.5F, 1.F, 2.F}[variant % 3];
    NavigationTransform frame;
    frame.translation = {scale, -2 * scale, .25F * scale};
    if (variant >= 3)
        frame.forward = {0, 1, 0};
    auto support = std::make_shared<Window>(frame, 4 * scale);
    std::array<NavigationMovingFormationAgent, 1> agents;
    auto& member = agents[0];
    member.id = 1;
    member.profile.domains = {navigation_domains::volume};
    member.profile.radius = 0;
    member.profile.maximumSpeed = 2 * scale;
    member.profile.maximumAcceleration = member.profile.maximumDeceleration = 8 * scale;
    member.profile.maximumJerk = 64 * scale;
    member.observed.position = frame.translation;
    member.terrain = support;
    member.clearanceRadius = member.reservationRadius = 0;
    auto config = NavigationMovingFormationSettings{}.timing(
        NavigationMotionScheduleSettings{}.step(.125F).steps(category == 2 ? 1 : 128).hold(.25));
    QueryControl control;
    Work work{config, control, agents, NavigationMovingFormationResult{}, {}};
    work.stamps.push_back(support->stamp());
    work.result.tracks.push_back(
        {1, 0, work.storage<NavigationTimedPoint>(), support->stamp(), {}});
    work.result.tracks.back().points.push_back({member.observed.position, 0});
    float terminal{};
    if (category == 0)
        terminal =
            scalarEndpoint(work, std::ldexp(1.F, -25 + static_cast<int>(variant)), member.profile);
    else if (category == 1)
        terminal = scalarEndpoint(work, 2 * scale, member.profile);
    else if (category == 2)
        progressQuota(work, 8 * scale, member.profile);
    else if (category == 3)
        blockedLeg(work, *support, member.observed.position);
    else
        terminal = adjacentLeg(work, member.observed.position, variant);
    std::cout << "formation_progress category=" << category << " variant=" << variant
              << " steps=" << work.result.steps << " terminal=" << terminal
              << " refused=" << (category == 2 || category == 3) << '\n';
}
void progressContract() {
    for (int category = 0; category < 5; ++category)
        for (std::size_t variant = 0; variant < 6; ++variant)
            progressCase(category, variant);
}
} // namespace
int main() {
    try {
        generatedBounds();
        supportedPlacement();
        progressContract();
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

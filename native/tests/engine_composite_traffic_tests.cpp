#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/motion/actions/navigation_action_system.h>
#include <beyond_the_stars/motion/control/navigation_driven_motion.h>
#include <beyond_the_stars/planning/coordination/navigation_congestion.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <exception>
#include <iostream>
#include <memory>
#include <optional>
#include <stdexcept>

#include "beyond_the_stars/engine/navigation_engine_settings.h"
#include "beyond_the_stars/engine/navigation_engine_types.h"
#include "beyond_the_stars/motion/control/navigation_traffic_arbitration.h"
#include "beyond_the_stars/motion/models/navigation_motion_model.h"
#include "beyond_the_stars/motion/models/navigation_support_state.h"
#include "beyond_the_stars/navigation/foundation/navigation_action.h"
#include "beyond_the_stars/navigation/foundation/navigation_domain.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
using namespace beyond_the_stars;
namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
void replay(bool reverse, int mode) {
    NavigationEngine engine;
    const auto left =
        engine.volume(TriangleSoup{}, {{-10, -4, 0}, {4, 8, 4}}, [](auto& b) { b.voxelSize(.5F); });
    const auto right =
        engine.volume(TriangleSoup{}, {{6, -4, 0}, {20, 8, 4}}, [](auto& b) { b.voxelSize(.5F); });
    const auto action = NavAction::fromName("test.traffic-composite");
    require(
        engine.registerTraversalAction(action, NavigationActionRegistration::external(1, 10, true)),
        "register");
    for (float y : {1.F, 3.F})
        require(engine
                    .connect(left.region,
                             right.region,
                             [&](auto& b) {
                                 b.at({3, y, 2}, {7, y, 2})
                                     .action(action)
                                     .bidirectional(true)
                                     .traversalCost(y);
                             })
                    .has_value(),
                "link");
    const auto agent = engine.agent([&](auto& a) {
        a.flight().actions({action}).radius(.25F).height(.5F).speed(2).traffic([](auto& t) {
            t.automatic().interval(.03125).cooldown(20).gain(.1, .01).prediction(.03125F, 4096);
        });
    });
    auto traffic = std::make_shared<NavigationCongestion>(NavigationCongestionSettings{}
                                                              .appliesTo(CongestionScope::world)
                                                              .blend(1)
                                                              .hysteresis(0)
                                                              .penalty(100));
    require(traffic->advance({navigation_domains::volume, 91, 1}, 0)
                && engine.setCongestion(traffic),
            "traffic");
    NavigationDrivenForecast body;
    body.model = std::make_shared<GroundVehicleMotionModel>();
    body.settings.parking();
    body.observed.motion.state.transform.translation = {reverse ? 17.F : -7.F, 1, 2};
    body.observed.motion.state.transform.forward = {reverse ? -1.F : 1.F, 0, 0};
    body.observed.support = NavigationSupportState::supported;
    auto cancellation = std::make_shared<std::atomic_bool>(false);
    body.settings.actions([mode, cancellation](
                              const NavigationPendingAction& pending,
                              const NavigationDrivenState& old,
                              float dt) -> std::optional<NavigationDrivenActionPrediction> {
        if (mode == 2 && pending.takeoff.y == 3)
            return {};
        if (mode == 4 && pending.takeoff.y == 3)
            cancellation->store(true);
        auto next = old;
        const auto direction = (pending.landing - pending.takeoff).normalized(0);
        const float t = std::min(2.5F, pending.execution.elapsedSeconds + dt);
        const bool landed = t == 2.5F;
        const float speed = t < .5F ? 4 * t : t < 2 ? 2 : 4 * (2.5F - t);
        const float moved = t < .5F ? 2 * t * t
                            : t < 2 ? .5F + 2 * (t - .5F)
                                    : 4 - 2 * (2.5F - t) * (2.5F - t);
        const auto exitDirection = Vec3{direction.x * 10, 1 - pending.landing.y, 0}.normalized(0);
        const auto forward = old.motion.state.transform.forward;
        const float angle =
            std::atan2(cross(forward, exitDirection).z, dot(forward, exitDirection));
        const float turn = std::clamp(angle / dt, -1.F, 1.F);
        next.motion.state.transform = old.motion.state.transform.integrated({}, {0, 0, turn}, dt);
        next.motion.state.angularVelocity = {0, 0, landed ? 0 : turn};
        next.motion.angularAcceleration =
            (next.motion.state.angularVelocity - old.motion.state.angularVelocity) / dt;
        next.motion.state.transform.translation =
            landed ? pending.landing : pending.takeoff + direction * moved;
        next.motion.state.linearVelocity = direction * speed;
        next.motion.linearAcceleration = direction
                                         * (t < .5F  ? 4.F
                                            : t < 2  ? 0.F
                                            : landed ? 0.F
                                                     : -4.F);
        next.observedAcceleration = next.motion.linearAcceleration;
        next.support =
            landed ? NavigationSupportState::supported : NavigationSupportState::unsupported;
        return std::optional{NavigationDrivenActionPrediction{next, landed}};
    });
    NavigationRequestSettings query;
    query.pathfinding.execution.cancellationFlag = cancellation;
    require(engine.navigate(*agent,
                            body.observed.motion.state.transform.translation,
                            {reverse ? -7.F : 17.F, 1, 2},
                            query)
                    .pathStatus
                == PathStatus::success,
            "route");
    require(traffic->observe(1, {{2.75F, .5F, 1}, {7.25F, 1.5F, 3}}, 30), "congestion");
    const auto before = engine.status(*agent).request;
    const auto original = engine.route(*agent)->path.points;
    if (mode == 1)
        require(
            engine.setTrafficSettings(
                *agent,
                NavigationTrafficSettings{}.automatic().interval(.03125).cooldown(20).prediction(
                    .03125F, 1)),
            "quota settings");
    if (mode == 3)
        require(engine.setTrafficSettings(*agent,
                                          NavigationTrafficSettings{}
                                              .automatic()
                                              .interval(.03125)
                                              .cooldown(20)
                                              .gain(100000, 1)
                                              .prediction(.03125F, 4096)),
                "hysteresis settings");
    auto frame = engine.drive(*agent, body, .03125F);
    const auto decision = *engine.trafficStatus(*agent);
    std::cout << "reverse=" << reverse << " mode=" << mode
              << " decision=" << static_cast<int>(decision.decision)
              << " status=" << static_cast<int>(decision.status)
              << " costs=" << decision.currentSeconds << "," << decision.candidateSeconds
              << " steps=" << decision.forecastSteps << "\n";
    if (mode == 0)
        require(decision.decision == NavigationTrafficDecision::replaced,
                "composite congestion replaces route");
    else {
        require(decision.decision
                    == (mode == 3 ? NavigationTrafficDecision::retained
                                  : NavigationTrafficDecision::failed),
                "inadmissible or unhelpful candidate retained");
        if (mode == 1)
            require(decision.status == PathStatus::budgetExceeded, "composite quota reported");
        if (mode == 4)
            require(decision.status == PathStatus::cancelled,
                    "callback cancellation checked before route install");
        const auto retained = engine.route(*agent)->path.points;
        require(retained.size() == original.size(), "candidate refusal preserves route size");
        for (std::size_t i = 0; i < original.size(); ++i)
            require(original[i].position == retained[i].position,
                    "candidate refusal preserves route");
    }
    require(frame.driven && frame.movement.valid && frame.request == before,
            "same request real movement");
    body.observed = frame.driven->next;
    cancellation->store(false);
    require(engine.setTrafficSettings(*agent, NavigationTrafficSettings{}), "disable");
    bool actionSeen{}, checkedDeferred{};
    for (int i = 0;
         i < 4096 && engine.status(*agent).state != NavigationEngineAgentState::succeeded;
         ++i) {
        if (auto pending = engine.pendingAction(*agent)) {
            actionSeen = true;
            require(pending->takeoff.y == (mode == 0 ? 3.F : 1.F), "selected correct action");
            if (!checkedDeferred) {
                require(engine.setTrafficSettings(
                            *agent,
                            NavigationTrafficSettings{}.automatic().interval(.03125).prediction(
                                .03125F, 4096)),
                        "active action traffic settings");
                const auto previous = pending->execution.id;
                frame = engine.drive(*agent, body, .03125F);
                require(frame.driven && frame.movement.valid, "active action continues");
                body.observed = frame.driven->next;
                require(engine.trafficStatus(*agent)->decision
                                == NavigationTrafficDecision::deferred
                            && engine.pendingAction(*agent)->execution.id == previous,
                        "active action arbitration deferred");
                require(engine.setTrafficSettings(*agent, NavigationTrafficSettings{}),
                        "disable deferred arbitration");
                checkedDeferred = true;
            }
        }
        frame = engine.drive(*agent, body, .03125F);
        require(frame.driven && frame.movement.valid, "physical replay");
        body.observed = frame.driven->next;
    }
    require(actionSeen && engine.status(*agent).state == NavigationEngineAgentState::succeeded,
            "alternate action arrival");
}
} // namespace
int main() {
    try {
        for (bool reverse : {false, true})
            for (int mode = 0; mode < 5; ++mode)
                replay(reverse, mode);
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}

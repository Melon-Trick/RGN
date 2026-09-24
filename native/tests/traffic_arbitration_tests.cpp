#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/planning/coordination/navigation_congestion.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <algorithm>
#include <exception>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>

#include "beyond_the_stars/engine/navigation_engine_types.h"
#include "beyond_the_stars/motion/control/movement_controller.h"
#include "beyond_the_stars/motion/control/navigation_traffic_arbitration.h"
#include "beyond_the_stars/navigation/foundation/navigation_domain.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "beyond_the_stars/world/geometry/trajectory_constraint.h"

using namespace beyond_the_stars;
namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
constexpr float dt = .03125F;
constexpr BtsTrafficSettings defaultSettings = BTS_TRAFFIC_SETTINGS_INIT;
constexpr BtsTrafficInfo emptyInfo = BTS_TRAFFIC_INFO_INIT;
static_assert(defaultSettings.struct_size == sizeof(BtsTrafficSettings)
              && defaultSettings.struct_version == BTS_NATIVE_STRUCT_VERSION_1
              && defaultSettings.enabled == 0 && defaultSettings.reserved == 0
              && defaultSettings.reserved2 == 0);
static_assert(emptyInfo.struct_size == sizeof(BtsTrafficInfo)
              && emptyInfo.struct_version == BTS_NATIVE_STRUCT_VERSION_1
              && emptyInfo.decision == BTS_TRAFFIC_DEFERRED);
void scenario(bool reverse, std::ostream* csv) {
    NavigationEngine engine;
    auto built = Volume::empty({{-12, -8, -3}, {12, 8, 3}}, {.5F, 0});
    require(static_cast<bool>(built) && static_cast<bool>(engine.addVolume(built.volume)),
            "volume");
    const TrajectoryConstraintStamp stamp{navigation_domains::volume, 91, 1};
    auto traffic = std::make_shared<NavigationCongestion>(NavigationCongestionSettings{}
                                                              .appliesTo(CongestionScope::world)
                                                              .blend(1)
                                                              .hysteresis(0)
                                                              .penalty(100));
    require(traffic->advance(stamp, 0) && engine.setCongestion(traffic), "traffic source");
    const auto agent = engine.agent([&](auto& a) {
        a.flight().radius(.2F).height(.4F).speed(4).acceleration(8).deceleration(12).traffic(
            [](auto& t) {
                t.automatic().interval(.03125).cooldown(2).gain(.1, .01).prediction(dt, 2048);
            });
    });
    require(agent.has_value(), "fluent agent");
    MovementState state;
    state.position = {reverse ? 8.F : -8.F, 0, 0};
    const Vec3 goal{-state.position.x, 0, 0};
    require(engine.navigate(*agent, state.position, goal).status == NavigationEngineStatus::success,
            "initial route");
    const auto request = engine.status(*agent).request;
    const auto oldRoute = engine.route(*agent);
    require(traffic->observe(1, {{-3, -1, -3}, {3, 1, 3}}, 30), "traffic increase");
    auto frame = engine.update(*agent, state, dt);
    auto decision = *engine.trafficStatus(*agent);
    std::cout << "traffic reverse=" << reverse
              << " decision=" << static_cast<int>(decision.decision)
              << " status=" << static_cast<int>(decision.status)
              << " current=" << decision.currentSeconds
              << " candidate=" << decision.candidateSeconds << " steps=" << decision.forecastSteps
              << '\n';
    require(decision.decision == NavigationTrafficDecision::replaced,
            "material congestion gain replaces the path");
    require(frame.request == request && frame.state == NavigationEngineAgentState::moving,
            "same active request and continuous execution");
    const auto detour = engine.route(*agent);
    require(decision.candidateSeconds < decision.currentSeconds, "same-snapshot cost improvement");
    const auto append = [&](const char* phase, const NavigationRouteView& route) {
        if (!csv)
            return;
        for (const auto& point : route.path.points)
            *csv << reverse << ',' << phase << ',' << point.position.x << ',' << point.position.y
                 << ',' << point.position.z << ',' << decision.currentSeconds << ','
                 << decision.candidateSeconds << '\n';
    };
    append("before", *oldRoute);
    append("after", *detour);
    const auto trace = [&](const char* phase, Vec3 point) {
        if (csv)
            *csv << reverse << ',' << phase << ',' << point.x << ',' << point.y << ',' << point.z
                 << ',' << decision.currentSeconds << ',' << decision.candidateSeconds << '\n';
    };
    trace("traffic", {-3, -1, -3});
    trace("traffic", {3, 1, 3});
    trace("executed", state.position);
    require(traffic->collect(stamp, 0, {}), "traffic disappears");
    state.velocity = frame.movement.desiredVelocity;
    state.acceleration = frame.movement.desiredAcceleration;
    state.forward = frame.movement.desiredForward;
    state.up = frame.movement.desiredUp;
    state.position += state.velocity * dt;
    trace("executed", state.position);
    for (int i = 0; i < 16; ++i) {
        frame = engine.update(*agent, state, dt);
        require(std::ranges::equal(engine.route(*agent)->path.points,
                                   detour->path.points,
                                   {},
                                   &PathPoint::position,
                                   &PathPoint::position),
                "cooldown prevents an immediate reverse switch");
        state.velocity = frame.movement.desiredVelocity;
        state.acceleration = frame.movement.desiredAcceleration;
        state.forward = frame.movement.desiredForward;
        state.up = frame.movement.desiredUp;
        state.position += state.velocity * dt;
        trace("executed", state.position);
    }
    require(engine.setTrafficSettings(*agent,
                                      NavigationTrafficSettings{}
                                          .automatic()
                                          .interval(static_cast<double>(dt))
                                          .cooldown(0)
                                          .gain(100000, 1)
                                          .prediction(dt, 2048)),
            "strict hysteresis");
    frame = engine.update(*agent, state, dt);
    decision = *engine.trafficStatus(*agent);
    require(decision.decision == NavigationTrafficDecision::retained, "insufficient gain retained");
    require(engine.setTrafficSettings(*agent,
                                      NavigationTrafficSettings{}
                                          .automatic()
                                          .interval(static_cast<double>(dt))
                                          .prediction(dt, 1)),
            "tiny forecast quota");
    frame = engine.update(*agent, state, dt);
    decision = *engine.trafficStatus(*agent);
    require(decision.decision == NavigationTrafficDecision::failed
                && decision.status == PathStatus::budgetExceeded,
            "forecast quota reported");
    require(frame.request == request && frame.state == NavigationEngineAgentState::moving,
            "failed reconsideration preserves executable route");
    require(engine.setTrafficSettings(*agent, NavigationTrafficSettings{}), "disable");
    for (int i = 0; i < 1500 && frame.state == NavigationEngineAgentState::moving; ++i) {
        frame = engine.update(*agent, state, dt);
        state.velocity = frame.movement.desiredVelocity;
        state.acceleration = frame.movement.desiredAcceleration;
        state.forward = frame.movement.desiredForward;
        state.up = frame.movement.desiredUp;
        state.position += state.velocity * dt;
        trace("executed", state.position);
    }
    require(frame.state == NavigationEngineAgentState::succeeded, "arrival after failed candidate");
}
} // namespace
int main(int argc, char** argv) {
    try {
        std::ofstream csv;
        if (argc > 1) {
            csv.open(argv[1]);
            csv << "reverse,phase,x,y,z,current_seconds,candidate_seconds\n";
        }
        scenario(false, csv ? &csv : nullptr);
        scenario(true, csv ? &csv : nullptr);
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}

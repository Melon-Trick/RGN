#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/motion/actions/navigation_action_prediction.h>
#include <beyond_the_stars/motion/actions/navigation_action_system.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/control/navigation_moving_formation.h>
#include <beyond_the_stars/motion/control/navigation_reservation_execution.h>
#include <beyond_the_stars/motion/control/navigation_reservation_recovery.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>

#include <array>
#include <exception>
#include <iostream>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <utility>

#include "beyond_the_stars/engine/navigation_engine_types.h"
#include "beyond_the_stars/navigation/foundation/navigation_transform.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"

using namespace beyond_the_stars;
namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
struct ProbeState {
    bool armed{};
    unsigned copies{};
};
struct CopyProbe {
    NavigationEngine* engine;
    NavigationEngineAgentHandle agent;
    std::shared_ptr<ProbeState> state;
    CopyProbe(NavigationEngine& value,
              NavigationEngineAgentHandle handle,
              std::shared_ptr<ProbeState> probe)
        : engine(&value), agent(handle), state(std::move(probe)) {}
    CopyProbe(const CopyProbe& other)
        : engine(other.engine), agent(other.agent), state(other.state) {
        if (state->armed) {
            ++state->copies;
            static_cast<void>(engine->status(agent));
        }
    }
    CopyProbe(CopyProbe&&) = default;
    CopyProbe& operator=(const CopyProbe&) = default;
    CopyProbe& operator=(CopyProbe&&) = default;
    ~CopyProbe() = default;
    std::optional<NavigationActionPrediction>
    operator()(const NavigationPendingAction&, const MovementState&, float) const {
        throw std::runtime_error("unsupported predictor must never execute");
    }
};
void rejectsWithoutHostCopy(bool update) {
    NavigationEngine engine;
    require(static_cast<bool>(engine.buildVolume(TriangleSoup{}, {{-3, -3, -3}, {3, 3, 3}})),
            "empty owned volume");
    const auto handle =
        engine.agent([](auto& profile) { profile.flight().radius(.2F).height(.4F).speed(2); });
    require(handle.has_value(), "agent");
    const Vec3 from{-1, 0, 0}, to{1, 0, 0};
    require(engine.navigate(*handle, from, to).pathStatus == PathStatus::success, "route");
    auto table = std::make_shared<NavigationReservations>();
    require(table->advance(1, 0) == ReservationStatus::success, "clock");
    require(engine.setReservationExecution(
                *handle, NavigationReservationExecution{}.source(table).owner(1, 1).body(.25F)),
            "reservation");
    std::array<NavigationReservationObservation<NavigationEngineAgentHandle>, 1> observed;
    observed[0].agent = *handle;
    observed[0].observed.position = from;
    std::array<NavigationTransform, 2> guide;
    guide[0].translation = from;
    guide[1].translation = to;
    auto state = std::make_shared<ProbeState>();
    const auto arm = [&] {
        observed[0].actionPrediction = CopyProbe{engine, *handle, state};
        state->armed = true;
    };
    if (update) {
        auto program = engine.prepareMovingFormation(*table, observed, guide);
        require(program.timeline().status == PathStatus::success, "supported program");
        const auto point = program.point();
        arm();
        const auto step = engine.updateMovingFormation(program, observed);
        require(step.status != PathStatus::success && step.next.empty() && program.point() == point,
                "unsupported update preserves cursor and output");
    } else {
        arm();
        const auto program = engine.prepareMovingFormation(*table, observed, guide);
        require(program.timeline().status != PathStatus::success, "unsupported preparation");
    }
    require(state->copies == 0, "unsupported callable is never copied under Engine operation lock");
    require(engine.status(*handle).pathStatus == PathStatus::success,
            "existing route remains usable");
}
} // namespace
int main(int argc, char** argv) {
    try {
        require(argc == 2, "expected prepare or update");
        const std::string_view mode = argv[1];
        require(mode == "prepare" || mode == "update", "unknown case");
        rejectsWithoutHostCopy(mode == "update");
        std::cout << "Unsupported formation observation rejected before host copy\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

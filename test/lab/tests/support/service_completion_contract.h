#pragma once

#include <rgn/engine/session/execution/service_completion.h>
#include <rgn/engine/session/execution/service_update.h>
#include <rgn/engine/session/navigation_service.h>
#include <rgn/framework/registry/slot_generation.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_reservation_execution.h>
#include <rgn/planning/coordination/navigation_reservations.h>

#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <optional>

#include "ground_terminal_execution.h"
#include "ground_world_fixture.h"
#include "service_deferred_arrival_contract.h"
#include "world_inputs_contract.h"

namespace rgn::test_lab::test::service_completion {
using engine_detail::ServiceCompletionStatus;
using engine_detail::ServiceUpdate;
using ground::require;
using service_deferred_arrival::Frame;

// Read the actual applied World and its derivative history, not the predicted
// output. This fixture's closed backend has linear motion and identity rotation.
inline NavigationDrivenState observation(const Frame& frame) {
    const auto actual = frame.f.journey.world.state();
    NavigationDrivenState result;
    result.motion.state.transform.translation = actual.position - frame.f.journey.offset;
    result.motion.state.linearVelocity = actual.velocity;
    result.observedAcceleration =
        (actual.velocity - frame.f.journey.previousVelocity) / frame.interval;
    result.control = frame.f.journey.control;
    return result;
}

inline void
invalidatePublication(Frame& frame, const NavigationDrivenState& actual, std::size_t variant) {
    auto& session = frame.f.session;
    if (variant == 0)
        require(session.service.setReservationExecution(session.agent, std::nullopt)
                    && session.service.setBraking(session.agent, true),
                "explicitly detach reservation before manual braking, without releasing occupancy");
    else if (variant == 1)
        require(session.service.setReservationExecution(
                    session.agent,
                    NavigationReservationExecution{}
                        .source(frame.f.reservation)
                        .owner(1, 1)
                        .body(frame.f.journey.scenario.agent.radius
                                  + frame.f.journey.scenario.agent.halfHeight,
                              frame.f.journey.offset)),
                "even an equal binding invalidates an old publication");
    else
        require(bool(session.service.navigate(
                    session.agent, actual.motion.state.transform.translation, frame.f.goal)),
                "new request invalidates the old publication");
}
inline void invalidateReservation(Frame& frame, std::size_t variant) {
    const auto table = frame.f.reservation;
    if (variant == 0)
        require(table->advance(2, table->info().seconds) == ReservationStatus::success,
                "reservation revision changes after application");
    else if (variant == 1)
        require(table->advance(1, table->info().seconds + double(frame.interval))
                    == ReservationStatus::success,
                "old interval cannot be acknowledged after the table clock advances");
    else
        require(table->release(1, 1) == ReservationStatus::success,
                "released occupancy cannot authorize completion");
}
inline ServiceCompletionStatus
mutate(Frame& frame, NavigationDrivenState& actual, std::size_t category, std::size_t variant) {
    auto& session = frame.f.session;
    if (category == 1) {
        if (variant == 0)
            actual.motion.state.transform.translation.x += frame.f.scale;
        else if (variant == 1)
            actual.motion.state.angularVelocity.x += frame.f.scale;
        else
            actual.observedAcceleration.x += frame.f.scale;
        return ServiceCompletionStatus::invalidObservation;
    }
    if (category == 2) {
        invalidatePublication(frame, actual, variant);
        return ServiceCompletionStatus::stalePublication;
    }
    if (category == 3) {
        require(session.service.unregisterAgent(session.agent), "agent lifetime explicitly ends");
        return ServiceCompletionStatus::stalePublication;
    }
    if (category == 4) {
        invalidateReservation(frame, variant);
        return ServiceCompletionStatus::reservationRejected;
    }
    return ServiceCompletionStatus::accepted;
}

inline void acknowledge(Frame& frame, std::size_t category, std::size_t variant) {
    auto& session = frame.f.session;
    auto actual = observation(frame);
    require(frame.attempt.acknowledgedSource() && bool(frame.completion),
            "completion follows real successful application and original source acknowledgement");
    NavigationService foreign;
    require(ServiceUpdate::acknowledge(foreign, frame.completion, actual).status
                    == ServiceCompletionStatus::wrongOwner
                && bool(frame.completion),
            "foreign owner cannot consume a valid receipt");
    const auto expected = mutate(frame, actual, category, variant);
    const auto before = frame.f.journey.world.state();
    const auto work = frame.f.journey.work.used();
    const auto occupancy = frame.f.reservation->info();
    const auto previous = session.service.status(session.agent).state;
    const auto result = ServiceUpdate::acknowledge(session.service, frame.completion, actual);
    require(result.status == expected && !frame.completion && !result.output.movement.valid
                && !result.output.driven && sameInputState(before, frame.f.journey.world.state())
                && frame.f.journey.work.used() == work,
            "one-shot acknowledgement never reapplies physics or charges a model evaluation");
    require(result.output.state == (category == 0 ? NavigationServiceState::succeeded : previous),
            "only matching final observed rest closes the logical lifecycle");
    const auto after = frame.f.reservation->info();
    require(after.seconds == occupancy.seconds && after.revision == occupancy.revision
                && after.agents == occupancy.agents && after.points == occupancy.points,
            "completion neither releases nor renews occupancy");
    require(ServiceUpdate::acknowledge(session.service, frame.completion, actual).status
                == ServiceCompletionStatus::consumed,
            "success and refusal consume the claim exactly once");
    std::cout << "service_completion_ack category=" << category << " variant=" << variant
              << " status=" << int(result.status) << '\n';
}

struct Observer {
    std::size_t category, variant;
    mutable bool movingChecked{};
    void operator()(Frame& frame) const {
        if (frame.execution && frame.execution->phase() == ground::GroundTerminalPhase::completed) {
            acknowledge(frame, category, variant);
            return;
        }
        if (category != 0 || movingChecked
            || observation(frame).motion.state.linearVelocity == Vec3{})
            return;
        const auto before = frame.f.journey.world.state();
        const auto work = frame.f.journey.work.used();
        const auto result = ServiceUpdate::acknowledge(
            frame.f.session.service, frame.completion, observation(frame));
        require(result.status == ServiceCompletionStatus::unsettled
                    && result.output.state == NavigationServiceState::followingPath
                    && sameInputState(before, frame.f.journey.world.state())
                    && work == frame.f.journey.work.used(),
                "actual matching moving body cannot finish the route");
        movingChecked = true;
    }
};

template <class Generation>
void generations() {
    Generation generation{1};
    require(foundation_detail::retireSlotGeneration(generation) && generation == 2,
            "a publication invalidates its predecessor");
    generation = std::numeric_limits<Generation>::max();
    require(!foundation_detail::retireSlotGeneration(generation) && generation == 0,
            "saturation never reuses a historical publication identity");
    require(!foundation_detail::retireSlotGeneration(generation) && generation == 0,
            "a retired publication domain cannot be rearmed");
}
inline void run() {
    generations<std::uint32_t>();
    generations<std::uint64_t>();
    std::cout << "service_completion_contract_begin\n";
    std::size_t frames{}, cases{}, completed{};
    for (float scale : {.5F, 1.F, 2.F})
        for (bool turn : {false, true}) {
            const auto variant = (cases / 5) % 3;
            for (std::size_t category = 0; category < 5; ++category) {
                const Observer observer{category, variant};
                const auto counts = service_deferred_arrival::runCase(
                    scale, turn, service_deferred_arrival::Mode::complete, false, observer);
                require(category != 0 || observer.movingChecked,
                        "positive journey also refuses a moving acknowledgement");
                frames += counts.total();
                completed += category == 0 ? 1U : 0U;
                ++cases;
            }
        }
    require(cases == 30 && completed == 6, "five categories over six actual complete journeys");
    std::cout << "service_completion_contract cases=" << cases
              << " categories=5 accepted=" << completed << " frames=" << frames << '\n';
}
} // namespace rgn::test_lab::test::service_completion

#pragma once

#include <rgn/engine/session/execution/service_update.h>
#include <rgn/engine/session/navigation_service.h>
#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/control/preparation/driven_response.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/motion/control/navigation_reservation_execution.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/test/driven_preparation_contract.h>
#include <rgn/world/volume/volume.h>

#include <array>
#include <cstddef>
#include <iostream>
#include <memory>
#include <optional>

namespace rgn::test::service_preparation_contract {
using driven_preparation_contract::Outcome;
using driven_preparation_contract::require;

struct Fixture {
    NavigationService service;
    NavigationAgentHandle agent;
    Vec3 start, goal;
    float radius;

    Fixture(float scale, float sign)
        : start{-3 * sign * scale, .125F * scale, 0}, goal{-start.x, start.y, 0},
          radius{.25F * scale} {
        const auto volume = Volume::empty({Vec3{-4, -4, -4} * scale, Vec3{4, 4, 4} * scale});
        require(volume && service.registerVolume(volume.volume), "private preparation provider");
        NavigationAgentProfile profile;
        profile.domains = NavigationDomainSet{navigation_domains::volume};
        profile.radius = radius;
        profile.height = 2 * radius;
        profile.maximumSpeed = 2 * scale;
        profile.maximumAcceleration = 32 * scale;
        profile.maximumDeceleration = 32 * scale;
        profile.maximumJerk = 2048 * scale;
        const auto registered = service.registerAgent(profile);
        require(bool(registered), "private preparation agent");
        agent = *registered;
        require(bool(service.navigate(agent, start, goal)), "private preparation ordered route");
    }
    void
    conflictingReservation(float scale, const NavigationDrivenState& observed, float interval) {
        auto table = std::make_shared<NavigationReservations>();
        const Vec3 lane{0, scale, 0};
        const std::array points{
            NavigationTimedPoint{start + lane, 0},
            NavigationTimedPoint{start + lane + observed.motion.state.linearVelocity * interval,
                                 double(interval)}};
        require(
            table->advance(1, 0) == ReservationStatus::success
                && table->reserve(1, 1, radius, points).status == ReservationStatus::success
                && service.setReservationExecution(
                    agent, NavigationReservationExecution{}.source(table).owner(1, 1).body(radius)),
            "registered displaced reservation is a genuine tube conflict");
    }
};

// Test decorator counts real boundary calls without a model shim or a copied
// algorithm. The existing independent producer retains its original debit and
// controller transaction through refusal/throw; no ledger is reset by Service.
class CountingPreparation final : public motion_detail::IDrivenMovementPreparation {
public:
    explicit CountingPreparation(const motion_detail::IDrivenMovementPreparation& source)
        : source_(source) {}
    [[nodiscard]] bool valid() const noexcept override {
        ++validations;
        return source_.valid();
    }
    [[nodiscard]] NavigationDrivenMovement
    prepare(MovementController& controller,
            const NavigationDrivenSettings& settings,
            const NavigationDrivenState& observed,
            float interval,
            std::optional<NavigationDrivenStepOrigin>& origin) const override {
        ++calls;
        return source_.prepare(controller, settings, observed, interval, origin);
    }
    mutable std::size_t validations{}, calls{};

private:
    const motion_detail::IDrivenMovementPreparation& source_;
};

inline void scriptCase(float scale, float sign, Outcome outcome) {
    Fixture f{scale, sign};
    NavigationDrivenSettings settings;
    settings.parkingEnabled = false;
    settings.environment.gravity = {};
    NavigationDrivenState observed;
    observed.motion.state.transform.translation = f.start;
    observed.motion.state.transform.forward = {sign, 0, 0};
    observed.motion.state.linearVelocity = {sign * scale, 0, 0};
    constexpr float interval = .125F;
    if (outcome == Outcome::reservationRefusal)
        f.conflictingReservation(scale, observed, interval);
    driven_preparation_contract::ScriptPreparation script{outcome};
    CountingPreparation producer{script};
    const engine_detail::ServiceDrivenPreparation input{&producer, settings, observed};
    std::optional<NavigationDrivenStepReceipt> receipt{
        NavigationDrivenStepReceipt{NavigationDrivenStepOrigin::hostParking, std::nullopt}};
    static_cast<void>(engine_detail::ServiceUpdate::update(
        f.service, {}, observed.movementState(), interval, &input, nullptr, &receipt));
    require(!receipt && producer.calls == 0 && producer.validations == 0,
            "missing agent refuses before producer validation or preparation");
    bool threw{};
    NavigationServiceOutput result;
    try {
        result = engine_detail::ServiceUpdate::update(
            f.service, f.agent, observed.movementState(), interval, &input, nullptr, &receipt);
    } catch (const driven_preparation_contract::Failure&) {
        threw = true;
    }
    const bool prepared = outcome != Outcome::invalidSource;
    require(threw == (outcome == Outcome::throws) && producer.calls == (prepared ? 1U : 0U)
                && script.charged == (prepared ? 1U : 0U),
            "one original producer debit, no retry/refund even on rejection or throw");
    if (outcome == Outcome::accepted) {
        require(
            result.movement.valid && result.driven && receipt
                && receipt->origin == NavigationDrivenStepOrigin::model
                && result.driven->next.motion.state.transform.translation
                       == f.start + observed.motion.state.linearVelocity * interval,
            "independent model-free producer reaches actual service movement and receipt owners");
    } else {
        require(!result.movement.valid && !receipt,
                "refused or throwing producer publishes no applicable movement or receipt");
    }
    if (outcome == Outcome::reservationRefusal) {
        const auto conflict = f.service.reservationExecutionStatus(f.agent);
        require(conflict && conflict->status == ReservationStatus::conflict,
                "same reservation gate preserves its raw conflict after preparation");
    }
}

template <class MakeForecast, class Compare>
void modelCase(float scale, float sign, const MakeForecast& makeForecast, const Compare& compare) {
    Fixture f{scale, sign};
    auto forecast = makeForecast(f.start, true, sign < 0);
    forecast.observed.motion.state.transform.forward = {sign, 0, 0};
    auto legacy = f.service.snapshotPlayback(f.agent);
    require(bool(legacy), "independent playback source for public facade equivalence");
    const motion_detail::ModelDrivenMovementPreparation producer{*forecast.model};
    const engine_detail::ServiceDrivenPreparation input{
        &producer, forecast.settings, forecast.observed};
    std::optional<NavigationDrivenStepReceipt> before, after;
    const auto expected = legacy->drive(f.agent, forecast, .125F, before);
    const auto actual = engine_detail::ServiceUpdate::update(
        f.service, f.agent, forecast.observed.movementState(), .125F, &input, nullptr, &after);
    compare(expected, actual);
    require(
        actual.movement.valid && before && after && before->origin == after->origin
            && before->constraint == after->constraint,
        "public model path and injected path preserve the same applicable frame and provenance");
}

inline void nullProducer(float scale, float sign) {
    Fixture f{scale, sign};
    NavigationDrivenSettings settings;
    NavigationDrivenState observed;
    observed.motion.state.transform.translation = f.start;
    const engine_detail::ServiceDrivenPreparation input{nullptr, settings, observed};
    std::optional<NavigationDrivenStepReceipt> receipt;
    const auto result = engine_detail::ServiceUpdate::update(
        f.service, f.agent, observed.movementState(), .125F, &input, nullptr, &receipt);
    require(!result.movement.valid && !result.driven && !receipt
                && result.pathStatus == PathStatus::invalidRequest,
            "null producer is invalid driven input, never ordinary movement fallback");
}

template <class MakeForecast, class Compare>
void run(const MakeForecast& makeForecast, const Compare& compare) {
    std::cout << "service_preparation_contract_begin\n";
    for (float scale : {.5F, 1.F, 2.F})
        for (float sign : {-1.F, 1.F}) {
            for (auto outcome : {Outcome::accepted,
                                 Outcome::invalidSource,
                                 Outcome::producerRefusal,
                                 Outcome::reservationRefusal,
                                 Outcome::throws})
                scriptCase(scale, sign, outcome);
            modelCase(scale, sign, makeForecast, compare);
            nullProducer(scale, sign);
        }
    std::cout << "service_preparation_contract variants=30 categories=5 model_comparisons=6 "
                 "invalid_inputs=6\n";
}
} // namespace rgn::test::service_preparation_contract

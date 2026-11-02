#pragma once

#include <rgn/engine/session/execution/service_completion.h>
#include <rgn/engine/session/execution/service_update.h>
#include <rgn/engine/session/navigation_service.h>
#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/motion/control/schedule/controller_preparation_access.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/navigation_trajectory.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/test/driven_preparation_contract.h>
#include <rgn/test/service_preparation_contract.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <exception>
#include <iostream>
#include <memory>
#include <optional>
#include <utility>

#include "allocation_failure.h"

namespace rgn::test::service_destination_publication_contract {
using driven_preparation_contract::require;

inline NavigationDrivenState prime(service_preparation_contract::Fixture& f,
                                   engine_detail::ServiceMovementCompletion& completion) {
    const auto plan = f.service.motionPlan(f.agent);
    require(plan && plan->segmentCount() == 1 && plan->segment(0),
            "terminal fixture retains one actual ordered native route");
    const auto start = plan->segment(0)->path().points.front().position;
    const auto goal = plan->segment(0)->path().points.back().position;
    NavigationDrivenState observed;
    NavigationDrivenSettings settings;
    settings.environment.gravity = {};
    // Native protocol fixture only: ordered supplied host observations, not a
    // World simulation. Consume the straight route prefix before faulting its
    // terminal publication; never enlarge arrival/look-ahead settings.
    for (unsigned sample = 0; sample <= 16; ++sample) {
        observed.motion.state.transform.translation = start + (goal - start) * (float(sample) / 16);
        driven_preparation_contract::ScriptPreparation producer{
            driven_preparation_contract::Outcome::accepted};
        const engine_detail::ServiceDrivenPreparation input{&producer, settings, observed};
        std::optional<NavigationDrivenStepReceipt> receipt;
        const auto output = engine_detail::ServiceUpdate::update(f.service,
                                                                 f.agent,
                                                                 observed.movementState(),
                                                                 .125F,
                                                                 &input,
                                                                 nullptr,
                                                                 &receipt,
                                                                 &completion);
        require(output.driven && output.movement.valid && receipt && bool(completion)
                    && output.state == NavigationServiceState::followingPath,
                "exact native test producer publishes a zero-displacement model proposal");
        observed = output.driven->next;
    }
    return observed;
}

inline bool runCase(float scale, float sign, unsigned category) {
    service_preparation_contract::Fixture f{scale, sign};
    engine_detail::ServiceMovementCompletion completion;
    const auto observed = prime(f, completion);
    const bool driven = category >= 2;
    const auto before = f.service.status(f.agent);
    const bool limited = category == 1 || category >= 3;
    NavigationServiceOutput output;
    engine_detail::ServiceCompletionStatus acknowledgement{};
    bool threw{}, injected{};
    allocation_failure::observeNext(nullptr, nullptr); // Reset the prior one-shot fault record.
    if (category == 4)
        allocation_failure::armPersistent();
    else if (limited)
        allocation_failure::arm(0);
    try {
        if (driven) {
            auto result =
                engine_detail::ServiceUpdate::acknowledge(f.service, completion, observed);
            acknowledgement = result.status;
            output = std::move(result.output);
        } else
            output = f.service.update(f.agent, observed.movementState(), .125F);
    } catch (...) {
        threw = true;
    }
    injected = allocation_failure::disarm(); // Before assertions/diagnostic allocations.
    const auto after = f.service.status(f.agent);
    require(!threw && output.state == NavigationServiceState::succeeded
                && after.state == NavigationServiceState::succeeded
                && output.request == before.request && output.destination == before.destination,
            "terminal publication and observation survive refused diagnostic allocation");
    require(!driven
                || (acknowledgement == engine_detail::ServiceCompletionStatus::accepted
                    && !completion && !output.movement.valid && !output.driven),
            "model acknowledgement consumes its exact claim without a second body command");
    // A C++ library may keep this short text inline. Always require a valid
    // terminal result; count a refused allocation only when the probe saw one.
    if (!limited || !injected)
        require(output.message == "destination reached" && after.message == output.message,
                "ordinary successful diagnostics retain their historical text");
    else
        require(after.message.empty(), "unavailable diagnostic remains optional, never stale text");
    if (driven)
        require(engine_detail::ServiceUpdate::acknowledge(f.service, completion, observed).status
                    == engine_detail::ServiceCompletionStatus::consumed,
                "allocation pressure cannot rearm a terminal receipt");
    std::cout << "service_destination_case scale=" << scale << " sign=" << sign
              << " category=" << category << " driven=" << driven << " injected=" << injected
              << " completed=1\n";
    return injected;
}

struct Released {
    bool destroyed{}, cleared{};
};
// Analytic empty-space fixture. Only lifetime is observed; no source mutation,
// allocation, query or body application occurs in its destruction callback.
class Oracle final : public TrajectoryConstraint {
public:
    Oracle(Released& released, const MovementController& controller)
        : released_(released), controller_(controller) {}
    Oracle(const Oracle&) = delete;
    Oracle& operator=(const Oracle&) = delete;
    Oracle(Oracle&&) = delete;
    Oracle& operator=(Oracle&&) = delete;
    ~Oracle() override {
        released_.destroyed = true;
        released_.cleared = !controller_.hasPath() && controller_.motionPlan() == nullptr;
    }
    TrajectoryConstraintStamp stamp() const override {
        return {navigation_domains::volume, 1, 1};
    }
    bool contains(Vec3 point) const override {
        return point.finite();
    }
    bool permitsSegment(Vec3 a, Vec3 b, float) const override {
        return a.finite() && b.finite();
    }

private:
    Released& released_;
    const MovementController& controller_;
};

inline void retireCase(float scale, float sign, unsigned category) {
    NavigationAgentProfile profile;
    profile.domains = NavigationDomainSet{navigation_domains::volume};
    profile.radius = .1F * scale;
    profile.maximumSpeed = 3 * scale;
    MovementControllerSettings settings;
    settings.waypointTolerance = .1F * scale;
    settings.lookAheadDistance = scale;
    settings.slowdownDistance = 2 * scale;
    settings.arrivalRadius(.15F * scale);
    Released released; // Outlives controller and its optional retained oracle.
    MovementController controller{profile, settings};
    auto oracle = std::make_shared<Oracle>(released, controller);
    Path path;
    path.points = {{{-2 * sign * scale, 0, 0}}, {{0, scale, 0}}, {{2 * sign * scale, scale, 0}}};
    if (category == 1) {
        auto curve = NavigationTrajectory::build(path, *oracle);
        require(curve && controller.setTrajectory(std::move(*curve.trajectory)),
                "retirement fixture owns an actual fitted trajectory");
    } else if (category == 2 || category == 3) {
        auto plan = MotionPlan::buildConstrained(
            std::move(path), std::move(oracle), profile.radius, settings.motionPlan);
        require(controller.setMotionPlan(std::move(plan)),
                "retirement fixture owns a retained swept-support plan");
        if (category == 3)
            controller.braking(true);
    } else
        require(controller.setPath(std::move(path)), "retirement fixture owns its discrete path");
    require(controller.hasPath(), "every retirement begins on a published path");
    const auto* points = controller.path().points.data();
    const auto* plan = controller.motionPlan();
    const auto progress = controller.progress();
    {
        std::optional<motion_detail::ControllerPreparationAccess::ClearPublication> publication;
        bool threw{};
        allocation_failure::armPersistent();
        try {
            publication.emplace(controller);
        } catch (...) {
            threw = true;
        }
        auto injected = allocation_failure::disarm();
        require(!threw && !injected && publication && controller.hasPath()
                    && controller.path().points.data() == points && controller.motionPlan() == plan,
                "clear preparation allocates nothing and leaves live payloads untouched");
        if (category != 4) {
            allocation_failure::armPersistent();
            const auto first = publication->publish();
            const auto second = publication->publish();
            injected = allocation_failure::disarm();
            require(first && !second && !injected && !controller.hasPath()
                        && !controller.hasTrajectory() && !controller.motionPlan()
                        && !controller.isBraking(),
                    "one-shot publication clears without allocation or restoring retired geometry");
            if (category == 2 || category == 3)
                require(!released.destroyed,
                        "old support remains alive through feature publication");
        }
        require(
            controller.valid() && controller.agent().maximumSpeed == profile.maximumSpeed
                && controller.agent().domains.values() == profile.domains.values()
                && motion_detail::ControllerPreparationAccess::settings(controller)
                           .waypointTolerance
                       == settings.waypointTolerance
                && motion_detail::ControllerPreparationAccess::settings(controller).arrivalTolerance
                       == settings.arrivalTolerance,
            "clearing preserves the user's physical profile and tracking settings");
    }
    if (category == 4)
        require(controller.hasPath() && controller.path().points.data() == points
                    && controller.progress().referenceRemainingDistance
                           == progress.referenceRemainingDistance,
                "abandoned preparation changes neither ownership nor progress");
    if (category == 2 || category == 3)
        require(
            released.destroyed && released.cleared,
            "retirement releases the last support only after the feature exposes cleared state");
    controller.clear();
    std::cout << "controller_retirement_case scale=" << scale << " sign=" << sign
              << " category=" << category << " published=" << (category != 4)
              << " released_after=" << ((category == 2 || category == 3) && released.cleared)
              << '\n';
}

inline bool run() try {
    std::cout << "service_destination_contract_begin\n";
    unsigned allocationRefusals{};
    for (float scale : {.5F, 1.F, 2.F})
        for (float sign : {-1.F, 1.F})
            for (unsigned category = 0; category < 5; ++category)
                allocationRefusals += runCase(scale, sign, category) ? 1U : 0U;
    std::cout << "service_destination_contract cases=30 categories=5 completions=30 "
                 "allocation_refusals="
              << allocationRefusals << '\n';
    std::cout << "controller_retirement_contract_begin\n";
    for (float scale : {.5F, 1.F, 2.F})
        for (float sign : {-1.F, 1.F})
            for (unsigned category = 0; category < 5; ++category)
                retireCase(scale, sign, category);
    std::cout << "controller_retirement_contract cases=30 categories=5 published=24 abandoned=6\n";
    return true;
} catch (const std::exception& error) {
    static_cast<void>(allocation_failure::disarm());
    std::cerr << "service destination publication: " << error.what() << '\n';
    return false;
}
} // namespace rgn::test::service_destination_publication_contract

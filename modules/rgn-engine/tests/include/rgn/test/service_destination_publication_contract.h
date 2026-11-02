#pragma once

#include <rgn/engine/session/execution/service_completion.h>
#include <rgn/engine/session/execution/service_update.h>
#include <rgn/engine/session/navigation_service.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/motion/control/schedule/controller_preparation_access.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/navigation_trajectory.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/i_navigation_provider.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/test/driven_preparation_contract.h>
#include <rgn/test/service_preparation_contract.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <array>
#include <atomic>
#include <cstddef>
#include <exception>
#include <iostream>
#include <memory>
#include <optional>
#include <span>
#include <tuple>
#include <utility>
#include <vector>

#include <rgn_test/action_composition.h>

#include "allocation_failure.h"

namespace rgn::test::service_destination_publication_contract {
using driven_preparation_contract::require;

template <class Session>
inline NavigationDrivenState prime(Session& f,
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

namespace collective {
using namespace engine_detail;
constexpr std::size_t members = 6;
inline bool sameOutput(const NavigationServiceOutput& actual,
                       const NavigationServiceOutput& expected) {
    const auto values = [](const NavigationServiceOutput& v) {
        return std::tie(v.agent,
                        v.request,
                        v.state,
                        v.pathStatus,
                        v.destination,
                        v.segmentIndex,
                        v.segmentCount,
                        v.message,
                        v.replanRequired,
                        v.progress.status,
                        v.progress.pathPointIndex,
                        v.progress.referenceRemainingDistance,
                        v.progress.secondsWithoutProgress,
                        v.movement.valid);
    };
    return values(actual) == values(expected) && !actual.transition && !expected.transition
           && !actual.driven && !expected.driven;
}
struct Failure {};
struct Probe {
    std::atomic_size_t queries{0};
    bool throwLast{}, reserveLast{};
    std::shared_ptr<RetainedMemoryBudget> budget;
    std::optional<RetainedMemoryBudget::Reservation> pressure;
    void read() {
        const auto query = ++queries;
        if (query == members && reserveLast)
            pressure = budget->tryReserve(budget->maximum() - budget->used());
        if (query == members && throwLast)
            throw Failure{};
    }
};
// Retained analytic empty box. Instrumentation changes no Service/actor/source
// geometry; pressure is an independent consumer of the shared atomic ledger.
class Support final : public TrajectoryConstraint {
public:
    Support(Aabb bounds, std::shared_ptr<Probe> probe)
        : bounds_(bounds), probe_(std::move(probe)) {}
    TrajectoryConstraintStamp stamp() const override {
        return {navigation_domains::volume, 1, 1};
    }
    bool contains(Vec3 point) const override {
        return bounds_.contains(point);
    }
    bool permitsSegment(Vec3 a, Vec3 b, float radius) const override {
        probe_->read();
        const Vec3 inset{radius, radius, radius};
        const Aabb permitted{bounds_.min + inset, bounds_.max - inset};
        return radius >= 0 && permitted.contains(a) && permitted.contains(b);
    }

private:
    Aabb bounds_;
    std::shared_ptr<Probe> probe_;
};
class Provider final : public INavigationProvider {
public:
    Provider(Aabb bounds, std::shared_ptr<Probe> probe)
        : bounds_(bounds), probe_(std::move(probe)) {}
    NavDomain domain() const noexcept override {
        return navigation_domains::volume;
    }
    bool valid() const noexcept override {
        return bounds_.valid();
    }
    Aabb bounds() const noexcept override {
        return bounds_;
    }
    PathResult findPath(Vec3 start, Vec3 goal, const QueryOptions&) const override {
        Path path;
        path.points = {{start}, {goal}};
        path.length = path.cost = distance(start, goal);
        return {PathStatus::success, std::move(path), {}};
    }
    std::shared_ptr<const TrajectoryConstraint>
    captureMotionConstraint(const Path&) const override {
        return std::make_shared<Support>(bounds_, probe_);
    }

private:
    Aabb bounds_;
    std::shared_ptr<Probe> probe_;
};
struct Session {
    NavigationService& service;
    NavigationAgentHandle agent;
};
struct Fixture {
    std::shared_ptr<RetainedMemoryBudget> budget;
    std::shared_ptr<Probe> probe;
    NavigationService service;
    std::array<NavigationAgentHandle, members> agents;
    std::array<ServiceMovementCompletion, members> receipts;
    std::array<NavigationDrivenState, members> observed;
    NavigationAgentProfile profile;
    MovementControllerSettings tracking;
    std::shared_ptr<Provider> provider;
    explicit Fixture(float scale, const std::shared_ptr<RetainedMemoryBudget>& memory)
        : budget(memory), probe(std::make_shared<Probe>()), service({}, memory) {
        probe->budget = memory;
        const Vec3 extent{8 * scale, 8 * scale, 8 * scale};
        provider = std::make_shared<Provider>(Aabb{-extent, extent}, probe);
        require(bool(service.registerProvider(provider)),
                "one retained provider owns the collective geometry");
        profile.domains = NavigationDomainSet{navigation_domains::volume};
        profile.radius = .1F * scale;
        profile.height = .2F * scale;
        profile.maximumSpeed = 2 * scale;
        tracking.motionPlan.smoothing.mode = SmoothingMode::linear;
        for (std::size_t i = 0; i < members; ++i) {
            const auto registered = service.registerAgent(profile, tracking);
            require(bool(registered), "collective member has its own generational identity");
            agents[i] = *registered;
            const auto y = float(i) * .25F * scale;
            require(bool(service.navigate(agents[i], {-3 * scale, y, 0}, {3 * scale, y, 0})),
                    "each collective intent has its own ordinary route");
            Session session{service, agents[i]};
            observed[i] = prime(session, receipts[i]);
        }
        probe->queries = 0;
    }
};

struct Case {
    float scale;
    bool reverse;
    unsigned category;
    Fixture f;
    NavigationService foreign;
    ServiceMovementCompletion foreignReceipt;
    NavigationDrivenState foreignObserved;
    std::array<NavigationServiceOutput, members> before;
    std::array<ServiceMovementAcknowledgement, members> outputs;
    std::vector<ServiceMovementCompletionClaim> claims;
    std::optional<RetainedMemoryBudget::Reservation> pressure;
    ServiceCompletionBatchResult result;
    std::size_t baseline{};

    Case(float selectedScale,
         bool selectedOrder,
         unsigned selectedCategory,
         const std::shared_ptr<RetainedMemoryBudget>& memory)
        : scale(selectedScale), reverse(selectedOrder), category(selectedCategory),
          f(scale, memory), baseline(prepareCase()) {
        if (category == 4 && !reverse) {
            pressure = memory->tryReserve(memory->maximum() - memory->used());
            require(bool(pressure), "another admitted owner occupies all remaining storage");
        }
    }
    bool takesClaims() const noexcept {
        return category <= 2 || (category == 4 && reverse);
    }
    std::size_t prepareCase() {
        configure();
        capture();
        return f.budget->used();
    }
    void configure() {
        if (category == 3 && reverse) {
            require(bool(foreign.registerProvider(f.provider)),
                    "foreign owner shares geometry, never receipt authority");
            const auto agent = foreign.registerAgent(f.profile, f.tracking);
            require(agent && foreign.navigate(*agent, {-3 * scale, 0, 0}, {3 * scale, 0, 0}),
                    "foreign owner has a genuine distinct publication");
            Session session{foreign, *agent};
            foreignObserved = prime(session, foreignReceipt);
        }
        if (category == 1 && !reverse)
            f.observed.back().observedAcceleration.x += scale;
        if (category == 2) {
            const auto current = f.observed.back().motion.state.transform.translation;
            require(bool(f.service.navigate(f.agents.back(), current, current + Vec3{scale, 0, 0})),
                    "host explicitly supersedes the last member before acknowledgement");
        }
        f.probe->queries = 0;
        f.probe->throwLast = category == 1 && reverse;
        f.probe->reserveLast = category == 4 && reverse;
    }
    void capture() {
        claims.reserve(members);
        for (std::size_t position = 0; position < members; ++position) {
            const auto index = reverse ? members - 1 - position : position;
            const auto source = category == 3 && !reverse && index == members - 1 ? 0 : index;
            if (category == 3 && reverse && index == members - 1)
                claims.push_back({foreignReceipt, foreignObserved});
            else
                claims.push_back({f.receipts[source], f.observed[source]});
            before[index] = f.service.status(f.agents[index]);
            outputs[position].output.message = "unpublished collective output";
        }
    }
    void checkShapes() {
        if (category != 0)
            return;
        const auto empty = ServiceUpdate::acknowledgeAll(f.service, {}, {});
        const auto shortOutput =
            ServiceUpdate::acknowledgeAll(f.service, claims, std::span{outputs}.first(members - 1));
        require(empty.status == ServiceCompletionBatchStatus::invalidRequest && !empty.claimed
                    && shortOutput.status == ServiceCompletionBatchStatus::invalidRequest
                    && !shortOutput.claimed,
                "empty or mismatched spans refuse before ownership or publication");
    }
    bool invoke() {
        try {
            result = ServiceUpdate::acknowledgeAll(f.service, claims, outputs);
        } catch (const Failure&) {
            return true;
        }
        return false;
    }
    void checkResult(bool threw) const {
        if (category == 0)
            require(result.status == ServiceCompletionBatchStatus::accepted && result.claimed,
                    "all collective members admit before any terminal publication");
        else if (category == 1 && reverse)
            require(threw, "last support exception preserves its original type");
        else if (category == 3 && !reverse)
            require(result.status == ServiceCompletionBatchStatus::duplicateAgent
                        && !result.claimed,
                    "duplicate identities refuse before taking any claim");
        else if (category == 4)
            require(result.status == ServiceCompletionBatchStatus::resourceRefused
                        && result.claimed == takesClaims(),
                    "resource admission distinguishes pre-claim and post-claim refusal");
        else {
            const auto cause = category == 1   ? ServiceCompletionStatus::invalidObservation
                               : category == 2 ? ServiceCompletionStatus::stalePublication
                                               : ServiceCompletionStatus::wrongOwner;
            require(result.status == ServiceCompletionBatchStatus::memberRefused
                        && result.cause == cause && result.claimed == takesClaims(),
                    "late native/source-owner refusal keeps its precise cause");
        }
    }
    void checkReplay() {
        if (!takesClaims())
            return;
        const auto queries = f.probe->queries.load();
        const auto replay = ServiceUpdate::acknowledgeAll(f.service, claims, outputs);
        require(replay.status == ServiceCompletionBatchStatus::memberRefused && !replay.claimed
                    && replay.cause == ServiceCompletionStatus::consumed
                    && f.probe->queries == queries,
                "accepted/refused/thrown collective attempts cannot rearm consumed claims or query "
                "again");
    }
    void checkMembers() const {
        for (std::size_t i = 0; i < members; ++i) {
            const auto actual = f.service.status(f.agents[i]);
            require(actual.state
                            == (category == 0 ? NavigationServiceState::succeeded : before[i].state)
                        && actual.request == before[i].request
                        && actual.destination == before[i].destination,
                    "failure never publishes a member prefix or replaces another intent");
            require(bool(f.receipts[i]) == !takesClaims(),
                    "only a taken collective attempt consumes all original receipts");
            if (category == 0) {
                const auto inputIndex = reverse ? members - 1 - i : i;
                const auto expected = f.service.status(f.agents[inputIndex]);
                require(outputs[i].status == ServiceCompletionStatus::accepted
                            && sameOutput(outputs[i].output, expected),
                        "accepted outputs preserve caller order without a body command");
            } else
                require(outputs[i].status == ServiceCompletionStatus::unavailable
                            && outputs[i].output.message == "unpublished collective output",
                        "all caller outputs remain untouched on refusal or exception");
        }
    }
    void execute() {
        checkShapes();
        checkResult(invoke());
        checkReplay();
        checkMembers();
        pressure.reset();
        f.probe->pressure.reset();
        require(f.budget->used() <= baseline,
                "all collective workspace charges release without work refund");
        std::cout << "service_collective_case scale=" << scale << " reverse=" << reverse
                  << " category=" << category << " claimed=" << takesClaims()
                  << " closed=" << (category == 0 ? members : 0) << " queries=" << f.probe->queries
                  << '\n';
    }
};

inline void runCase(float scale, bool reverse, unsigned category) {
    auto memory = std::make_shared<RetainedMemoryBudget>(1U << 22);
    {
        Case test{scale, reverse, category, memory};
        test.execute();
    }
    require(memory->used() == 0, "Service destruction releases all retained cohort owners");
}
inline void sequentialWitness() {
    auto memory = std::make_shared<RetainedMemoryBudget>(1U << 22);
    {
        Fixture f{1, memory};
        f.observed.back().observedAcceleration.x += 1;
        std::size_t closed{}, refused{};
        for (std::size_t i = 0; i < members; ++i) {
            const auto result = ServiceUpdate::acknowledge(f.service, f.receipts[i], f.observed[i]);
            closed += result.status == ServiceCompletionStatus::accepted ? 1U : 0U;
            refused += result.status == ServiceCompletionStatus::invalidObservation ? 1U : 0U;
        }
        require(closed == members - 1 && refused == 1,
                "the retained individual API does not promise collective atomicity");
        std::cout << "service_collective_sequential closed=" << closed << " refused=" << refused
                  << '\n';
    }
    require(memory->used() == 0, "individual reference releases its original owners");
}
inline void sizeCase(std::size_t count, bool reverse) {
    auto memory = std::make_shared<RetainedMemoryBudget>(1U << 22);
    {
        Fixture f{1, memory};
        std::vector<ServiceMovementCompletionClaim> claims;
        claims.reserve(count);
        std::array<ServiceMovementAcknowledgement, members> outputs;
        for (auto& output : outputs)
            output.output.message = "outside the collective admission";
        for (std::size_t i = 0; i < count; ++i) {
            const auto index = reverse ? count - 1 - i : i;
            claims.push_back({f.receipts[index], f.observed[index]});
        }
        const auto result =
            ServiceUpdate::acknowledgeAll(f.service, claims, std::span{outputs}.first(count));
        require(result.status == ServiceCompletionBatchStatus::accepted && result.claimed,
                "a collective view admits exactly its selected cardinality");
        for (std::size_t i = 0; i < count; ++i) {
            const auto index = reverse ? count - 1 - i : i;
            const auto expected = f.service.status(f.agents[index]);
            require(outputs[i].status == ServiceCompletionStatus::accepted
                        && expected.state == NavigationServiceState::succeeded
                        && sameOutput(outputs[i].output, expected),
                    "prepared output equals the full post-publication Service projection");
        }
        for (std::size_t i = count; i < members; ++i)
            require(f.service.status(f.agents[i]).state == NavigationServiceState::followingPath
                        && bool(f.receipts[i])
                        && outputs[i].output.message == "outside the collective admission",
                    "agents, claims and output storage outside the selected cohort stay untouched");
        std::cout << "service_collective_size count=" << count << " reverse=" << reverse
                  << " closed=" << count << " untouched=" << members - count << '\n';
    }
    require(memory->used() == 0, "subset completion releases all retained owners");
}
inline void run() {
    std::cout << "service_collective_contract_begin\n";
    sequentialWitness();
    for (float scale : {.5F, 1.F, 2.F})
        for (bool reverse : {false, true})
            for (unsigned category = 0; category < 5; ++category)
                runCase(scale, reverse, category);
    for (std::size_t count : {1U, 2U, 3U, 4U, 6U})
        for (bool reverse : {false, true})
            sizeCase(count, reverse);
    std::cout << "service_collective_sizes cases=10 categories=5 completions=32\n";
    std::cout << "service_collective_contract cases=30 categories=5 completions=36 "
                 "non_publications=24 shape_refusals=12 replays=21\n";
}
} // namespace collective

namespace action_interruption {
using rgn_test::action_composition::Journey;
using rgn_test::action_composition::ServicePort;
inline bool runCase(float scale, bool reverse, unsigned category) {
    Journey<ServicePort> f{scale, reverse, reverse, false};
    for (unsigned tick = 0; tick < 2048 && !f.port.pending(); ++tick)
        static_cast<void>(f.tick());
    const auto pending = f.port.pending();
    require(bool(pending), "fault scope begins with an actually running native action");
    require(f.port.owner.setBraking(f.port.agent, category != 4),
            "host explicitly selects the action interruption policy");
    const auto before = f.port.status();
    NavigationDrivenForecast body;
    body.model = std::make_shared<GroundVehicleMotionModel>();
    body.settings.parking();
    body.settings.environment.gravity = {};
    body.observed.motion.state.transform.translation = f.observed.position;
    body.observed.motion.state.transform.forward = f.observed.forward;
    body.observed.support = f.observed.support;
    // Protocol fixture: the host supplies observed rest. No external World,
    // contact simulation, body application or physical stop is claimed here.
    unsigned calls{};
    body.settings.actions(
        [&](const NavigationPendingAction& request, const NavigationDrivenState& observed, float) {
            ++calls;
            require(request.execution.id == pending->execution.id,
                    "predictor receives the original retained action identity");
            NavigationDrivenActionPrediction prediction{observed, false, true};
            return std::optional{prediction};
        });
    const auto queued = f.port.owner.drive(f.port.agent, body, .03125F);
    require(calls == 1 && (category == 4 || (queued.movement.valid && queued.driven)),
            "public driver stages the original physical acknowledgement before its consumption");
    const auto actual = body.observed.movementState();
    driven_preparation_contract::ScriptPreparation producer{
        driven_preparation_contract::Outcome::accepted};
    const engine_detail::ServiceDrivenPreparation input{&producer, body.settings, body.observed};
    allocation_failure::observeNext(nullptr, nullptr);
    if (category == 1)
        allocation_failure::arm(0);
    else if (category == 2)
        allocation_failure::armPersistent();
    else if (category == 3)
        allocation_failure::arm(1);
    NavigationServiceOutput output;
    bool threw{};
    try {
        if (category != 4)
            output = engine_detail::ServiceUpdate::update(
                f.port.owner, f.port.agent, actual, .03125F, &input, &actual);
        else
            output = queued;
    } catch (...) {
        threw = true;
    }
    const bool injected = allocation_failure::disarm();
    const auto after = f.port.status();
    if (threw)
        std::cout << "action_interrupt_publication_fault escaped=1 injected=" << injected
                  << " state=" << int(after.state) << " path=" << int(after.pathStatus)
                  << " pending=" << bool(f.port.pending()) << '\n';
    require(calls == 1 && !threw, "optional diagnostic allocation cannot escape interruption");
    if (category == 4) {
        const auto unchanged = f.port.pending();
        require(unchanged && unchanged->execution.id == pending->execution.id
                    && after.state == before.state && !output.movement.valid,
                "unsolicited interruption preserves the original running action");
    } else {
        require(after.state == NavigationServiceState::cancelled
                    && output.state == NavigationServiceState::cancelled
                    && after.pathStatus == PathStatus::cancelled && !f.port.pending()
                    && after.request == before.request && after.destination == before.destination
                    && output.movement.valid && !output.driven,
                "admitted interruption publishes cancellation and the original body proposal");
        require(output.movement.target == actual.position
                    && output.movement.desiredVelocity == actual.velocity
                    && output.movement.desiredAcceleration == actual.acceleration,
                "diagnostic pressure never changes the supplied physical response");
        if (!injected || category == 3)
            require(after.message == "physical action interrupted; replan from the observed state",
                    "available diagnostic retains its exact historical meaning");
        else
            require(after.message.empty(), "unavailable optional diagnostic cannot remain stale");
    }
    std::cout << "action_interrupt_publication_case scale=" << scale << " reverse=" << reverse
              << " category=" << category << " injected=" << injected
              << " cancelled=" << (category != 4) << '\n';
    return injected;
}
inline void run() {
    std::cout << "action_interrupt_publication_contract_begin\n";
    unsigned faults{};
    for (float scale : {.5F, 1.F, 2.F})
        for (bool reverse : {false, true})
            for (unsigned category = 0; category < 5; ++category)
                faults += runCase(scale, reverse, category) ? 1U : 0U;
    std::cout << "action_interrupt_publication_contract cases=30 categories=5 cancellations=24 "
                 "refusals=6 injected="
              << faults << '\n';
}
} // namespace action_interruption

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
    collective::run();
    action_interruption::run();
    return true;
} catch (const std::exception& error) {
    static_cast<void>(allocation_failure::disarm());
    std::cerr << "service destination publication: " << error.what() << '\n';
    return false;
}
} // namespace rgn::test::service_destination_publication_contract

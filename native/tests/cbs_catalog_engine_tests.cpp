#include <rgn/engine/agents/navigation_navigator.h>
#include <rgn/engine/navigation_engine.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/motion/control/reservation/catalog/member_preparation.h>
#include <rgn/navigation/providers/volume_navigation_provider.h>
#include <rgn/planning/core/navigation_query_policy.h>
#include <rgn/world/geometry/trajectory_constraint.h>
#include <rgn/world/geometry/triangle_soup.h>
#include <rgn/world/volume/volume.h>

#include <array>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <exception>
#include <iostream>
#include <memory>
#include <new>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

#include "rgn/engine/navigation_engine_types.h"
#include "rgn/engine/routing/navigation_reservation_route_catalog.h"
#include "rgn/motion/control/movement_controller.h"
#include "rgn/motion/control/navigation_reservation_recovery.h"
#include "rgn/motion/trajectory/motion_plan.h"
#include "rgn/navigation/foundation/navigation_types.h"
#include "rgn/planning/coordination/navigation_reservations.h"
#include "rgn/planning/core/navigation_pathing_types.h"
#include "rgn/planning/core/query_options.h"

using namespace rgn;
namespace {
void require(bool ok, const char* message) {
    if (!ok)
        throw std::runtime_error(message);
}
struct ScriptedCatalogProducer {
    std::span<const motion_detail::CatalogRoutePreparation> script;
    std::vector<std::size_t> ordinals, grants;
    motion_detail::CatalogRoutePreparation prepare(std::size_t option, std::size_t remaining) {
        ordinals.push_back(option);
        grants.push_back(remaining);
        return script[option];
    }
};
static_assert(motion_detail::CatalogRouteProducer<ScriptedCatalogProducer>);

template <class Adapt>
void catalogPreparationSubstitution(Adapt adapt) {
    using Step = motion_detail::CatalogRoutePreparation;
    // The same protocol supports an owning fake and a borrowed callable adapter.
    // Observable order/grants are checked independently of route geometry.
    const std::array success{
        Step::retained(3), Step::skipped(), Step::retained(2), Step::complete()};
    ScriptedCatalogProducer producerScript{success, {}, {}};
    auto&& producer = adapt(producerScript);
    std::size_t remaining = 12;
    auto result = motion_detail::prepareCatalogMember(producer, success.size(), remaining);
    require(result.status == PathStatus::success && result.retainedRoutes == 2 && remaining == 7,
            "catalog member consumes retained logical points only");
    require(producerScript.ordinals == std::vector<std::size_t>{0, 1, 2, 3}
                && producerScript.grants == std::vector<std::size_t>{12, 9, 9, 7},
            "catalog alternatives preserve geometric ordinals and grant");
    const std::array second{Step::retained(2), Step::complete()};
    std::vector<std::size_t> grants;
    auto borrowed =
        motion_detail::CatalogRouteCallbacks{[&](std::size_t option, std::size_t grant) {
            grants.push_back(grant);
            return second[option];
        }};
    result = motion_detail::prepareCatalogMember(borrowed, second.size(), remaining);
    require(result.status == PathStatus::success && remaining == 5
                && grants == std::vector<std::size_t>{7, 5},
            "substitute producer shares the cohort grant across members");
}
template <class Adapt>
void catalogPreparationRefusals(Adapt adapt) {
    using Step = motion_detail::CatalogRoutePreparation;
    // Every refusal is terminal, including optional quota exhaustion; no fallback.
    for (const auto status : {PathStatus::noPath,
                              PathStatus::budgetExceeded,
                              PathStatus::cancelled,
                              PathStatus::timedOut,
                              PathStatus::staleVolume,
                              PathStatus::invalidRequest}) {
        const std::array failed{Step::retained(3), Step::refused(status), Step::retained(2)};
        ScriptedCatalogProducer refusingScript{failed, {}, {}};
        auto&& refusing = adapt(refusingScript);
        std::size_t grant = 12;
        const auto refused = motion_detail::prepareCatalogMember(refusing, failed.size(), grant);
        require(refused.status == status && refused.retainedRoutes == 1 && grant == 9
                    && refusingScript.ordinals == std::vector<std::size_t>{0, 1},
                "typed catalog refusal never advances or refunds work");
    }
}
template <class Adapt>
void catalogPreparationMissingBase(Adapt adapt) {
    using Step = motion_detail::CatalogRoutePreparation;
    for (const auto first :
         {Step::skipped(), Step::complete(), Step::refused(PathStatus::noPath)}) {
        const std::array missing{first, Step::retained(2)};
        ScriptedCatalogProducer noBaseScript{missing, {}, {}};
        auto&& noBase = adapt(noBaseScript);
        std::size_t grant = 12;
        const auto refused = motion_detail::prepareCatalogMember(noBase, missing.size(), grant);
        require(refused.status == PathStatus::noPath && refused.retainedRoutes == 0 && grant == 12
                    && noBaseScript.ordinals == std::vector<std::size_t>{0},
                "no alternative runs without a retained base");
    }
}
template <class Adapt>
void catalogPreparationQuota(Adapt adapt) {
    using Step = motion_detail::CatalogRoutePreparation;
    const std::array tooLarge{Step::retained(3), Step::retained(2)};
    ScriptedCatalogProducer limitedScript{tooLarge, {}, {}};
    auto&& limited = adapt(limitedScript);
    std::size_t grant = 4;
    const auto result = motion_detail::prepareCatalogMember(limited, tooLarge.size(), grant);
    require(result.status == PathStatus::budgetExceeded && result.retainedRoutes == 1 && grant == 1,
            "oversized producer result cannot underflow the shared grant");
}
template <class Adapt>
void catalogPreparationException(Adapt adapt) {
    using Step = motion_detail::CatalogRoutePreparation;
    std::size_t grant = 1;
    std::size_t calls{};
    auto throwingScript =
        motion_detail::CatalogRouteCallbacks{[&](std::size_t, std::size_t) -> Step {
            ++calls;
            throw std::bad_alloc{};
        }};
    auto&& throwing = adapt(throwingScript);
    bool propagated{};
    try {
        (void)motion_detail::prepareCatalogMember(throwing, 4, grant);
    } catch (const std::bad_alloc&) {
        propagated = true;
    }
    require(propagated && calls == 1 && grant == 1,
            "exceptions retain their owner boundary without replay or grant reset");
}
template <class Adapt>
void catalogPreparationContracts(Adapt adapt) {
    catalogPreparationSubstitution(adapt);
    catalogPreparationRefusals(adapt);
    catalogPreparationMissingBase(adapt);
    catalogPreparationQuota(adapt);
    catalogPreparationException(adapt);
}
class BodyWrappedConstraint final : public TrajectoryConstraint {
public:
    explicit BodyWrappedConstraint(MotionPlan plan) : plan_(std::move(plan)) {}
    TrajectoryConstraintStamp stamp() const override {
        auto result = plan_.constraint()->stamp();
        result.revision ^= 0x10000U;
        return result;
    }
    bool contains(Vec3 point) const override {
        return plan_.constraint()->contains(point);
    }
    bool permitsSegment(Vec3 from, Vec3 to, float radius) const override {
        return plan_.constraint()->permitsSegment(from, to, radius);
    }

private:
    MotionPlan plan_;
};
void wrappedProviderPolicy(const MotionPlan& original) {
    require(!original.path().topology.empty(), "catalog test retains provider topology");
    auto wrapped = MotionPlan::buildConstrained(original.path(),
                                                std::make_shared<BodyWrappedConstraint>(original),
                                                original.clearanceRadius());
    require(wrapped.constraint(), "physical wrapper retained");
    const auto options = makeReservationRouteCandidateQuery(
        wrapped, {}, 1, NavigationReservationRouteCatalogSettings{}.routes(4));
    require(options && options->policies.generic, "wrapped route candidate policy");
    bool excluded{}, cellExcluded{};
    for (const auto& span : wrapped.path().topology) {
        const auto& source = *span.geometry.snapshot;
        QueryPolicyContext context{source.domain,
                                   source.source,
                                   source.revision,
                                   source.referenceFrame,
                                   source.frameRevision};
        context.operation = QueryPolicyOperation::filter;
        context.defaultValue = 1;
        for (std::size_t i = span.firstPathPoint + 1; i <= span.lastPathPoint; ++i) {
            context.from = wrapped.path().points[i - 1].position;
            context.to = wrapped.path().points[i].position;
            if (options->policies.generic->evaluate(context) == 0) {
                excluded = true;
                auto otherGeneration = context;
                otherGeneration.revision ^= 0x10000U;
                require(options->policies.generic->evaluate(otherGeneration) == 1,
                        "candidate exclusion never leaks into another provider generation");
            }
        }
        // Search callbacks may represent a portal far from the excluded geometric patch.
        // A captured interior reference must still be rejected before reconstruction.
        context.from = context.to = wrapped.path().points.front().position;
        const auto cells = span.geometry.cells();
        for (const auto& cell : cells) {
            context.fromReference = cell.reference;
            context.toReference = 0;
            const auto fromResult = options->policies.generic->evaluate(context);
            context.fromReference = 0;
            context.toReference = cell.reference;
            require(options->policies.generic->evaluate(context) == fromResult,
                    "candidate excludes both directions of the captured cell");
            if (fromResult == 0) {
                cellExcluded = true;
                require(cell.reference != cells.front().reference
                            && cell.reference != cells.back().reference,
                        "candidate preserves endpoint cells");
                auto otherGeneration = context;
                otherGeneration.revision ^= 0x10000U;
                require(options->policies.generic->evaluate(otherGeneration) == 1,
                        "cell exclusion is scoped to the captured generation");
            }
        }
    }
    require(excluded,
            "candidate filters actual provider generation despite physical stamp wrapper");
    require(cellExcluded, "candidate excludes an interior fine cell before path reconstruction");
}

void providerProvenance() {
    const auto built = Volume::empty({{0, 0, 0}, {8, 8, 8}}, {1, 0, 512});
    require(bool(built), "provider provenance volume");
    require(built.volume->setOccupied(Int3{3, 3, 3}, true), "provider provenance blocked chord");
    VolumeNavigationProvider provider(built.volume);
    QueryOptions query;
    query.postProcessing.corridor(512);
    const auto route = provider.findPath({1.5F, 3.5F, 3.5F}, {6.5F, 3.5F, 3.5F}, query);
    require(route.status == PathStatus::success, "provider provenance route query");
    const auto constraint = provider.captureMotionConstraint(route.path);
    require(bool(constraint), "provider provenance captured constraint");
    const auto plan = MotionPlan::buildConstrained(route.path, constraint, .1F);
    require(bool(plan.constraint()), "provider provenance physical plan");
    wrappedProviderPolicy(plan);
}
struct CatalogPublicationWitness {
    NavigationReservationInfo info;
    std::vector<NavigationMoveRequestId> requests;
    std::vector<MotionPlan> plans;
    std::vector<std::vector<NavigationReservationSample>> samples;

    CatalogPublicationWitness(NavigationEngine& engine,
                              const NavigationReservations& table,
                              std::span<const NavigationEngineAgentHandle> handles,
                              std::span<const NavigationMotionSchedule> schedules)
        : info(table.info()), samples(handles.size()) {
        for (std::size_t i = 0; i < handles.size(); ++i) {
            requests.push_back(engine.status(handles[i]).request);
            plans.push_back(*engine.motionPlan(handles[i]));
            for (const auto& point : schedules[i].points)
                samples[i].push_back(table.sample(info.revision, i + 1, point.seconds));
        }
    }
    void unchanged(NavigationEngine& engine,
                   const NavigationReservations& table,
                   std::span<const NavigationEngineAgentHandle> handles,
                   std::span<const NavigationMotionSchedule> schedules) const {
        const auto actual = table.info();
        require(actual.revision == info.revision && actual.seconds == info.seconds
                    && actual.agents == info.agents && actual.points == info.points,
                "workspace refusal preserves published table metadata");
        for (std::size_t i = 0; i < handles.size(); ++i) {
            require(engine.status(handles[i]).request == requests[i]
                        && engine.motionPlan(handles[i])->constraint() == plans[i].constraint(),
                    "workspace refusal preserves request and installed physical plan");
            verifySamples(table, i, schedules[i].points);
        }
    }
    void verifySamples(const NavigationReservations& table,
                       std::size_t member,
                       std::span<const NavigationTimedPoint> points) const {
        for (std::size_t i = 0; i < points.size(); ++i) {
            const auto actual = table.sample(info.revision, member + 1, points[i].seconds);
            const auto& expected = samples[member][i];
            require(actual.status == expected.status && actual.position == expected.position
                        && actual.velocity == expected.velocity
                        && actual.nextSeconds == expected.nextSeconds
                        && actual.radius == expected.radius,
                    "workspace refusal preserves every old schedule knot sample");
        }
    }
};

void catalogWorkspaceRefusals(
    NavigationEngine& engine,
    NavigationReservations& table,
    std::span<const NavigationEngineAgentHandle> handles,
    std::span<const NavigationReservationObservation<NavigationEngineAgentHandle>> observations,
    std::span<const Vec3> goals,
    const NavigationReservationRecoverySettings& recovery,
    const NavigationReservationRouteCatalogResult& accepted) {
    const CatalogPublicationWitness witness(
        engine, table, handles, accepted.catalog.recovery.schedules);
    const auto peak = accepted.peakRetainedPreparationBytes;
    require(peak > 4, "public preparation receipt provides a nontrivial quota reference");
    std::size_t partial{};
    for (const bool shared : {false, true}) {
        const auto ledger = shared ? std::make_shared<RetainedMemoryBudget>(
                                         NavigationReservationRouteCatalogSettings{}.maximumBytes)
                                   : nullptr;
        auto settings = recovery;
        settings.cbsSettings.memory(ledger);
        for (const auto bytes : {std::size_t{1}, peak / 4, peak / 2, peak / 4 * 3}) {
            const auto refused = engine.navigateReservationCatalog(
                table,
                observations,
                goals,
                NavigationReservationRouteCatalogSettings{}.routes(4).radius(1).bytes(bytes),
                settings);
            require(refused.catalog.recovery.status == PathStatus::budgetExceeded
                        && refused.catalog.recovery.schedules.empty(),
                    "workspace resource exhaustion exposes no partial publication");
            partial += static_cast<std::size_t>(refused.preparedRoutes > 0);
            require(!ledger || ledger->used() == 0,
                    "workspace releases shared leases after every refusal");
            witness.unchanged(engine, table, handles, accepted.catalog.recovery.schedules);
        }
    }
    require(partial > 0, "resource campaign reaches prepared private routes before refusing");
}
void execute(bool reverse) {
    NavigationEngine engine;
    require(bool(engine.buildVolume(TriangleSoup{}, {{-12, -12, -4}, {12, 12, 4}})),
            "native catalog volume");
    auto table = std::make_shared<NavigationReservations>(
        NavigationReservationSettings{}.agents(8).points(65536).delayStep(.125).delaySteps(128));
    require(table->advance(1, 0) == ReservationStatus::success, "native catalog clock");
    const float sign = reverse ? -1.F : 1.F;
    const std::array starts{Vec3{-6 * sign, 0, 0}, Vec3{0, -6 * sign, 0}};
    const std::array goals{Vec3{6 * sign, 0, 0}, Vec3{0, 6 * sign, 0}};
    std::array<NavigationEngineAgentHandle, 2> handles;
    std::array<MovementState, 2> states;
    std::array<NavigationReservationObservation<NavigationEngineAgentHandle>, 2> observations;
    for (std::size_t a = 0; a < 2; ++a) {
        const auto body = NavigationReservationExecution{}.source(table).owner(1, a + 1).body(.3F);
        auto handle = engine.agent([&](auto& actor) {
            actor.flight().radius(.2F).height(.4F).speed(a == 0 ? 2.F : 3.F).reservations(body);
        });
        require(bool(handle), "individual catalog profile");
        handles[a] = *handle;
        states[a].position = starts[a];
        observations[a] = {*handle, states[a]};
    }
    auto recovery = NavigationReservationRecoverySettings{}
                        .cbs(NavigationReservationCbsSettings{}.expansions(8000000))
                        .step(.03125F)
                        .steps(8192)
                        .points(65536)
                        .delay()
                        .margin(.01F);
    const auto refused =
        engine.navigateReservationCatalog(*table,
                                          observations,
                                          goals,
                                          NavigationReservationRouteCatalogSettings{}.bytes(1),
                                          recovery);
    require(refused.catalog.recovery.status == PathStatus::budgetExceeded
                && table->info().agents == 0 && engine.status(handles[0]).request == 0
                && engine.status(handles[1]).request == 0,
            "preparation quota preserves requests and table");
    for (const bool timeout : {false, true}) {
        auto bounded = recovery;
        QueryControl control;
        if (timeout)
            control.deadline = std::chrono::steady_clock::now() - std::chrono::seconds(1);
        else
            control.cancellationFlag = std::make_shared<std::atomic_bool>(true);
        bounded.cbsSettings.control(control);
        const auto interrupted = engine.navigateReservationCatalog(
            *table, observations, goals, NavigationReservationRouteCatalogSettings{}, bounded);
        require(interrupted.catalog.recovery.status
                        == (timeout ? PathStatus::timedOut : PathStatus::cancelled)
                    && interrupted.fineQueries == 0 && interrupted.preparedRoutes == 0
                    && table->info().agents == 0 && engine.status(handles[0]).request == 0
                    && engine.status(handles[1]).request == 0,
                "CBS group control refuses preparation before queries or publication");
    }
    const auto unsupported = engine.navigateReservationCatalog(
        *table,
        observations,
        goals,
        NavigationReservationRouteCatalogSettings{}.strategy(
            NavigationReservationRouteAlgorithm::arrivalSubregions),
        recovery);
    require(unsupported.catalog.recovery.status == PathStatus::invalidRequest
                && table->info().agents == 0 && engine.status(handles[0]).request == 0,
            "Ground subset capability refuses Volume before publication");
    const auto accepted = engine.navigateReservationCatalog(
        *table,
        observations,
        goals,
        NavigationReservationRouteCatalogSettings{}.routes(4).radius(1),
        recovery);
    if (accepted.catalog.recovery.status != PathStatus::success)
        std::cerr << "catalog status=" << static_cast<int>(accepted.catalog.recovery.status)
                  << " failed=" << accepted.catalog.recovery.failedAgent
                  << " fine=" << accepted.fineQueries << " prepared=" << accepted.preparedRoutes
                  << '\n';
    require(accepted.catalog.recovery.status == PathStatus::success,
            "fine native catalog publication");
    require(accepted.fineQueries == 8 && accepted.preparedRoutes > 2
                && accepted.catalog.selectedRoutes.size() == 2
                && accepted.peakRetainedPreparationBytes > 0,
            "actual native alternatives and selection metrics");
    catalogWorkspaceRefusals(engine, *table, handles, observations, goals, recovery, accepted);
    std::array<MotionPlan, 2> plans;
    for (std::size_t a = 0; a < 2; ++a) {
        auto plan = engine.motionPlan(handles[a]);
        require(plan && plan->constraint(), "selected certified plan installed");
        plans[a] = *plan;
    }
    constexpr float dt = .03125F;
    std::array<bool, 2> arrived{};
    for (std::size_t frame = 0; frame < 8192; ++frame) {
        const double time = static_cast<double>(frame) * static_cast<double>(dt);
        require(table->advance(1, time) == ReservationStatus::success, "catalog playback clock");
        for (std::size_t a = 0; a < 2; ++a) {
            if (arrived[a])
                continue;
            const Vec3 before = states[a].position;
            const auto command = engine.update(handles[a], states[a], dt);
            require(command.movement.valid, "selected controller executes exact admitted route");
            states[a].position += command.movement.desiredVelocity * dt;
            states[a].velocity = command.movement.desiredVelocity;
            states[a].acceleration = command.movement.desiredAcceleration;
            states[a].forward = command.movement.desiredForward;
            states[a].up = command.movement.desiredUp;
            require(plans[a].constraint()->contains(states[a].position)
                        && plans[a].constraint()->permitsSegment(
                            before, states[a].position, plans[a].clearanceRadius()),
                    "catalog executed chord remains in native geometry");
            require(table->checkStep(1,
                                     a + 1,
                                     .3F,
                                     {before, time},
                                     {states[a].position, time + static_cast<double>(dt)})
                            .status
                        == ReservationStatus::success,
                    "catalog actual physical separation");
            if (command.state == NavigationEngineAgentState::succeeded)
                arrived[a] = true;
        }
        if (arrived[0] && arrived[1])
            break;
    }
    require(arrived[0] && arrived[1], "catalog profiles arrive");
    std::cout << "engine catalog reverse=" << reverse << " queries=" << accepted.fineQueries
              << " prepared=" << accepted.preparedRoutes
              << " cost=" << accepted.catalog.metrics.totalArrivalSeconds << '\n';
}
} // namespace
int main() {
    try {
        const auto direct = [](auto& script) -> auto& { return script; };
        const auto borrowed = [](auto& script) {
            return motion_detail::CatalogRouteCallbacks{
                [&script](std::size_t option, std::size_t grant) {
                    return script.prepare(option, grant);
                }};
        };
        catalogPreparationContracts(direct);
        catalogPreparationContracts(borrowed);
        providerProvenance();
        execute(false);
        execute(true);
        return 0;
    } catch (const std::exception& failure) {
        std::cerr << failure.what() << '\n';
        return 1;
    }
}

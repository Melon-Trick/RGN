#include <rgn/engine/navigation_engine.h>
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
#include <stdexcept>
#include <utility>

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
        providerProvenance();
        execute(false);
        execute(true);
        return 0;
    } catch (const std::exception& failure) {
        std::cerr << failure.what() << '\n';
        return 1;
    }
}

#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/motion/control/navigation_cbs_reservations.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <numeric>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "../../tools/scene/obj_mesh.h"
#include "beyond_the_stars/engine/navigation_engine_settings.h"
#include "beyond_the_stars/engine/navigation_engine_types.h"
#include "beyond_the_stars/motion/control/movement_controller.h"
#include "beyond_the_stars/motion/control/navigation_motion_schedule.h"
#include "beyond_the_stars/motion/control/navigation_reservation_recovery.h"
#include "beyond_the_stars/motion/trajectory/motion_plan.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/planning/coordination/navigation_reservations.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"

using namespace beyond_the_stars;
namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
constexpr float dt = .03125F;
constexpr std::size_t limit = 16384;
void diagnoseRollout(const MotionPlan& plan,
                     const NavigationAgentSettings& settings,
                     MovementState state,
                     const char* label) {
    MovementController controller(settings.profile(), settings.tracking);
    if (!controller.setMotionPlan(plan)) {
        std::cerr << "diagnostic invalid plan " << label << '\n';
        return;
    }
    const auto vec = [](Vec3 value) { std::cerr << value.x << ',' << value.y << ',' << value.z; };
    for (std::size_t frame = 0; frame < limit; ++frame) {
        const auto command = controller.update(state, dt);
        if (!command.valid) {
            std::cerr << std::setprecision(17) << "rollout rejected label=" << label
                      << " frame=" << frame << " dt=" << dt
                      << " maxSpeed=" << settings.motion.maximumSpeed
                      << " maxAcc=" << settings.motion.maximumAcceleration
                      << " maxDecel=" << settings.motion.maximumDeceleration
                      << " maxJerk=" << settings.motion.maximumJerk << " p=";
            vec(state.position);
            std::cerr << " v=";
            vec(state.velocity);
            std::cerr << " a=";
            vec(state.acceleration);
            std::cerr << '\n';
            return;
        }
        state.position += command.desiredVelocity * dt;
        state.velocity = command.desiredVelocity;
        state.acceleration = command.desiredAcceleration;
        state.forward = command.desiredForward;
        state.up = command.desiredUp;
        if (command.reachedPathEnd && state.velocity == Vec3{} && state.acceleration == Vec3{})
            return;
    }
    std::cerr << "diagnostic horizon " << label << '\n';
}
Vec3 along(const NavigationMotionSchedule& schedule, double fraction) {
    double total{};
    for (std::size_t i = 1; i < schedule.points.size(); ++i)
        total += static_cast<double>(
            distance(schedule.points[i - 1].position, schedule.points[i].position));
    double remaining = total * fraction;
    for (std::size_t i = 1; i < schedule.points.size(); ++i) {
        remaining -= static_cast<double>(
            distance(schedule.points[i - 1].position, schedule.points[i].position));
        if (remaining <= 0)
            return schedule.points[i].position;
    }
    return schedule.points.back().position;
}
void execute(const std::shared_ptr<GroundNavigationProvider>& provider,
             Vec3 start,
             Vec3 goal,
             int phase,
             int direction,
             std::ostream& csv,
             std::size_t count = 2,
             bool catalog = false) {
    NavigationEngine engine;
    require(bool(engine.registerProvider(provider)), "corpus provider registration");
    NavigationAgentSettings baselineBody;
    baselineBody.domains = {provider->domain()};
    baselineBody.body.radius = .1F;
    const auto baseline = engine.createAgent(baselineBody);
    require(bool(baseline), "baseline agent");
    require(engine.navigate(*baseline, start, goal).pathStatus == PathStatus::success,
            "retained corpus route");
    const auto original = engine.route(*baseline);
    require(original && !original->path.points.empty(), "projected route");
    require(!original->path.topology.empty(), "captured provider provenance");
    for (const auto& span : original->path.topology)
        require(span.geometry.snapshot && span.geometry.snapshot->revision == provider->revision(),
                "Ground corridor captures the actual provider query revision");
    MovementState initial;
    initial.position = original->path.points.front().position;
    const auto reference = engine.reservationTrajectory(
        *baseline, initial, NavigationMotionScheduleSettings{}.step(dt).steps(limit).hold(1));
    if (reference.status != PathStatus::success) {
        const auto plan = engine.motionPlan(*baseline);
        if (plan)
            diagnoseRollout(*plan, baselineBody, initial, "baseline");
    }
    require(reference.status == PathStatus::success, "retained physical corpus forecast");
    require(engine.destroyAgent(*baseline), "baseline release");
    auto table =
        std::make_shared<NavigationReservations>(NavigationReservationSettings{}
                                                     .agents(std::max(std::size_t{8}, count + 1))
                                                     .points(131072)
                                                     .delayStep(.125)
                                                     .delaySteps(1024));
    require(table->advance(1, 0) == ReservationStatus::success, "corpus clock");
    std::vector<Vec3> starts(count), goals(count);
    for (std::size_t a = 0; a < count; ++a) {
        const double portion = static_cast<double>(a) / static_cast<double>(count - 1);
        const double offset = (count > 4 ? .4 : .2) * portion;
        starts[a] = along(reference, (count > 4 ? .05 : .2) + offset);
        goals[a] = count > 4        ? along(reference, .55 + offset)
                   : a + 1 == count ? reference.terminal.position
                                    : along(reference, .8 + offset);
    }
    for (std::size_t a = 0; a < count; ++a)
        for (std::size_t b = a + 1; b < count; ++b)
            require(distance(starts[a], starts[b]) > .42F && distance(goals[a], goals[b]) > .42F,
                    "large-corpus endpoints are initially distinct physical places");
    const Vec3 third = reference.points.front().position;
    const std::array obstacle{NavigationTimedPoint{third, 0}, NavigationTimedPoint{third, 1024}};
    require(table->reserve(1, 99, .2F, obstacle).status == ReservationStatus::success,
            "third supported occupant");
    std::vector<NavigationEngineAgentHandle> handles(count);
    std::vector<MovementState> states(count);
    std::vector<NavigationPreparedReservation> prepared(count);
    std::vector<NavigationReservationObservation<NavigationEngineAgentHandle>> observations(count);
    std::vector<MotionPlan> plans(count);
    for (std::size_t a = 0; a < handles.size(); ++a) {
        NavigationAgentSettings body;
        body.domains = {provider->domain()};
        body.body.radius = .1F;
        body.motion.maximumSpeed = a < count / 2 ? 2.5F : 1.5F;
        const auto handle = engine.createAgent(body);
        require(bool(handle), "physical profile");
        handles[a] = *handle;
        prepared[a].execution.source(table).owner(1, a + 1).body(.2F);
        require(engine.setReservationExecution(*handle, prepared[a].execution), "reserved profile");
        require(engine.navigate(*handle, starts[a], goals[a]).pathStatus == PathStatus::success,
                "profile-aware corpus subroute");
        const auto route = engine.route(*handle);
        states[a].position = route->path.points.front().position;
        observations[a] = {*handle, states[a]};
        prepared[a].observed = states[a];
        prepared[a].canWait = true;
        prepared[a].schedule = engine.reservationTrajectory(
            *handle, states[a], NavigationMotionScheduleSettings{}.step(dt).steps(limit).hold(1));
        if (prepared[a].schedule.status != PathStatus::success) {
            const auto plan = engine.motionPlan(*handle);
            if (plan)
                diagnoseRollout(*plan, body, states[a], a == 0 ? "profile0" : "profile1");
        }
        require(prepared[a].schedule.status == PathStatus::success, "per-profile full forecast");
        const auto plan = engine.motionPlan(*handle);
        require(plan && plan->constraint(), "retained support constraint");
        plans[a] = *plan;
    }
    const auto recovery = NavigationReservationRecoverySettings{}
                              .cbs(NavigationReservationCbsSettings{}.expansions(16000000))
                              .step(dt)
                              .steps(limit)
                              .points(131072)
                              .margin(.01F)
                              .delay()
                              .hold(1);
    const auto refused = publishCbsMotionReservations(
        *table, prepared, recovery, NavigationReservationCbsSettings{}.bytes(1));
    require(refused.status == PathStatus::budgetExceeded && table->info().agents == 1,
            "external quota refusal preserves third occupant");
    const auto preview =
        previewCbsMotionReservations(*table, prepared, recovery, recovery.cbsSettings);
    if (catalog) {
        require(table->info().agents == 1
                    && (preview.status == PathStatus::success
                        || preview.status == PathStatus::noPath
                        || preview.status == PathStatus::budgetExceeded),
                "external fixed-route reference remains pure and explicitly bounded");
        std::cout << "external fixed reference count=" << count
                  << " status=" << static_cast<int>(preview.status) << '\n';
    } else
        require(preview.status == PathStatus::success && table->info().agents == 1,
                "external preview pure");
    NavigationReservationRecovery published;
    if (catalog) {
        const auto rejected = engine.replanReservationCatalog(
            *table, observations, NavigationReservationRouteCatalogSettings{}.bytes(1), recovery);
        require(rejected.catalog.recovery.status == PathStatus::budgetExceeded
                    && table->info().agents == 1,
                "external catalog quota preserves third occupant");
        auto horizon = recovery;
        horizon.steps(1);
        const auto shortForecast = engine.replanReservationCatalog(
            *table, observations, NavigationReservationRouteCatalogSettings{}, horizon);
        require(shortForecast.catalog.recovery.status == PathStatus::budgetExceeded
                    && table->info().agents == 1,
                "external catalog horizon preserves third occupant");
        for (std::size_t a = 0; a < count; ++a) {
            const auto plan = engine.motionPlan(handles[a]);
            require(plan
                        && std::ranges::equal(plan->path().points,
                                              plans[a].path().points,
                                              {},
                                              &PathPoint::position,
                                              &PathPoint::position),
                    "refused preparation preserves every installed physical route");
        }
        auto selected = engine.replanReservationCatalog(
            *table, observations, NavigationReservationRouteCatalogSettings{}.routes(4), recovery);
        std::cout << "external catalog count=" << count
                  << " status=" << static_cast<int>(selected.catalog.recovery.status)
                  << " queries=" << selected.fineQueries << " prepared=" << selected.preparedRoutes
                  << " admissions=" << selected.catalog.metrics.highLevelAdmissions
                  << " expansions=" << selected.catalog.metrics.expansions
                  << " conflicts=" << selected.catalog.metrics.conflictWitnesses
                  << " preparation_bytes=" << selected.peakRetainedPreparationBytes
                  << " search_bytes=" << selected.catalog.metrics.peakAdmittedBytes
                  << " predicted_cost=" << selected.catalog.metrics.totalArrivalSeconds << '\n';
        require(selected.catalog.selectedRoutes.size() == count && selected.fineQueries > count,
                "external native fine catalog selected every profile");
        if (count >= 8)
            require(selected.catalog.metrics.conflictWitnesses > 0
                        && selected.catalog.metrics.highLevelAdmissions > 1,
                    "large physical group exercises actual conflicts and CBS branching");
        published = std::move(selected.catalog.recovery);
        for (std::size_t a = 0; a < count; ++a) {
            auto plan = engine.motionPlan(handles[a]);
            require(plan && plan->constraint(), "external selected physical constraint installed");
            plans[a] = *plan;
        }
    } else
        published = engine.recoverReservations(*table, observations, recovery);
    require(published.status == PathStatus::success && table->info().agents == count + 1,
            "external group CBS admission");
    std::vector<bool> arrived(count);
    std::vector<double> arrivals(count);
    double minimumSeparation = 1.0e30;
    for (std::size_t frame = 0; frame < limit; ++frame) {
        const double time = static_cast<double>(frame) * static_cast<double>(dt);
        require(table->advance(1, time) == ReservationStatus::success, "execution clock");
        for (std::size_t a = 0; a < handles.size(); ++a) {
            if (arrived[a])
                continue;
            const Vec3 previous = states[a].position;
            const auto out = engine.update(handles[a], states[a], dt);
            require(out.movement.valid, "CBS corpus schedule remains executable");
            states[a].position += out.movement.desiredVelocity * dt;
            states[a].velocity = out.movement.desiredVelocity;
            states[a].acceleration = out.movement.desiredAcceleration;
            states[a].forward = out.movement.desiredForward;
            states[a].up = out.movement.desiredUp;
            require(plans[a].constraint()->contains(states[a].position)
                        && plans[a].constraint()->permitsSegment(
                            previous, states[a].position, plans[a].clearanceRadius()),
                    "entire executed corpus chord has support");
            if (states[a].velocity.length() > (a < count / 2 ? 2.5F : 1.5F) + .0001F)
                std::cerr << std::setprecision(12) << "speed phase=" << phase
                          << " direction=" << direction << " agent=" << a << " frame=" << frame
                          << " dt=" << dt << " speed=" << states[a].velocity.length()
                          << " limit=" << (a < count / 2 ? 2.5F : 1.5F)
                          << " command_speed=" << out.movement.desiredSpeed
                          << " velocity=" << states[a].velocity.x << ',' << states[a].velocity.y
                          << ',' << states[a].velocity.z << '\n';
            require(states[a].velocity.length() <= (a < count / 2 ? 2.5F : 1.5F) + .0001F,
                    "individual speed envelope");
            require(table->checkStep(1,
                                     a + 1,
                                     .2F,
                                     {previous, time},
                                     {states[a].position, time + static_cast<double>(dt)})
                            .status
                        == ReservationStatus::success,
                    "executed physical segment separation");
            csv << catalog << ',' << count << ',' << phase << ',' << direction << ',' << a << ','
                << time + static_cast<double>(dt) << ',' << states[a].position.x << ','
                << states[a].position.y << ',' << states[a].position.z << ','
                << states[a].velocity.length() << '\n';
            if (out.state == NavigationEngineAgentState::succeeded) {
                arrived[a] = true;
                arrivals[a] = time + static_cast<double>(dt);
            }
        }
        for (std::size_t a = 0; a < count; ++a)
            for (std::size_t b = a + 1; b < count; ++b)
                minimumSeparation =
                    std::min(minimumSeparation,
                             static_cast<double>(distance(states[a].position, states[b].position)));
        require(minimumSeparation > .4, "observed bodies remain separated");
        require(table->sample(1, 99, time).position == third, "third occupant retained");
        if (std::ranges::all_of(arrived, [](bool value) { return value; }))
            break;
    }
    require(std::ranges::all_of(arrived, [](bool value) { return value; }),
            "all external physical arrivals");
    std::cout << "phase=" << phase << " direction=" << direction << " catalog=" << catalog
              << " arrivals=" << count
              << " cost=" << std::accumulate(arrivals.begin(), arrivals.end(), 0.)
              << " separation=" << minimumSeparation << '\n';
}
void run(const std::string& filename,
         std::size_t pairs,
         const std::string& output,
         std::size_t group) {
    auto mesh = bts_scene::readObj(filename);
    GroundBuildSettings build;
    build.cellSize = .3F;
    build.cellHeight = .2F;
    build.agentRadius = .6F;
    build.agentHeight = 2;
    build.maximumClimb = .9F;
    build.maximumJumpRise = 1.25F;
    build.maximumJumpDistance = 4;
    build.maximumFallDistance = 3;
    build.minimumRegionSize = 8;
    build.mergedRegionSize = 20;
    build.maximumGeneratedLinks = 0;
    build.maximumCellCount = 16000000;
    build.maximumPathPolygons = 8192;
    build.maximumStraightPathPoints = 8192;
    auto provider = std::make_shared<GroundNavigationProvider>();
    Vec3 start, goal, edit;
    std::ofstream csv(output);
    require(bool(csv), "corpus evidence output");
    csv << "catalog,group,phase,direction,agent,time,x,y,z,speed\n" << std::setprecision(12);
    std::uint64_t previousRevision{};
    for (int phase = 0; phase < 2; ++phase) {
        if (phase) {
            const auto removed = std::erase_if(mesh.triangles, [&](const Triangle& triangle) {
                const auto center = (triangle.a + triangle.b + triangle.c) * (1.F / 3.F);
                return std::abs(center.x - edit.x) < 3 && std::abs(center.y - edit.y) < 3;
            });
            require(removed > 0 && !mesh.triangles.empty(), "real edited support patch");
        }
        const auto built = provider->build(TriangleSoup(mesh.triangles), mesh.bounds, build);
        if (!built)
            throw std::runtime_error("external ground build: " + built.message);
        require(provider->revision() != previousRevision,
                "edited provider requires fresh generation");
        previousRevision = provider->revision();
        if (!phase) {
            std::vector<Vec3> centers;
            for (const auto& polygon : provider->debugSnapshot().polygons) {
                Vec3 center;
                for (std::size_t i = 0; i < polygon.vertexCount; ++i)
                    center += polygon.vertices[i];
                centers.push_back(center * (1.F / static_cast<float>(polygon.vertexCount)));
            }
            require(centers.size() > 2, "external support topology");
            edit = centers[centers.size() / 2];
            // NOLINTNEXTLINE(bugprone-random-generator-seed): retained corpus seed.
            std::mt19937 random(42);
            for (std::size_t i = 0; i < pairs; ++i) {
                start = centers[random() % centers.size()];
                goal = centers[random() % centers.size()];
            }
        }
        if (group) {
            execute(provider, start, goal, phase, 0, csv, group, true);
            execute(provider, goal, start, phase, 1, csv, group, true);
            continue;
        }
        execute(provider, start, goal, phase, 0, csv);
        execute(provider, goal, start, phase, 1, csv);
    }
}
} // namespace
int main(int argc, char** argv) {
    try {
        require(argc == 4 || argc == 5,
                "usage: cbs-physical-corpus mesh.obj queryPairs evidence.csv [catalogGroup]");
        const auto group = argc == 5 ? std::stoull(argv[4]) : 0;
        require(group == 0 || group == 2 || group == 4 || group == 8 || group == 16,
                "retained group sizes");
        run(argv[1], std::stoull(argv[2]), argv[3], group);
        return 0;
    } catch (const std::exception& failure) {
        std::cerr << failure.what() << '\n';
        return 1;
    }
}

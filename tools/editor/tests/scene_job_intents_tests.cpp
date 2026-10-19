#include <rgn/motion/avoidance/local_avoidance.h>
#include <rgn/motion/avoidance/prepared_avoidance_intents.h>
#include <rgn/navigation/foundation/navigation_domain.h>

#include <array>
#include <chrono>
#include <cstddef>
#include <exception>
#include <iostream>
#include <memory>
#include <optional>
#include <ratio>
#include <span>
#include <stdexcept>
#include <thread>

#include <rgn_editor/jobs/scene_job.h>
#include <rgn_editor/jobs/scene_preparation.h>
#include <rgn_editor/runner_intent_preparation.h>

#include "allocation_failure.h"
#include "rgn/framework/memory/retained_memory_budget.h"
#include "rgn/motion/avoidance/avoidance_motion.h"
#include "rgn/motion/avoidance/physical_avoidance_intents.h"
#include "rgn/motion/control/movement_controller.h"
#include "rgn/motion/trajectory/motion_plan.h"
#include "rgn/navigation/foundation/navigation_types.h"
#include "rgn/planning/core/navigation_pathing_types.h"
#include "rgn/world/geometry/trajectory_constraint.h"
#include "rgn_editor/runner.h"
#include "rgn_editor/scene/document.h"
using namespace rgn;
using namespace rgn_editor;
namespace {
void require(bool value, const char* why) {
    if (!value)
        throw std::runtime_error(why);
}
bool preservesInitialDecision(const AvoidanceIntentResult& ordinary,
                              const AvoidanceIntentResult& primed) {
    // Admission records provenance as well as the decision. A cold forecast and its
    // retained prepared equivalent both enter recovery; reactive/none must never become
    // recovery merely because a speculative candidate exists. This follows the existing
    // retainPreparedIntents contract and the native initial-prime regression.
    return ordinary.status == primed.status && ordinary.forecastStatus == primed.forecastStatus
           && (ordinary.admission == primed.admission
               || (ordinary.admission == AvoidanceAdmission::forecast
                   && primed.admission == AvoidanceAdmission::retainedForecast));
}
void initialDecisionContract() {
    constexpr std::array admissions{AvoidanceAdmission::none,
                                    AvoidanceAdmission::reactive,
                                    AvoidanceAdmission::forecast,
                                    AvoidanceAdmission::retainedForecast};
    constexpr bool expected[4][4]{{true, false, false, false},
                                  {false, true, false, false},
                                  {false, false, true, true},
                                  {false, false, false, true}};
    for (std::size_t cold = 0; cold < admissions.size(); ++cold)
        for (std::size_t warm = 0; warm < admissions.size(); ++warm) {
            AvoidanceIntentResult ordinary, primed;
            ordinary.status = primed.status = AvoidanceIntentStatus::success;
            ordinary.forecastStatus = primed.forecastStatus = PathStatus::success;
            ordinary.admission = admissions[cold];
            primed.admission = admissions[warm];
            require(preservesInitialDecision(ordinary, primed) == expected[cold][warm],
                    "initial decision distinguishes recovery from cache provenance");
            primed.status = AvoidanceIntentStatus::interrupted;
            require(!preservesInitialDecision(ordinary, primed),
                    "initial preparation cannot hide a changed intent status");
            primed.status = ordinary.status;
            primed.forecastStatus = PathStatus::budgetExceeded;
            require(!preservesInitialDecision(ordinary, primed),
                    "initial preparation cannot hide a changed forecast status");
        }
}
void replay(bool flight, AvoidanceForecastAlgorithm algorithm) {
    Document document;
    document.avoidanceIntents.settings.forecast(algorithm);
    document.procedural.terrain.amplitude = 0;
    document.generate();
    document.actors.assign(2, {});
    for (std::size_t i = 0; i < document.actors.size(); ++i) {
        auto& definition = document.actors[i];
        definition.start = {-4, i ? 2.F : -2.F, flight ? 4.F : 0.F};
        definition.goal = {4, i ? 2.F : -2.F, flight ? 4.F : 0.F};
        if (flight) {
            definition.navigationDomain = navigation_domains::volume;
            definition.profile.domains = {navigation_domains::volume};
        }
    }
    document.voxelSize = .5F;
    document.importedBounds = Aabb{{-16, -16, -2}, {16, 16, 14}};
    Runner unprimed;
    require(unprimed.rebuild(document) && !unprimed.report().failed(),
            "delivered nonprimed baseline rebuild");
    Runner headless;
    require(headless.rebuild(document) && !headless.report().failed(), "headless rebuild");
    const auto before = headless.actors().front().observedMovement();
    const auto prime = RunnerIntentPreparation::prepare(headless, document);
    std::cout << "prime status=" << static_cast<unsigned>(prime.status)
              << " forecast=" << static_cast<unsigned>(prime.forecastStatus)
              << " steps=" << prime.forecastSteps << '\n';
    require(prime.status == AvoidanceIntentStatus::success, "initial owned preparation");
    require(headless.seconds == 0
                && headless.actors().front().observedMovement().position == before.position
                && headless.actors().front().velocity == before.velocity
                && headless.actors().front().acceleration == before.acceleration
                && headless.actors().front().completedLegs == 0 && headless.report().steps == 0,
            "preparation does not publish/update body/events");
    SceneJob job;
    const auto start = std::chrono::steady_clock::now();
    require(job.build(document), "start scene worker");
    const auto submitted = std::chrono::steady_clock::now();
    std::optional<PreparedScene> ready;
    std::size_t heartbeats{};
    while (!(ready = job.poll())) {
        ++heartbeats;
        require(std::chrono::steady_clock::now() - start < std::chrono::seconds(30), "job timeout");
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    require(ready->runner && ready->error.empty() && ready->initialIntents
                && ready->initialIntents->status == AvoidanceIntentStatus::success,
            "worker owns captured preparation");
    require(heartbeats > 0, "owner remains polling while worker prepares");
    auto& ui = *ready->runner;
    require(ui.seconds == 0 && ui.actors().front().position == before.position
                && ui.report().steps == 0,
            "worker prime has no live step");
    for (int tick = 0; tick < 3000 && !headless.actors().front().parked; ++tick) {
        require(unprimed.step(document) && headless.step(document) && ui.step(document),
                "prepared and delivered group steps");
        for (std::size_t member = 0; member < document.actors.size(); ++member) {
            const auto& a = headless.actors()[member];
            const auto& b = ui.actors()[member];
            const auto& c = unprimed.actors()[member];
            require(a.position == b.position && a.velocity == b.velocity
                        && a.acceleration == b.acceleration && a.completedLegs == b.completedLegs,
                    "headless and SceneJob exact states");
            require(c.position == b.position && c.velocity == b.velocity
                        && c.acceleration == b.acceleration && c.completedLegs == b.completedLegs,
                    "unprimed delivered behavior matches prepared whole group");
        }
        if (tick == 0)
            require(preservesInitialDecision(unprimed.report().avoidanceIntents.last,
                                             ui.report().avoidanceIntents.last),
                    "initial prime preserves delivered recovery trigger");
    }
    require(unprimed.actors().front().parked && headless.actors().front().parked
                && ui.actors().front().parked,
            "both reach complete rest");
    std::cout << "flight=" << flight << " owner_heartbeats=" << heartbeats << " submit_ms="
              << std::chrono::duration<double, std::milli>(submitted - start).count()
              << " full_equivalence=1 unprimed_equivalence=1 members=2 seconds=" << ui.seconds
              << '\n';
}
void cancelledAndStaleJob() {
    Document document;
    document.procedural.terrain.amplitude = 0;
    document.generate();
    document.actors.resize(1);
    document.actors.front().start = {-4, 0, 0};
    document.actors.front().goal = {4, 0, 0};
    SceneJob job;
    require(job.build(document), "cancel fixture submission");
    const auto revision = document.revision;
    const auto cancellation = std::chrono::steady_clock::now();
    job.cancelPreparation();
    ++document.revision;
    std::optional<PreparedScene> ready;
    std::size_t polls{};
    while (!(ready = job.poll())) {
        ++polls;
        require(std::chrono::steady_clock::now() - cancellation < std::chrono::seconds(30),
                "cancelled job completion timeout");
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    require(ready->revision == revision && ready->revision != document.revision,
            "changed owner revision rejects stale prepared scene");
    require(ready->runner && ready->runner->seconds == 0 && ready->runner->report().steps == 0,
            "cancelled or stale scene cannot publish motion");
    require(ready->initialIntents
                && ready->initialIntents->status == AvoidanceIntentStatus::interrupted,
            "optional native preparation observes job cancellation");
    std::cout << "cancel_to_ready_ms="
              << std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now()
                                                           - cancellation)
                     .count()
              << " owner_polls=" << polls << " stale_publications=0\n";
}
class AllocationSupport final : public TrajectoryConstraint {
public:
    TrajectoryConstraintStamp stamp() const override {
        return {navigation_domains::volume, 91, 1};
    }
    bool contains(Vec3 point) const override {
        return point.finite();
    }
    bool permitsSegment(Vec3 a, Vec3 b, float radius) const override {
        return a.finite() && b.finite() && radius >= 0;
    }
};
void publicCaptureAllocationFailures() {
    AvoidanceSettings avoidance;
    avoidance.timeStep = 1.F / 60.F;
    LocalAvoidanceSystem system(avoidance);
    NavigationAgentProfile profile;
    profile.maximumSpeed = 2;
    profile.maximumAcceleration = 8;
    profile.maximumDeceleration = 8;
    profile.maximumJerk = 64;
    MovementController controller(profile);
    Path path;
    path.points = {{{0, 0, 0}}, {{3, 0, 0}}};
    auto support = std::make_shared<AllocationSupport>();
    require(controller.setMotionPlan(MotionPlan::buildConstrained(path, support, profile.radius)),
            "public capture path");
    MovementState state;
    const auto id = *system.addAgent(state.position);
    AvoidanceMotionSettings motion;
    motion.support(support, profile.radius);
    require(system.observeMotion(id, profile, state, motion), "public capture observation");
    const auto command = controller.update(state, avoidance.timeStep);
    require(command.valid && system.setPreferredVelocity(id, command.desiredVelocity),
            "public capture command");
    const AvoidanceMotionIntent source{id, &controller, 1};
    auto ledger = std::make_shared<RetainedMemoryBudget>(2ULL * 1024ULL * 1024ULL);
    AvoidanceIntentSettings settings;
    settings.execution.memoryBudget = ledger;
    bool reachedSuccess{};
    std::size_t failures{}, lastRefusedRetainedBytes{};
    for (std::size_t ordinal = 0; ordinal < 1000; ++ordinal) {
        allocation_failure::arm(ordinal);
        auto captured = system.captureIntents(std::span{&source, 1},
                                              settings,
                                              AvoidanceIntentCaptureStart::preparedCommand,
                                              AvoidanceIntentExecutionThread::owner);
        const bool injected = allocation_failure::disarm();
        if (!injected) {
            require(bool(captured.work), "uninjected public capture succeeds");
            captured.work.reset();
            reachedSuccess = true;
            break;
        }
        ++failures;
        require(!captured.work && captured.result.status == AvoidanceIntentStatus::budgetExhausted,
                "every capture allocation failure has typed refusal");
        require(ledger->used() == 0 && system.motionState(id)->position == state.position,
                "failed public wrapper or capture releases ledger without movement");
        lastRefusedRetainedBytes = captured.result.retainedBytes;
    }
    require(reachedSuccess && failures > 0 && lastRefusedRetainedBytes > 0 && ledger->used() == 0,
            "last scalar allocation is the admitted public wrapper after complete capture");
    std::cout << "capture_allocation_failures=" << failures
              << " wrapper_failure_covered=1 ledger_leaks=0\n";
}
} // namespace
int main() {
    try {
        initialDecisionContract();
        publicCaptureAllocationFailures();
        for (const auto algorithm :
             {AvoidanceForecastAlgorithm::destination, AvoidanceForecastAlgorithm::stopping}) {
            replay(false, algorithm);
            replay(true, algorithm);
        }
        cancelledAndStaleJob();
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}

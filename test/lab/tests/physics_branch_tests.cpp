#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/test_lab/terrain.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <exception>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>

#include "../src/physics/context.h"
#include "../src/physics/jolt_branch.h"
#include "../src/physics/jolt_context.h"
#include "support/world_inputs_contract.h"

// Jolt's prelude precedes its narrower headers.
// clang-format off
#include <Jolt/Jolt.h> // IWYU pragma: keep
// clang-format on
#include <Jolt/Math/Quat.h>
#include <Jolt/Physics/Body/Body.h>
#include <Jolt/Physics/Body/BodyInterface.h>
#include <Jolt/Physics/Body/BodyLock.h>
#include <Jolt/Physics/Body/MotionProperties.h>
#include <Jolt/Physics/EActivation.h>
#include <Jolt/Physics/StateRecorderImpl.h>

namespace {
using namespace rgn;
using namespace rgn::test_lab;
using namespace rgn::test_lab::physics_detail;
using test::requireInputs;
using test::sameInputState;
enum class Category {
    free,
    terrain,
    sleeping,
    obstacle,
    nonplanar
};
constexpr std::array categories{
    Category::free, Category::terrain, Category::sleeping, Category::obstacle, Category::nonplanar};
constexpr std::size_t payloadCapacity = 16384;
struct Counts {
    std::size_t cases{}, sourceSteps{}, predictedSteps{}, detachedSteps{}, contacts{}, slept{},
        warmupSteps{};
    std::size_t minimumBytes{std::numeric_limits<std::size_t>::max()}, maximumBytes{};
};

std::string solverState(const JoltPhysicsContext& source) {
    JPH::StateRecorderImpl recorder;
    source.physics.SaveState(recorder);
    return recorder.GetData();
}
bool sameReceipt(const PhysicsStepResult& a, const PhysicsStepResult& b) {
    return a.phase == b.phase && a.failure == b.failure && a.elapsedSeconds == b.elapsedSeconds
           && a.backendErrorBits == b.backendErrorBits
           && sameInputState(a.observation, b.observation);
}
std::unique_ptr<JoltPhysicsContext> worker(const Terrain& terrain, const Scenario& scenario) {
    auto result = std::make_unique<JoltPhysicsContext>();
    auto independent = scenario;
    independent.agent.mass *= 2;
    independent.agent.maximumAcceleration *= .5F;
    independent.obstacle.periodSeconds *= 1.25F;
    requireInputs(result->prepare(terrain, independent, {4, 4, 4}),
                  "independent worker explicitly provisioned");
    return result;
}
Scenario scenarioFor(Category category, float scale, float halfHeight, float dt) {
    auto scenario = test::inputFixture(scale);
    scenario.timeStep = dt;
    scenario.agent.halfHeight = halfHeight * scale;
    scenario.agent.mass = 3.25F * scale;
    scenario.agent.gravityFactor = category == Category::free ? 0.F : 1.F;
    scenario.terrain.amplitude = category == Category::nonplanar ? .25F * scale : 0;
    scenario.obstacle.center = Vec3{.3125F, 0, 0} * scale;
    scenario.obstacle.travelDistance = category == Category::obstacle ? .125F * scale : 0;
    if (category != Category::obstacle)
        scenario.obstacle.center = Vec3{6, 6, 0} * scale;
    return scenario;
}
void configureSource(JoltPhysicsContext& source) {
    auto& bodies = source.physics.GetBodyInterface();
    bodies.SetFriction(source.agentBody, .125F);
    bodies.SetRestitution(source.agentBody, .0625F);
    {
        const JPH::BodyLockWrite lock(source.physics.GetBodyLockInterface(), source.agentBody);
        requireInputs(lock.Succeeded(), "source body property writer serialized");
        auto* motion = lock.GetBody().GetMotionProperties();
        motion->SetLinearDamping(.125F);
        motion->SetInverseMass(
            std::nextafter(motion->GetInverseMass(), std::numeric_limits<float>::infinity()));
    }
    auto settings = source.physics.GetPhysicsSettings();
    ++settings.mNumPositionSteps;
    source.physics.SetPhysicsSettings(settings);
}
bool warmupReady(const PhysicsState& observed, Category category) {
    if (category == Category::sleeping)
        return !observed.active;
    if (category == Category::obstacle)
        return observed.obstacleContacts > 0;
    return observed.terrainContacts > 0;
}
float warmup(JoltPhysicsContext& source, Category category, float dt, Counts& count) {
    requireInputs(source.allowSleeping(category == Category::sleeping),
                  "explicit source sleep permission");
    float time{};
    const std::size_t steps = category == Category::free ? 0U : 4096U;
    for (std::size_t i = 0; i < steps; ++i) {
        requireInputs(stepPhysicsContext(source, {}, time, dt).succeeded(),
                      "source warmup is a real successful update");
        time += dt;
        ++count.warmupSteps;
        if (warmupReady(source.state, category))
            break;
    }
    if (category != Category::free)
        requireInputs(source.state.terrainContacts > 0 || source.state.obstacleContacts > 0,
                      "contact source is actually observed");
    if (category == Category::sleeping) {
        requireInputs(!source.state.active, "source really reaches solver-owned sleep");
        ++count.slept;
    }
    if (category == Category::obstacle)
        requireInputs(source.state.obstacleContacts > 0,
                      "moving-obstacle source really touched the body");
    if (source.state.terrainContacts > 0 || source.state.obstacleContacts > 0)
        ++count.contacts;
    return time;
}
void replayCase(Category category, float scale, float halfHeight, float dt, Counts& count) {
    RetainedMemoryBudget memory{sizeof(JoltPhysicsBranch) + payloadCapacity};
    PhysicsBranchWork work{64};
    std::unique_ptr<JoltPhysicsBranch> branch;
    const std::array controls{
        Vec3{}, Vec3{scale, 0, 0}, Vec3{scale, 0, 0}, Vec3{0, -scale, 0}, Vec3{}, Vec3{}};
    std::array<PhysicsStepResult, controls.size()> predicted{};
    float captureTime{};
    {
        const auto scenario = scenarioFor(category, scale, halfHeight, dt);
        const Terrain terrain{scenario};
        JoltPhysicsContext source;
        const auto height = category == Category::free
                                ? 3 * scale
                                : terrain.height(0, 0) + scenario.agent.radius
                                      + scenario.agent.halfHeight + .25F * scale;
        requireInputs(source.prepare(terrain, scenario, {0, 0, height}),
                      "source context initialized");
        configureSource(source);
        captureTime = warmup(source, category, dt, count);
        const auto before = solverState(source);
        const auto observed = source.state;
        branch = std::make_unique<JoltPhysicsBranch>(
            worker(terrain, scenario), payloadCapacity, memory, work);
        requireInputs(branch->capture(source, captureTime) == PhysicsBranchFailure::none,
                      "bounded complete source capture");
        count.minimumBytes = std::min(count.minimumBytes, branch->snapshotBytes());
        count.maximumBytes = std::max(count.maximumBytes, branch->snapshotBytes());
        for (std::size_t repeat = 0; repeat < 2; ++repeat) {
            std::array<PhysicsStepResult, controls.size()> repeated{};
            auto& output = repeat == 0 ? predicted : repeated;
            const auto replay = replayPhysicsBranch(*branch, controls, dt, output);
            requireInputs(replay.succeeded && replay.written == controls.size(),
                          "shared replay uses only the owned worker");
            if (repeat != 0)
                for (std::size_t i = 0; i < controls.size(); ++i)
                    requireInputs(sameReceipt(predicted[i], repeated[i]),
                                  "repeated branch has exact source clock/state/contact facts");
            count.predictedSteps += replay.written;
        }
        requireInputs(solverState(source) == before && sameInputState(observed, source.state),
                      "capture and rollouts never advance or restore live source");
        float time = captureTime;
        for (std::size_t i = 0; i < controls.size(); ++i) {
            const auto actual = stepPhysicsContext(source, controls[i], time, dt);
            requireInputs(sameReceipt(actual, predicted[i]),
                          "complete forecast equals later actual physics values");
            time += dt;
            ++count.sourceSteps;
        }
    }
    std::array<PhysicsStepResult, controls.size()> detached{};
    const auto replay = replayPhysicsBranch(*branch, controls, dt, detached);
    requireInputs(replay.succeeded && replay.written == controls.size(),
                  "snapshot survives source bodies/terrain/scenario destruction");
    for (std::size_t i = 0; i < controls.size(); ++i)
        requireInputs(sameReceipt(predicted[i], detached[i]),
                      "detached source replays complete owned state");
    count.detachedSteps += replay.written;
    requireInputs(work.used() == 22 && memory.used() == sizeof(JoltPhysicsBranch) + payloadCapacity,
                  "restart never resets work or grows fixed capture storage");
    branch.reset();
    requireInputs(work.used() == 22 && memory.used() == 0,
                  "storage release refunds memory only, never work");
    ++count.cases;
}
enum class ReplayMode {
    ready,
    restartRefusal,
    stepRefusal,
    physicsRefusal,
    throws
};
struct ReplayProbe {
    ReplayMode mode;
    std::size_t restarts{}, steps{};
    PhysicsBranchFailure restart() {
        ++restarts;
        return mode == ReplayMode::restartRefusal ? PhysicsBranchFailure::workLimit
                                                  : PhysicsBranchFailure::none;
    }
    PhysicsBranchStep step(Vec3, float dt) {
        ++steps;
        if (steps == 2 && mode == ReplayMode::throws)
            throw std::runtime_error("replay fixture callback");
        if (steps == 2 && mode == ReplayMode::stepRefusal)
            return {PhysicsBranchFailure::workLimit, std::nullopt, 0};
        PhysicsStepResult result;
        result.phase = PhysicsStepPhase::completed;
        result.elapsedSeconds = static_cast<double>(dt);
        if (steps == 2 && mode == ReplayMode::physicsRefusal)
            result.failure = PhysicsStepFailure::backendUpdate;
        return {PhysicsBranchFailure::none, result, 0};
    }
};
static_assert(PhysicsBranchReplay<JoltPhysicsBranch> && PhysicsBranchReplay<ReplayProbe>);
void replayContracts() {
    const std::array controls{Vec3{}, Vec3{1, 0, 0}, Vec3{}};
    std::array<PhysicsStepResult, controls.size()> output{};
    ReplayProbe limited{ReplayMode::ready};
    const auto insufficient = replayPhysicsBranch(
        limited, controls, 1.F / 64, std::span<PhysicsStepResult>{output}.first(2));
    requireInputs(insufficient.failure == PhysicsBranchFailure::insufficientOutput
                      && limited.restarts == 0 && limited.steps == 0,
                  "caller output bound validated before any branch operation");
    for (auto mode : {ReplayMode::ready,
                      ReplayMode::restartRefusal,
                      ReplayMode::stepRefusal,
                      ReplayMode::physicsRefusal}) {
        ReplayProbe probe{mode};
        const auto result = replayPhysicsBranch(probe, controls, 1.F / 64, output);
        const auto expected =
            mode == ReplayMode::ready ? 3U : (mode == ReplayMode::restartRefusal ? 0U : 2U);
        requireInputs(probe.restarts == 1 && probe.steps == expected
                          && result.succeeded == (mode == ReplayMode::ready),
                      "shared replay stops once without retry or extra step");
        if (mode == ReplayMode::physicsRefusal)
            requireInputs(result.written == 2
                              && output[1].failure == PhysicsStepFailure::backendUpdate
                              && output[1].elapsedSeconds == 1.0 / 64,
                          "failed completed update remains an explicit consumed receipt");
    }
    ReplayProbe throwing{ReplayMode::throws};
    bool propagated{};
    try {
        (void)replayPhysicsBranch(throwing, controls, 1.F / 64, output);
    } catch (const std::runtime_error&) {
        propagated = true;
    }
    requireInputs(propagated && throwing.restarts == 1 && throwing.steps == 2,
                  "replay exception propagates once");
    std::cout << "branch_replay output_refusals=1 terminal_paths=4 exceptions=1\n";
}
void resourceContracts() {
    const auto scenario = scenarioFor(Category::free, 1, .5F, 1.F / 64);
    const Terrain terrain{scenario};
    JoltPhysicsContext source;
    requireInputs(source.prepare(terrain, scenario, {0, 0, 3}), "quota source initialized");
    const auto before = solverState(source);
    std::size_t bytes{};
    RetainedMemoryBudget memory{sizeof(JoltPhysicsBranch) + payloadCapacity};
    PhysicsBranchWork work{64};
    {
        JoltPhysicsBranch branch{worker(terrain, scenario), payloadCapacity, memory, work};
        requireInputs(branch.capture(source, 0) == PhysicsBranchFailure::none,
                      "size reference captured");
        bytes = branch.snapshotBytes();
    }
    for (auto capacity : {std::size_t{0}, bytes - 1, bytes}) {
        const auto used = work.used();
        JoltPhysicsBranch branch{worker(terrain, scenario), capacity, memory, work};
        const auto result = branch.capture(source, 0);
        requireInputs(result
                              == (capacity < bytes ? PhysicsBranchFailure::storageLimit
                                                   : PhysicsBranchFailure::none)
                          && work.used() == used + 1 && solverState(source) == before,
                      "zero/below/exact byte cap refuses without truncation or source mutation");
        if (capacity < bytes) {
            const auto charged = work.used();
            requireInputs(branch.restart() == PhysicsBranchFailure::poisoned
                              && branch.step({}, 1.F / 64).failure == PhysicsBranchFailure::poisoned
                              && branch.capture(source, 0) == PhysicsBranchFailure::poisoned
                              && work.used() == charged + 3,
                          "poisoned worker cannot masquerade as a restartable or captured source");
        }
    }
    bool memoryRefused{};
    try {
        RetainedMemoryBudget denied{sizeof(JoltPhysicsBranch) - 1};
        JoltPhysicsBranch branch{worker(terrain, scenario), 0, denied, work};
    } catch (const foundation_detail::MemoryBudgetExceeded&) {
        memoryRefused = true;
    }
    requireInputs(memoryRefused && memory.used() == 0,
                  "capture metadata admission is distinct from upstream allocation failure");
    {
        PhysicsBranchWork single{1};
        JoltPhysicsBranch branch{worker(terrain, scenario), payloadCapacity, memory, single};
        requireInputs(branch.capture(source, std::numeric_limits<float>::quiet_NaN())
                              == PhysicsBranchFailure::invalidClock
                          && single.used() == 1
                          && branch.capture(source, 0) == PhysicsBranchFailure::workLimit
                          && single.used() == 1,
                      "invalid attempt charged, no renewed operation quota");
    }
    {
        JoltPhysicsBranch branch{worker(terrain, scenario), payloadCapacity, memory, work};
        requireInputs(branch.step({}, 1.F / 64).failure == PhysicsBranchFailure::unavailableSnapshot
                          && branch.capture(source, 0) == PhysicsBranchFailure::none
                          && branch.capture(source, 0) == PhysicsBranchFailure::alreadyCaptured
                          && branch.restart() == PhysicsBranchFailure::none,
                      "one source per attempt, explicit restart required");
        const auto refused = branch.step({}, 0);
        requireInputs(
            refused.physics && refused.physics->failure == PhysicsStepFailure::invalidRequest
                && refused.physics->elapsedSeconds == 0
                && branch.step({}, 1.F / 64).failure == PhysicsBranchFailure::requiresRestart
                && branch.restart() == PhysicsBranchFailure::none,
            "actual refusal preserves its cause and requires explicit branch restart");
    }
    {
        JoltPhysicsBranch branch{worker(terrain, scenario), payloadCapacity, memory, work};
        requireInputs(branch.capture(source, std::numeric_limits<float>::max())
                              == PhysicsBranchFailure::none
                          && branch.restart() == PhysicsBranchFailure::none
                          && branch.step({}, 1).failure == PhysicsBranchFailure::invalidClock,
                      "unrepresentable clock advancement refuses without hidden clamping");
    }
    requireInputs(solverState(source) == before && memory.used() == 0,
                  "all rejected attempts leave source and released capture memory unchanged");
    std::cout << "branch_resources byte_caps=3 memory_refusals=1 work_caps=1 restart_paths=1 "
                 "clock_limits=1\n";
}
void maximumMassContract() {
    auto scenario = scenarioFor(Category::free, 1, .5F, 1.F / 64);
    const Terrain terrain{scenario};
    auto provided = worker(terrain, scenario);
    scenario.agent.mass = std::numeric_limits<float>::max();
    JoltPhysicsContext source;
    requireInputs(source.prepare(terrain, scenario, {0, 0, 3}),
                  "maximum finite configured actuator mass remains representable");
    RetainedMemoryBudget memory{sizeof(JoltPhysicsBranch) + payloadCapacity};
    PhysicsBranchWork work{8};
    JoltPhysicsBranch branch{std::move(provided), payloadCapacity, memory, work};
    requireInputs(
        branch.capture(source, 0) == PhysicsBranchFailure::none
            && branch.restart() == PhysicsBranchFailure::none,
        "configured mass seed avoids overflowing reciprocal reconstruction during body recreation");
    const auto predicted = branch.step({}, scenario.timeStep);
    const auto actual = stepPhysicsContext(source, {}, 0, scenario.timeStep);
    requireInputs(
        predicted.physics && sameReceipt(*predicted.physics, actual)
            && actual.failure == PhysicsStepFailure::unrepresentableForce
            && actual.elapsedSeconds == 0,
        "exact actual inverse mass and original physical refusal preserved at finite mass limit");
    std::cout << "branch_mass finite_max=1 original_refusals=1\n";
}
void sourceContracts() {
    const auto scenario = scenarioFor(Category::free, 1, .5F, 1.F / 64);
    const Terrain terrain{scenario};
    JoltPhysicsContext source;
    requireInputs(source.prepare(terrain, scenario, {0, 0, 3}),
                  "source identity fixture initialized");
    RetainedMemoryBudget memory{sizeof(JoltPhysicsBranch) + payloadCapacity};
    PhysicsBranchWork work{32};
    {
        auto owned = worker(terrain, scenario);
        const auto* alias = owned.get();
        JoltPhysicsBranch branch{std::move(owned), payloadCapacity, memory, work};
        requireInputs(branch.capture(*alias, 0) == PhysicsBranchFailure::sourceIsWorker,
                      "live source can never be this worker");
    }
    {
        JoltPhysicsBranch branch{worker(terrain, scenario), payloadCapacity, memory, work};
        source.physics.GetBodyInterface().SetPosition(
            source.agentBody, {0, 4, 0}, JPH::EActivation::DontActivate);
        requireInputs(branch.capture(source, 0) == PhysicsBranchFailure::staleObservation,
                      "unpublished changed body is not a valid observed source");
        source.observe();
        requireInputs(branch.capture(source, 0) == PhysicsBranchFailure::none,
                      "explicit current observation admits the actual changed source");
    }
    requireInputs(memory.used() == 0, "source validity checks retain no hidden storage");
    std::cout << "branch_source alias_refusals=1 stale_refusals=1 refreshed=1\n";
}
} // namespace

int main() {
    try {
        replayContracts();
        resourceContracts();
        sourceContracts();
        maximumMassContract();
        for (auto category : categories) {
            Counts count;
            for (float scale : {.5F, 1.F, 2.F})
                for (float halfHeight : {0.F, .5F})
                    for (float dt : {1.F / 128, 1.F / 64, 1.F / 32})
                        replayCase(category, scale, halfHeight, dt, count);
            std::cout << "branch_category=" << static_cast<int>(category)
                      << " cases=" << count.cases << " actual=" << count.sourceSteps
                      << " predicted=" << count.predictedSteps
                      << " detached=" << count.detachedSteps << " contacts=" << count.contacts
                      << " slept=" << count.slept << " warmup=" << count.warmupSteps
                      << " snapshot_min=" << count.minimumBytes
                      << " snapshot_max=" << count.maximumBytes << '\n';
            requireInputs(count.cases == 18 && count.sourceSteps == 108
                              && count.predictedSteps == 216 && count.detachedSteps == 108,
                          "complete five-category physical campaign executed");
        }
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

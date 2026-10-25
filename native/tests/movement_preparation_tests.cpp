#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/movement_prediction_mode.h>
#include <rgn/motion/control/movement_preparation.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/world/geometry/trajectory_constraint.h>
#include <rgn/world/geometry/trajectory_segment_query.h>

#include <array>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <functional>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string_view>
#include <utility>

namespace {
using namespace rgn;
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
class Source final : public TrajectoryConstraint, public ClassifiedTrajectoryQueries {
public:
    TrajectorySegmentStatus result{TrajectorySegmentStatus::permitted};
    mutable std::function<void()> callback;
    mutable std::size_t calls{};
    std::uint64_t revision{1};
    bool throws{};
    bool concurrentTrajectoryQueries() const noexcept override {
        return false;
    }
    TrajectoryConstraintStamp stamp() const override {
        return {navigation_domains::volume, 17, revision};
    }
    bool contains(Vec3 point) const override {
        return point.finite();
    }
    bool permitsSegment(Vec3 from, Vec3 to, float radius) const override {
        return classifySegment(from, to, radius) == TrajectorySegmentStatus::permitted;
    }
    TrajectorySegmentStatus classifySegment(Vec3, Vec3, float) const override {
        ++calls;
        if (callback) {
            auto work = std::exchange(callback, {});
            work();
        }
        if (throws)
            throw std::runtime_error("original preparation oracle exception");
        return result;
    }
};
MovementController makeController(std::shared_ptr<const TrajectoryConstraint> support,
                                  std::size_t count = 2,
                                  float length = 3.F) {
    Path path;
    for (std::size_t i = 0; i < count; ++i)
        path.points.push_back(
            {{length * static_cast<float>(i) / static_cast<float>(count - 1), 0, 0}});
    MotionPlanSettings settings;
    settings.smoothing.mode = SmoothingMode::linear;
    NavigationAgentProfile profile;
    profile.radius = .2F;
    profile.height = .4F;
    profile.maximumSpeed = 2;
    profile.maximumAcceleration = 8;
    profile.maximumDeceleration = 8;
    profile.maximumJerk = 64;
    MovementController controller(profile);
    require(controller.setMotionPlan(MotionPlan::buildConstrained(
                std::move(path), std::move(support), profile.radius, settings)),
            "source plan admitted");
    return controller;
}
constexpr std::array modes{MovementPredictionMode::tracking, MovementPredictionMode::brakingPrefix};
NavigationMotionScheduleSettings schedule() {
    NavigationMotionScheduleSettings settings;
    settings.timeStep = .05F;
    settings.maximumSteps = 2000;
    return settings;
}
void agreementAndRetention() {
    for (const auto mode : modes) {
        auto source = std::make_shared<Source>();
        auto controller = makeController(source);
        const auto path = controller.motionPlan()->sharedPath();
        QueryControl control;
        control.memoryBudget = std::make_shared<RetainedMemoryBudget>(65536);
        const std::array one{mode};
        auto result = prepareMovementController(controller, {}, one, schedule(), control);
        require(result && result.diagnostics().attempts == 1
                    && result.diagnostics().selected == mode,
                "caller order and first success are retained");
        require(result.controller()->motionPlan()->sharedPath() == path
                    && controller.motionPlan()->sharedPath() == path
                    && controller.predictionMode() == MovementPredictionMode::tracking,
                "shared source geometry and original mode remain untouched");
        const auto replay = buildMotionSchedule(*result.controller(), {}, schedule());
        require(replay.status == PathStatus::success && replay.points.size() == result.pointCount()
                    && replay.steps == result.forecastSteps()
                    && replay.terminal.position == result.terminal().position,
                "published controller is initial, not the advanced trial");
        for (std::size_t i = 0; i < replay.points.size(); ++i)
            require(result.point(i)->position == replay.points[i].position
                        && result.point(i)->seconds == replay.points[i].seconds,
                    "packed forecast preserves native point and clock bits");
        require(!result.point(result.pointCount()), "point range is checked");
        const auto used = control.memoryBudget->used();
        require(used > 0, "owned output remains admitted");
        auto alias = result;
        result = {};
        require(alias && control.memoryBudget->used() == used, "copies share admission");
        alias = {};
        require(control.memoryBudget->used() == 0,
                "last result destroys buffers before releasing charges");
    }
    auto source = std::make_shared<Source>();
    auto controller = makeController(source, 16384);
    QueryControl control;
    control.memoryBudget = std::make_shared<RetainedMemoryBudget>(32768);
    const auto result = prepareMovementController(controller, {}, modes, schedule(), control);
    require(result
                && result.controller()->motionPlan()->sharedPath()
                       == controller.motionPlan()->sharedPath(),
            "large route remains shared under a smaller preparation ledger");
}
void cumulativeStepsAndUnknowns() {
    auto support = std::make_shared<Source>();
    auto source = makeController(support);
    support->result = TrajectorySegmentStatus::rejected;
    auto settings = schedule();
    settings.maximumSteps = 2;
    auto result = prepareMovementController(source, {}, modes, settings);
    require(!result && result.diagnostics().status == MovementPreparationStatus::noPath
                && result.diagnostics().attempts == 2 && result.diagnostics().physicalSteps == 2,
            "completed geometric failures may try the next authorized mode with cumulative work");
    settings.maximumSteps = 1;
    result = prepareMovementController(source, {}, modes, settings);
    require(!result && result.diagnostics().status == MovementPreparationStatus::budgetExceeded
                && result.diagnostics().attempts == 1 && result.diagnostics().physicalSteps == 1,
            "a second mode never receives a fresh physical step quota");
    support->result = TrajectorySegmentStatus::unclassifiedRefusal;
    result = prepareMovementController(source, {}, modes, schedule());
    require(!result && result.diagnostics().status == MovementPreparationStatus::unclassifiedRefusal
                && result.diagnostics().attempts == 1,
            "unknown query refusal never authorizes another policy");
    require(!result.controller() && !result.pointCount(),
            "failure publishes no private controller or prefix");
}
void terminalReasons() {
    const std::array reasons{TrajectorySegmentStatus::invalidRequest,
                             TrajectorySegmentStatus::budgetExceeded,
                             TrajectorySegmentStatus::staleSource,
                             TrajectorySegmentStatus::cancelled,
                             TrajectorySegmentStatus::timedOut};
    for (const auto reason : reasons) {
        auto support = std::make_shared<Source>();
        auto source = makeController(support);
        support->result = reason;
        QueryControl control;
        control.memoryBudget = std::make_shared<RetainedMemoryBudget>(65536);
        auto result = prepareMovementController(source, {}, modes, schedule(), control);
        require(
            !result && result.diagnostics().refusal == reason && result.diagnostics().attempts == 1
                && result.diagnostics().physicalSteps == 1 && control.memoryBudget->used() == 0,
            "typed terminal refusal unwinds one charged command without retry or leaked output");
    }
    for (unsigned kind = 0; kind < 4; ++kind) {
        auto support = std::make_shared<Source>();
        auto source = makeController(support);
        QueryControl control;
        control.memoryBudget = std::make_shared<RetainedMemoryBudget>(65536);
        auto flag = std::make_shared<std::atomic_bool>(false);
        control.addRuntimeCancellationFlag(flag);
        support->callback = [&] {
            if (kind == 0)
                ++support->revision;
            else if (kind == 1)
                flag->store(true);
            else if (kind == 2)
                support->throws = true;
            else {
                control.runtimeCancellationFlags.clear();
                flag->store(true);
            }
        };
        try {
            auto result = prepareMovementController(source, {}, modes, schedule(), control);
            require(kind != 2 && !result && result.diagnostics().attempts == 1,
                    "callback-side mutation cannot publish");
            require(result.diagnostics().status
                        == (kind == 0 ? MovementPreparationStatus::staleSource
                                      : MovementPreparationStatus::cancelled),
                    "generation/cancellation are rechecked after callback");
        } catch (const std::runtime_error& error) {
            require(kind == 2
                        && std::string_view(error.what())
                               == "original preparation oracle exception",
                    "original host exception propagates");
        }
        require(control.memoryBudget->used() == 0,
                "foreign refusal releases every private payload");
    }
}
void frozenInputsAndPreflight() {
    auto support = std::make_shared<Source>();
    auto source = makeController(support);
    auto authorized = modes;
    QueryControl control;
    auto budget = std::make_shared<RetainedMemoryBudget>(65536);
    control.memoryBudget = budget;
    support->callback = [&] {
        // Fixed int32 enum permits this unknown identity; frozen inputs must ignore it.
        // NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange)
        authorized[0] = static_cast<MovementPredictionMode>(99);
        control.memoryBudget = std::make_shared<RetainedMemoryBudget>(0);
        control.deadline = std::chrono::steady_clock::now();
    };
    auto result = prepareMovementController(source, {}, authorized, schedule(), control);
    require(result && result.diagnostics().selected == modes[0] && budget->used() > 0
                && control.memoryBudget->used() == 0,
            "authorized order and ledger are pinned before oracle callbacks");
    result = {};
    require(budget->used() == 0, "pinned ledger is released independently of caller handles");
    support->calls = 0;
    auto flag = std::make_shared<std::atomic_bool>(true);
    control.cancellationFlag = flag;
    // Keep the unknown identity to verify cancellation before mode validation.
    // NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange)
    const std::array invalidModes{static_cast<MovementPredictionMode>(99)};
    result = prepareMovementController(source, {}, invalidModes, schedule(), control);
    require(result.diagnostics().status == MovementPreparationStatus::cancelled && !support->calls,
            "pre-cancelled preparation stops before iterating mode identities");
    result = prepareMovementController(source, {}, modes, schedule(), control);
    require(result.diagnostics().status == MovementPreparationStatus::cancelled && !support->calls,
            "pre-cancelled work queries no source");
    flag->store(false);
    control.deadline = std::chrono::steady_clock::now();
    result = prepareMovementController(source, {}, modes, schedule(), control);
    require(result.diagnostics().status == MovementPreparationStatus::timedOut && !support->calls,
            "expired deadline queries no source");
    control.deadline = std::chrono::steady_clock::time_point::max();
    result = prepareMovementController(source, {}, modes, schedule(), control);
    require(result.diagnostics().status == MovementPreparationStatus::budgetExceeded
                && !support->calls,
            "zero memory admits no callback or output");
}
void ownedBudgetRefusal() {
    auto support = std::make_shared<Source>();
    auto source = makeController(support, 2, 100);
    QueryControl control;
    control.memoryBudget = std::make_shared<RetainedMemoryBudget>(16384);
    const auto result = prepareMovementController(source, {}, modes, schedule(), control);
    require(!result && result.diagnostics().status == MovementPreparationStatus::budgetExceeded
                && result.diagnostics().attempts == 1 && result.diagnostics().physicalSteps > 0
                && result.diagnostics().physicalSteps < schedule().maximumSteps
                && !result.controller() && !result.pointCount()
                && control.memoryBudget->used() == 0,
            "forecast growth refusal discards the prefix, retains spent steps and forbids another "
            "mode");
}
} // namespace
int main() try {
    agreementAndRetention();
    cumulativeStepsAndUnknowns();
    terminalReasons();
    frozenInputsAndPreflight();
    ownedBudgetRefusal();
    std::cout << "Movement preparation ownership, controls, quotas and physical agreement passed\n";
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}

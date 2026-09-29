#include <beyond_the_stars/motion/control/moving_formation_failure.h>
#include <beyond_the_stars/motion/control/moving_formation_modes.h>
#include <beyond_the_stars/motion/control/moving_formation_work.h>
#include <beyond_the_stars/motion/control/moving_progress_execution.h>
#include <beyond_the_stars/motion/control/navigation_moving_formation.h>
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/coordination/navigation_formation.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_failure.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
namespace beyond_the_stars::moving_formation_detail {
namespace {
// This is a transaction on an unpublished, already certified result. Every track has
// the same point count. Failed scratch may retain capacity, which stays on its ledger;
// consumed checks/steps and the memory peak are never rolled back.
class TerminalCheckpoint {
    Work& work_;
    std::size_t points_, legs_;
    PathStatus status_;
    Reason failure_;
    std::uint64_t failedAgent_;
    std::size_t failedFrame_;
    NavigationMovingFormationFrame frame_;
    bool committed_{};

public:
    explicit TerminalCheckpoint(Work& work)
        : work_(work), points_(work.result.tracks.front().points.size()), legs_(work.result.legs),
          status_(work.result.status), failure_(work.result.failure),
          failedAgent_(work.result.failedAgent), failedFrame_(work.result.failedFrame),
          frame_(work.result.frames.back()) {}
    TerminalCheckpoint(const TerminalCheckpoint&) = delete;
    TerminalCheckpoint& operator=(const TerminalCheckpoint&) = delete;
    TerminalCheckpoint(TerminalCheckpoint&&) = delete;
    TerminalCheckpoint& operator=(TerminalCheckpoint&&) = delete;
    ~TerminalCheckpoint() {
        if (committed_)
            return;
        for (auto& track : work_.result.tracks)
            track.points.resize(points_);
        work_.result.legs = legs_;
        work_.result.status = status_;
        work_.result.failure = failure_;
        work_.result.failedAgent = failedAgent_;
        work_.result.failedFrame = failedFrame_;
        work_.result.frames.back() = frame_;
    }
    void commit() noexcept {
        committed_ = true;
    }
};
bool ordinaryRefusal(PathStatus status, Reason failure) {
    return status == PathStatus::noPath
           && (failure == Reason::terrain || failure == Reason::separation
               || failure == Reason::dynamics);
}
void attemptRestoration(Work& work, const NavigationTransform& frame) {
    auto config = work.settings.formation;
    config.corridorWidth = widthMode(work.settings.mode)(config.corridorWidth,
                                                         work.result.frames.back().measuredWidth);
    float radius{};
    for (const auto& agent : work.agents) {
        work.check();
        radius = std::max(radius, agent.reservationRadius);
    }
    const auto lease = work.scratch(work.agents.size(), sizeof(NavigationFormationSlot));
    const auto layout =
        generateFormationLayout(work.agents.size(), radius, frame, config, work.execution);
    if (layout.status != PathStatus::success)
        work.fail(layout.status,
                  layout.status == PathStatus::noPath           ? Reason::terrain
                  : layout.status == PathStatus::invalidRequest ? Reason::invalidInput
                                                                : Reason::interrupted);
    auto targets = work.storage<Vec3>();
    targets.reserve(layout.slots.size());
    for (std::size_t i = 0; i < layout.slots.size(); ++i) {
        if (!work.permits(i, layout.slots[i].position, layout.slots[i].position))
            work.fail(PathStatus::noPath, Reason::terrain);
        targets.push_back(layout.slots[i].position);
    }
    executeAssembly(work, frame, targets);
    auto& output = work.result.frames.back();
    output.selectedWidth = config.corridorWidth;
    output.columns = layout.columns;
    output.shape = layout.shape;
    output.narrowed = layout.narrowed;
    output.seconds = work.result.tracks.front().points.back().seconds;
}
} // namespace
void restoreTerminal(Work& work, const NavigationTransform& frame) {
    if (work.settings.mode != NavigationMovingFormationMode::adaptive
        || !work.result.frames.back().narrowed)
        return;
    // Initial admission is still unpublished; success means this optional stage succeeded.
    auto& diagnostic = work.result.restoration;
    diagnostic.attempted = true;
    try {
        TerminalCheckpoint checkpoint(work);
        try {
            attemptRestoration(work, frame);
        } catch (...) {
            diagnostic.failure = work.result.failure;
            classifyCurrentFailure(diagnostic.status, diagnostic.failure);
            throw;
        }
        checkpoint.commit();
        diagnostic.status = PathStatus::success;
        diagnostic.failure = Reason::none;
    } catch (const query_detail::QueryFailure& failure) {
        if (!ordinaryRefusal(failure.status, diagnostic.failure)) {
            work.result.failure = diagnostic.failure;
            throw;
        }
    }
}
} // namespace beyond_the_stars::moving_formation_detail

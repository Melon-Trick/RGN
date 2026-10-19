#pragma once
#include <rgn/motion/control/navigation_traffic_arbitration.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <cstddef>
#include <cstdint>
#include <deque>
#include <memory>
#include <optional>
#include <span>
#include <vector>

#include <rgn_editor/actors/dynamics.h>
#include <rgn_editor/motion_preview.h>

namespace rgn_editor {
struct ActorState;
struct TimelineBudget {
    std::size_t bytes{};
};
struct TimelineRoute {
    /// Immutable observation copy; execution owns its full source separately. Raw points and
    /// topology survive, while optional corridor samples may already have been released.
    rgn::PathResult result;
    std::vector<std::vector<rgn::Vec3>> guides;
    std::shared_ptr<TimelineBudget> budget;
    std::shared_ptr<const MotionPreview> preview;
    std::vector<rgn::NavigationTimedPoint> reservations;
    std::size_t bytes{};
    TimelineRoute(const rgn::PathResult& route,
                  std::shared_ptr<TimelineBudget> storage,
                  const std::vector<std::vector<rgn::Vec3>>& actionGuides = {},
                  std::shared_ptr<const MotionPreview> motion = {},
                  std::span<const rgn::NavigationTimedPoint> reserved = {});
    ~TimelineRoute();
    TimelineRoute(const TimelineRoute&) = delete;
    TimelineRoute& operator=(const TimelineRoute&) = delete;
    TimelineRoute(TimelineRoute&&) = delete;
    TimelineRoute& operator=(TimelineRoute&&) = delete;
};
struct TimelineActor {
    rgn::NavigationTrafficResult traffic;
    double trafficMs{};
    std::size_t trafficChecks{}, trafficSwitches{};
    rgn::Vec3 position{}, velocity{};
    std::shared_ptr<const TimelineRoute> route;
    std::uint64_t routeRevision{};
    std::size_t trailSize{};
    std::optional<DynamicsFrame> dynamics;
};
struct TimelineFrame {
    std::size_t step{};
    double seconds{};
    std::vector<TimelineActor> actors;
};
class RunTimeline {
public:
    static constexpr std::size_t maximumFrames = 18'001;
    static constexpr std::size_t maximumBytes = std::size_t{64} * 1024 * 1024;
    void clear();
    void record(std::span<const ActorState> actors, std::size_t step, double seconds);
    [[nodiscard]] const std::deque<TimelineFrame>& frames() const {
        return frames_;
    }
    [[nodiscard]] std::size_t bytes() const {
        return frameBytes_ + budget_->bytes;
    }
    [[nodiscard]] bool truncated() const {
        return truncated_;
    }

private:
    void discardOldest();
    std::shared_ptr<TimelineBudget> budget_{std::make_shared<TimelineBudget>()};
    std::deque<TimelineFrame> frames_;
    std::size_t frameBytes_{};
    bool truncated_{};
};
} // namespace rgn_editor

#include <beyond_the_stars/planning/coordination/navigation_reservations.h>
#include <beyond_the_stars/planning/core/navigation_path.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <cstddef>
#include <memory>
#include <optional>
#include <span>
#include <utility>
#include <vector>

#include <bts_editor/actors/runtime/actor_state.h>
#include <bts_editor/timeline/run_timeline.h>

#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "bts_editor/motion_preview.h"

namespace bts_editor {
namespace {
std::size_t frameBytes(const TimelineFrame& frame) {
    return sizeof(TimelineFrame) + frame.actors.capacity() * sizeof(TimelineActor);
}
std::size_t routeBytes(const beyond_the_stars::PathResult& result,
                       const std::vector<std::vector<beyond_the_stars::Vec3>>& guides = {},
                       const std::shared_ptr<const MotionPreview>& preview = {},
                       std::size_t reservationCapacity = 0) {
    const auto storage = beyond_the_stars::pathDynamicStorageBytes(result.path);
    if (storage > RunTimeline::maximumBytes
        || result.message.capacity() > RunTimeline::maximumBytes)
        return RunTimeline::maximumBytes + 1;
    std::size_t bytes = sizeof(TimelineRoute) + storage + result.message.capacity()
                        + guides.capacity() * sizeof(std::vector<beyond_the_stars::Vec3>);
    for (const auto& guide : guides)
        bytes += guide.capacity() * sizeof(beyond_the_stars::Vec3);
    return bytes + (preview ? preview->bytes() : 0)
           + reservationCapacity * sizeof(beyond_the_stars::NavigationTimedPoint);
}
} // namespace
TimelineRoute::TimelineRoute(const beyond_the_stars::PathResult& route,
                             std::shared_ptr<TimelineBudget> storage,
                             const std::vector<std::vector<beyond_the_stars::Vec3>>& actionGuides,
                             std::shared_ptr<const MotionPreview> motion,
                             std::span<const beyond_the_stars::NavigationTimedPoint> reserved)
    : result(route), guides(actionGuides), budget(std::move(storage)), preview(std::move(motion)),
      reservations(reserved.begin(), reserved.end()),
      bytes(routeBytes(result, guides, preview, reservations.capacity())) {
    budget->bytes += bytes;
}
TimelineRoute::~TimelineRoute() {
    budget->bytes -= bytes;
}
void RunTimeline::clear() {
    frames_.clear();
    frameBytes_ = 0;
    truncated_ = false;
}
void RunTimeline::discardOldest() {
    frameBytes_ -= frameBytes(frames_.front());
    frames_.pop_front();
    truncated_ = true;
}
void RunTimeline::record(std::span<const ActorState> actors, std::size_t step, double seconds) {
    TimelineFrame frame;
    frame.step = step;
    frame.seconds = seconds;
    frame.actors.reserve(actors.size());
    for (std::size_t i = 0; i < actors.size(); ++i) {
        const auto& actor = actors[i];
        const std::vector<std::vector<beyond_the_stars::Vec3>> emptyGuides;
        const auto& guides = actor.actions ? actor.actions->guides() : emptyGuides;
        std::shared_ptr<const TimelineRoute> route;
        if (!frames_.empty() && i < frames_.back().actors.size()
            && frames_.back().actors[i].routeRevision == actor.routeRevision)
            route = frames_.back().actors[i].route;
        else {
            const auto required =
                routeBytes(actor.route, guides, actor.preview, actor.reservedPoints.size());
            if (required > maximumBytes) {
                truncated_ = true;
                return;
            }
            while (!frames_.empty() && bytes() + required > maximumBytes)
                discardOldest();
            if (bytes() + required > maximumBytes) {
                truncated_ = true;
                return;
            }
            route = std::make_shared<TimelineRoute>(
                actor.route, budget_, guides, actor.preview, actor.reservedPoints);
        }
        frame.actors.push_back({actor.trafficResult,
                                actor.trafficMs,
                                actor.trafficChecks,
                                actor.trafficSwitches,
                                actor.position,
                                actor.velocity,
                                std::move(route),
                                actor.routeRevision,
                                actor.trail.size(),
                                actor.model ? std::optional{actor.dynamics} : std::nullopt});
    }
    const auto required = frameBytes(frame);
    while (!frames_.empty()
           && (bytes() + required > maximumBytes || frames_.size() >= maximumFrames))
        discardOldest();
    if (bytes() + required > maximumBytes) {
        truncated_ = true;
        return;
    }
    frameBytes_ += required;
    frames_.push_back(std::move(frame));
}
} // namespace bts_editor

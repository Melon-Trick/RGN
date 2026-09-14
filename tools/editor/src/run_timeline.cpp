#include <beyond_the_stars/planning/core/navigation_path.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <cstddef>
#include <memory>
#include <span>
#include <utility>

#include <bts_editor/run_timeline.h>
#include <bts_editor/runner.h>

namespace bts_editor {
namespace {
std::size_t frameBytes(const TimelineFrame& frame) {
    return sizeof(TimelineFrame) + frame.actors.capacity() * sizeof(TimelineActor);
}
std::size_t routeBytes(const beyond_the_stars::PathResult& result) {
    const auto storage = beyond_the_stars::pathDynamicStorageBytes(result.path);
    if (storage > RunTimeline::maximumBytes
        || result.message.capacity() > RunTimeline::maximumBytes)
        return RunTimeline::maximumBytes + 1;
    return sizeof(TimelineRoute) + storage + result.message.capacity();
}
} // namespace
TimelineRoute::TimelineRoute(const beyond_the_stars::PathResult& route,
                             std::shared_ptr<TimelineBudget> storage)
    : result(route), budget(std::move(storage)), bytes(routeBytes(result)) {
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
        std::shared_ptr<const TimelineRoute> route;
        if (!frames_.empty() && i < frames_.back().actors.size()
            && frames_.back().actors[i].routeRevision == actor.routeRevision)
            route = frames_.back().actors[i].route;
        else {
            const auto required = routeBytes(actor.route);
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
            route = std::make_shared<TimelineRoute>(actor.route, budget_);
        }
        frame.actors.push_back({actor.position,
                                actor.velocity,
                                std::move(route),
                                actor.routeRevision,
                                actor.trail.size()});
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

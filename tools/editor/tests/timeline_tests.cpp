#include <cstddef>
#include <exception>
#include <iostream>
#include <vector>

#include <rgn_editor/actors/runtime/actor_state.h>
#include <rgn_editor/timeline/run_timeline.h>

#include "assertions.h"

int main() {
    using namespace rgn_editor;
    using editor_tests::require;
    try {
        RunTimeline timeline;
        std::vector<ActorState> actors(1);
        auto& actor = actors.front();
        actor.route.path.points = {{1, 2, 3}, {4, 5, 6}};
        actor.position = {1, 2, 3};
        timeline.record(actors, 0, 0);
        auto retained = timeline.frames().front().actors.front().route;
        actor.position = {2, 3, 4};
        timeline.record(actors, 1, .1);
        require(timeline.frames().back().actors.front().route == retained,
                "unchanged route revisions share retained payloads");
        require(timeline.frames().front().actors.front().position == Vec3{1, 2, 3},
                "live observations cannot modify recorded poses");
        ++actor.routeRevision;
        actor.route.path.points.back() = {7, 8, 9};
        timeline.record(actors, 2, .2);
        require(timeline.frames().back().actors.front().route != retained
                    && retained->result.path.points.back().position == Vec3{4, 5, 6},
                "new route revisions preserve previous snapshots");
        timeline.clear();
        require(timeline.frames().empty() && timeline.bytes() == retained->bytes,
                "external playback ownership remains charged after clear");
        retained.reset();
        require(timeline.bytes() == 0, "last playback owner releases the retained charge");
        for (std::size_t i = 0; i <= RunTimeline::maximumFrames; ++i)
            timeline.record(actors, i, static_cast<double>(i) / 60);
        require(timeline.frames().size() == RunTimeline::maximumFrames
                    && timeline.frames().front().step == 1 && timeline.truncated()
                    && timeline.bytes() <= RunTimeline::maximumBytes,
                "long captures retire oldest frames within shared budgets");
        timeline.clear();
        require(timeline.bytes() == 0 && !timeline.truncated(), "clear resets the capture epoch");
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}

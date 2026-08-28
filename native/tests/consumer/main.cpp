#include <BeyondTheStars/BeyondTheStars.h>

#include <chrono>
#include <utility>

int main() {
    using namespace beyond_the_stars;
    const BuildResult result = Volume::empty({{0.0F, 0.0F, 0.0F}, {4.0F, 4.0F, 4.0F}});
    if (!result) return 1;
    const PathResult path = Pathfinder{}.find(*result.volume,
                                               {0.5F, 0.5F, 0.5F},
                                               {3.5F, 3.5F, 3.5F});
    if (path.status != PathStatus::success) return 2;
    MovementController movement;
    if (!movement.setPath(path.path)) return 3;
    MovementState state;
    state.position = path.path.points.front().position;
    if (!movement.update(state, 0.1F).valid) return 4;

    VolumeRegistry registry;
    if (!registry.registerVolume(result.volume)) return 5;
    const auto snapshot = registry.captureSnapshot();
    NavigationQueryScheduler scheduler({1, 4});
    AsyncNavigationQuery query;
    query.snapshot = snapshot;
    query.start = {0.5F, 0.5F, 0.5F};
    query.goal = {3.5F, 3.5F, 3.5F};
    query.maximumRuntime = std::chrono::seconds(1);
    const auto handle = scheduler.submit(std::move(query));
    if (!handle.waitFor(std::chrono::seconds(2)) || !handle.result() ||
        !static_cast<bool>(*handle.result())) return 6;
    return 0;
}

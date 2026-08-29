#include <beyond_the_stars/beyond_the_stars.h>

int main() {
    using namespace beyond_the_stars;

    const BuildResult volume = VolumeBuilder{}.buildEmpty(
        {{0.0F, 0.0F, 0.0F}, {4.0F, 4.0F, 4.0F}});
    if (!volume) return 1;

    QueryOptions options;
    options.traversal.agentRadius = 0.25F;
    const PathResult path = NavigationPlanner::findPath(
        *volume.volume, {0.5F, 0.5F, 0.5F},
        {3.5F, 3.5F, 3.5F}, options);
    return path ? 0 : 2;
}

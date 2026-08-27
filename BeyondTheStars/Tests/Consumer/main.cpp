#include <beyond_the_stars/beyond_the_stars.hpp>

int main() {
    using namespace beyond_the_stars;
    const BuildResult result = Volume::empty({{0.0F, 0.0F, 0.0F}, {4.0F, 4.0F, 4.0F}});
    if (!result) return 1;
    const PathResult path = Pathfinder{}.find(*result.volume,
                                               {0.5F, 0.5F, 0.5F},
                                               {3.5F, 3.5F, 3.5F});
    return path.status == PathStatus::success ? 0 : 2;
}

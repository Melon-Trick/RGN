#include <BeyondTheStars/Nav3D/Nav3D.h>

int main() {
    using namespace beyond_the_stars;
    const BuildResult result = Volume::empty({{0.0F, 0.0F, 0.0F}, {4.0F, 4.0F, 4.0F}});
    if (!result) return 1;
    const PathResult path = Pathfinder{}.find(*result.volume,
                                               {0.5F, 0.5F, 0.5F},
                                               {3.5F, 3.5F, 3.5F});
    if (path.status != PathStatus::success) return 2;
    Nav3DMovementController movement;
    if (!movement.setPath(path.path)) return 3;
    Nav3DMovementState state;
    state.position = path.path.points.front().position;
    return movement.update(state, 0.1F).valid ? 0 : 4;
}

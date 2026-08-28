#include <BeyondTheStars/Navigation/Pathfinding/Utils/NavigationPathSmoothing.h>

#include <BeyondTheStars/Navigation/Pathfinding/Utils/NavigationPathPostProcessor.h>

namespace beyond_the_stars {

void shortcut(Path& path, const Volume& volume, float agentRadius) {
    QueryOptions options;
    options.agentRadius = agentRadius;
    options.shortcutPath = true;
    static_cast<void>(NavigationPathPostProcessor::process(
        path, volume, options));
}

void smooth(Path& path, const Volume& volume, std::uint32_t subdivisions,
            float agentRadius) {
    QueryOptions options;
    options.agentRadius = agentRadius;
    options.shortcutPath = false;
    options.smoothingSubdivisions = subdivisions;
    static_cast<void>(NavigationPathPostProcessor::process(
        path, volume, options));
}

} // namespace beyond_the_stars

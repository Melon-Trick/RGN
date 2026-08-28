#include <BeyondTheStars/Navigation/Pathfinding/Utils/NavigationPathSmoothing.h>

#include <BeyondTheStars/Navigation/Pathfinding/Utils/NavigationPathPostProcessor.h>

namespace beyond_the_stars {

void shortcut(Path& path, const Volume& volume, float agentRadius) {
    QueryOptions options;
    options.traversal.agentRadius = agentRadius;
    options.postProcessing.shortcutPath = true;
    static_cast<void>(NavigationPathPostProcessor::process(
        path, volume, options));
}

void smooth(Path& path, const Volume& volume, std::uint32_t subdivisions,
            float agentRadius) {
    QueryOptions options;
    options.traversal.agentRadius = agentRadius;
    options.postProcessing.shortcutPath = false;
    options.postProcessing.smoothingSubdivisions = subdivisions;
    static_cast<void>(NavigationPathPostProcessor::process(
        path, volume, options));
}

} // namespace beyond_the_stars

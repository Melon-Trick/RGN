#include <beyond_the_stars/world/geometry/triangle_soup.h>

#include <algorithm>
#include <chrono>
#include <memory>

#include <bts_editor/actors/body.h>
#include <bts_editor/timing.h>

#include "beyond_the_stars/navigation/foundation/navigation_domain.h"
#include "beyond_the_stars/navigation/ground/ground_navigation_provider.h"
#include "build_work.h"

namespace bts_editor::build_detail {
using namespace beyond_the_stars;
bool BuildWork::ground() {
    if (!uses(navigation_domains::ground) && !input.actors.empty())
        return true;
    auto settings = input.ground;
    for (const auto& actor : input.actors) {
        if (!actor.enabled || actor.navigationDomain != navigation_domains::ground)
            continue;
        settings.agentRadius = std::max(
            settings.agentRadius,
            bodyClearanceRadius(actor.body, actor.profile.radius, actor.profile.height, true));
        settings.agentHeight = std::max(settings.agentHeight, actor.profile.height);
    }
    result.state.ground = std::make_shared<GroundNavigationProvider>();
    const auto built =
        result.state.ground->build(TriangleSoup(input.triangles), input.bounds, settings);
    result.metrics.groundMs = elapsedMilliseconds(started);
    result.metrics.groundStages = built.field.timings;
    result.message = built.message;
    if (!built) {
        result.state.ground.reset();
        return false;
    }
    const auto agentsStarted = std::chrono::steady_clock::now();
    if (!agentGround(settings))
        return false;
    result.metrics.agentGroundMs = elapsedMilliseconds(agentsStarted);
    return true;
}
} // namespace bts_editor::build_detail

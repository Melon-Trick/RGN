#include <beyond_the_stars/world/geometry/triangle_soup.h>

#include <algorithm>
#include <array>
#include <map>
#include <memory>

#include "beyond_the_stars/navigation/foundation/navigation_domain.h"
#include "beyond_the_stars/navigation/ground/ground_navigation_provider.h"
#include "bts_editor/navigation/build.h"
#include "build_work.h"

namespace bts_editor::build_detail {
namespace {
auto settingsKey(const beyond_the_stars::GroundBuildSettings& settings) {
    // All other bake settings come unchanged from the same immutable world build.
    return std::array{static_cast<double>(settings.maximumWalkableSlopeDegrees),
                      static_cast<double>(settings.maximumClimb),
                      static_cast<double>(settings.maximumJumpRise),
                      static_cast<double>(settings.maximumJumpDistance),
                      static_cast<double>(settings.maximumFallDistance),
                      static_cast<double>(settings.maximumGeneratedLinks)};
}
} // namespace
bool BuildWork::agentGround(const beyond_the_stars::GroundBuildSettings& worldSettings) {
    std::map<std::array<double, 6>, std::shared_ptr<AgentGround>> cache;
    const auto original = settingsKey(worldSettings);
    for (const auto& actor : input.actors) {
        if (!actor.enabled
            || actor.navigationDomain != beyond_the_stars::navigation_domains::ground) {
            result.state.agentGround.push_back(nullptr);
            continue;
        }
        if (!actor.capabilities.valid()) {
            result.message = "Capacites d'agent invalides";
            return false;
        }
        auto settings = actor.capabilities.groundSettings(worldSettings);
        // Link-generation limits do not alter a bake with generation disabled.
        if (settings.maximumGeneratedLinks == 0 && worldSettings.maximumGeneratedLinks == 0) {
            settings.maximumJumpRise =
                std::max(worldSettings.maximumJumpRise, settings.maximumClimb);
            settings.maximumJumpDistance = worldSettings.maximumJumpDistance;
            settings.maximumFallDistance = worldSettings.maximumFallDistance;
        }
        const auto key = settingsKey(settings);
        if (!actor.enabled || key == original) {
            result.state.agentGround.push_back(nullptr);
            continue;
        }
        auto& ground = cache[key];
        if (!ground) {
            ground = std::make_shared<AgentGround>();
            const auto built = ground->provider->build(
                beyond_the_stars::TriangleSoup(input.triangles), input.bounds, settings);
            // An empty walkable surface is a per-agent refusal, not a corrupt scene.
            if (!built && built.status != beyond_the_stars::GroundBuildStatus::emptySurface) {
                result.message = built.message;
                return false;
            }
            ground->debug = ground->provider->debugSnapshot();
            if (built) {
                ground->inspection = ground->provider->inspect(input.inspection);
            }
        }
        result.state.agentGround.push_back(ground);
    }
    return true;
}
} // namespace bts_editor::build_detail

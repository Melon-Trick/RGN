#include <rgn/world/geometry/triangle_soup.h>

#include <algorithm>
#include <array>
#include <map>
#include <memory>

#include "build_work.h"
#include "rgn/navigation/foundation/navigation_domain.h"
#include "rgn/navigation/ground/ground_navigation_provider.h"
#include "rgn_editor/navigation/build.h"

namespace rgn_editor::build_detail {
namespace {
auto settingsKey(const rgn::GroundBuildSettings& settings) {
    // All other bake settings come unchanged from the same immutable world build.
    return std::array{static_cast<double>(settings.maximumWalkableSlopeDegrees),
                      static_cast<double>(settings.maximumClimb),
                      static_cast<double>(settings.maximumJumpRise),
                      static_cast<double>(settings.maximumJumpDistance),
                      static_cast<double>(settings.maximumFallDistance),
                      static_cast<double>(settings.maximumGeneratedLinks)};
}
} // namespace
bool BuildWork::agentGround(const rgn::GroundBuildSettings& worldSettings) {
    std::map<std::array<double, 6>, std::shared_ptr<AgentGround>> cache;
    const auto original = settingsKey(worldSettings);
    for (const auto& actor : input.actors) {
        if (!actor.enabled || actor.navigationDomain != rgn::navigation_domains::ground) {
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
            const auto built =
                ground->provider->build(rgn::TriangleSoup(input.triangles), input.bounds, settings);
            // An empty walkable surface is a per-agent refusal, not a corrupt scene.
            if (!built && built.status != rgn::GroundBuildStatus::emptySurface) {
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
} // namespace rgn_editor::build_detail

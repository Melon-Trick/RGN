#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/navigation/providers/volume_navigation_provider.h>
#include <beyond_the_stars/planning/core/query_capabilities.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <map>
#include <memory>
#include <vector>

#include <bts_editor/scene/document.h>
#include <bts_editor/runner.h>

namespace bts_editor {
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
bool Runner::buildAgentGround(const Document& document,
                              const beyond_the_stars::GroundBuildSettings& worldSettings) {
    std::map<std::array<double, 6>, std::shared_ptr<AgentGround>> cache;
    const auto original = settingsKey(worldSettings);
    for (const auto& actor : document.actors) {
        if (!actor.enabled
            || actor.navigationDomain != beyond_the_stars::navigation_domains::ground) {
            agentGround_.push_back(nullptr);
            continue;
        }
        if (!actor.capabilities.valid()) {
            message = "Capacites d'agent invalides";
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
            agentGround_.push_back(nullptr);
            continue;
        }
        auto& ground = cache[key];
        if (!ground) {
            ground = std::make_shared<AgentGround>();
            const auto result = ground->provider->build(
                beyond_the_stars::TriangleSoup(document.triangles), document.bounds(), settings);
            // An empty walkable surface is a per-agent refusal, not a corrupt scene.
            if (!result && result.status != beyond_the_stars::GroundBuildStatus::emptySurface) {
                message = result.message;
                return false;
            }
            ground->debug = ground->provider->debugSnapshot();
            if (result) {
                ground->inspection = ground->provider->inspect(document.inspection);
            }
        }
        agentGround_.push_back(ground);
    }
    return true;
}
beyond_the_stars::QueryCapabilities Runner::queryCapabilities(std::size_t actor) const {
    if (actor >= actors_.size())
        return {};
    if (actors_[actor].groundProvider)
        return actors_[actor].groundProvider->queryCapabilities();
    return volume_ ? beyond_the_stars::VolumeNavigationProvider(volume_).queryCapabilities()
                   : beyond_the_stars::QueryCapabilities{};
}
const beyond_the_stars::NavigationInspection& Runner::inspection(int actor) const {
    if (actor >= 0 && static_cast<std::size_t>(actor) < actors_.size()
        && !actors_[static_cast<std::size_t>(actor)].groundProvider)
        return volumeInspection_;
    if (actor >= 0 && static_cast<std::size_t>(actor) < agentGround_.size()
        && agentGround_[static_cast<std::size_t>(actor)])
        return agentGround_[static_cast<std::size_t>(actor)]->inspection;
    return ground_ ? groundInspection_ : volumeInspection_;
}
std::vector<const beyond_the_stars::NavigationInspection*> Runner::inspections() const {
    std::vector<const beyond_the_stars::NavigationInspection*> result;
    if (ground_)
        result.push_back(&groundInspection_);
    if (volume_)
        result.push_back(&volumeInspection_);
    for (const auto& ground : agentGround_) {
        if (ground && std::ranges::find(result, &ground->inspection) == result.end())
            result.push_back(&ground->inspection);
    }
    return result;
}
const beyond_the_stars::GroundDebugSnapshot& Runner::groundDebug(int actor) const {
    if (actor >= 0 && static_cast<std::size_t>(actor) < actors_.size()
        && !actors_[static_cast<std::size_t>(actor)].groundProvider) {
        static const beyond_the_stars::GroundDebugSnapshot empty;
        return empty;
    }
    if (actor >= 0 && static_cast<std::size_t>(actor) < agentGround_.size()
        && agentGround_[static_cast<std::size_t>(actor)])
        return agentGround_[static_cast<std::size_t>(actor)]->debug;
    return debug_;
}
} // namespace bts_editor

#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <cmath>

#include <bts_editor/actors/capabilities.h>

namespace bts_editor {
bool AgentCapabilities::valid() const {
    return std::isfinite(slopeDegrees) && slopeDegrees >= 0 && slopeDegrees < 90
           && std::isfinite(stepHeight) && stepHeight >= 0 && std::isfinite(jumpRise)
           && jumpRise >= 0 && std::isfinite(jumpDistance) && jumpDistance >= 0
           && std::isfinite(fallDistance) && fallDistance >= 0 && std::isfinite(jumpSpeed)
           && jumpSpeed > 0 && std::isfinite(climbHeight) && climbHeight >= 0
           && std::isfinite(climbSpeed) && climbSpeed > 0 && std::isfinite(ladderSpeed)
           && ladderSpeed > 0;
}
beyond_the_stars::GroundBuildSettings
AgentCapabilities::groundSettings(const beyond_the_stars::GroundBuildSettings& world) const {
    auto settings = world;
    if (customLimits) {
        settings.maximumWalkableSlopeDegrees = slopeDegrees;
        settings.maximumClimb = stepHeight;
        settings.maximumJumpRise = std::max(stepHeight, jumpRise);
        settings.maximumJumpDistance = jumpDistance;
        settings.maximumFallDistance = fallDistance;
    }
    if (!jump)
        settings.maximumJumpRise = settings.maximumClimb;
    if (!drop)
        settings.maximumFallDistance = 0;
    if (!jump && !drop)
        settings.maximumGeneratedLinks = 0;
    return settings;
}
bool AgentCapabilities::allows(const beyond_the_stars::Path& path) const {
    if (!walk)
        return false;
    for (const auto& link : path.discontinuities) {
        if (!link.valid(path.points.size()))
            return false;
        const auto delta =
            path.points[link.exitPathPoint].position - path.points[link.entryPathPoint].position;
        if ((delta.z < 0 && !drop) || (delta.z >= 0 && !jump))
            return false;
        if (customLimits
            && (std::hypot(delta.x, delta.y) > jumpDistance
                || (delta.z < 0 ? -delta.z > fallDistance : delta.z > jumpRise)))
            return false;
    }
    return true;
}
} // namespace bts_editor

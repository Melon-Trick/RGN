#pragma once
#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

namespace bts_editor {
struct AgentCapabilities {
    bool walk{true}, jump{}, drop{}, climb{}, ladder{}, customLimits{};
    float slopeDegrees{45}, stepHeight{.5F}, jumpRise{2}, jumpDistance{4}, fallDistance{4};
    float jumpSpeed{6}, climbHeight{4}, climbSpeed{1.5F}, ladderSpeed{2};
    [[nodiscard]] bool valid() const;
    [[nodiscard]] beyond_the_stars::GroundBuildSettings
    groundSettings(const beyond_the_stars::GroundBuildSettings& world) const;
    [[nodiscard]] bool allows(const beyond_the_stars::Path& path) const;
    bool operator==(const AgentCapabilities&) const = default;
};
} // namespace bts_editor

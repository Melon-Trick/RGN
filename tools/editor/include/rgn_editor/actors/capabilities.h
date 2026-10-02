#pragma once
#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/planning/core/navigation_pathing_types.h>

namespace rgn_editor {
struct AgentCapabilities {
    bool walk{true}, jump{}, drop{}, climb{}, ladder{}, customLimits{};
    float slopeDegrees{45}, stepHeight{.5F}, jumpRise{2}, jumpDistance{4}, fallDistance{4};
    float jumpSpeed{6}, climbHeight{4}, climbSpeed{1.5F}, ladderSpeed{2};
    [[nodiscard]] bool valid() const;
    [[nodiscard]] rgn::GroundBuildSettings
    groundSettings(const rgn::GroundBuildSettings& world) const;
    [[nodiscard]] bool allows(const rgn::Path& path) const;
    bool operator==(const AgentCapabilities&) const = default;
};
} // namespace rgn_editor

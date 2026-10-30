#pragma once
#include <rgn/navigation/configuration/navigation_defaults.h>
#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/planning/core/navigation_pathing_types.h>

namespace rgn_editor {
struct AgentCapabilities {
    bool walk{true}, jump{}, drop{}, climb{}, ladder{}, customLimits{};
    float slopeDegrees{rgn::configuration::defaults::ground::raster::maximumWalkableSlopeDegrees};
    float stepHeight{rgn::configuration::defaults::ground::traversal::maximumClimb};
    float jumpRise{rgn::configuration::defaults::runtime::studioCapabilities::jumpRise};
    float jumpDistance{rgn::configuration::defaults::runtime::studioCapabilities::jumpDistance};
    float fallDistance{rgn::configuration::defaults::runtime::studioCapabilities::fallDistance};
    float jumpSpeed{rgn::configuration::defaults::runtime::studioCapabilities::jumpSpeed};
    float climbHeight{rgn::configuration::defaults::runtime::studioCapabilities::climbHeight};
    float climbSpeed{rgn::configuration::defaults::runtime::studioCapabilities::climbSpeed};
    float ladderSpeed{rgn::configuration::defaults::runtime::studioCapabilities::ladderSpeed};
    [[nodiscard]] bool valid() const;
    [[nodiscard]] rgn::GroundBuildSettings
    groundSettings(const rgn::GroundBuildSettings& world) const;
    [[nodiscard]] bool allows(const rgn::Path& path) const;
    bool operator==(const AgentCapabilities&) const = default;
};
} // namespace rgn_editor

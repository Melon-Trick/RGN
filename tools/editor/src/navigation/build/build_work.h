#pragma once
#include <rgn_editor/navigation/build.h>

namespace rgn_editor::build_detail {
struct BuildWork {
    const NavigationBuildInput& input;
    NavigationBuildResult result;
    std::chrono::steady_clock::time_point started;

    [[nodiscard]] bool uses(rgn::NavDomain domain) const;
    [[nodiscard]] bool ground();
    [[nodiscard]] bool agentGround(const rgn::GroundBuildSettings& settings);
    [[nodiscard]] bool volume();
    void inspect();
};
} // namespace rgn_editor::build_detail

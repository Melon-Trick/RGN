#pragma once
#include <bts_editor/navigation/build.h>

namespace bts_editor::build_detail {
struct BuildWork {
    const NavigationBuildInput& input;
    NavigationBuildResult result;
    std::chrono::steady_clock::time_point started;

    [[nodiscard]] bool uses(beyond_the_stars::NavDomain domain) const;
    [[nodiscard]] bool ground();
    [[nodiscard]] bool agentGround(const beyond_the_stars::GroundBuildSettings& settings);
    [[nodiscard]] bool volume();
    void inspect();
};
} // namespace bts_editor::build_detail

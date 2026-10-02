#pragma once

#include <rgn/planning/core/navigation_pathing_types.h>

namespace rgn {

struct NavigationPathTestResult {
    PathResult query;
    bool reachedTarget{};
    float endpointError{};
};

class NavigationPathTest final {
public:
    [[nodiscard]] static NavigationPathTestResult run(const Volume& volume,
                                                      Vec3 start,
                                                      Vec3 target,
                                                      const QueryOptions& options = {},
                                                      float endpointTolerance = 1.0e-4F);
};

} // namespace rgn

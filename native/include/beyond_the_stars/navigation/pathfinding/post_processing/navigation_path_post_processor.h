#pragma once

#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>

#include <cstddef>

namespace beyond_the_stars {

struct NavigationPathSegmentEvaluation {
    bool valid{};
    float cost{};
    float minimumClearance{};
    std::size_t validationSamples{};
};

class NavigationPathPostProcessor final {
public:
    [[nodiscard]] static bool
    process(Path& path, const Volume& volume, const QueryOptions& options);

    [[nodiscard]] static NavigationPathSegmentEvaluation
    evaluateSegment(const Volume& volume, Vec3 start, Vec3 end, const QueryOptions& options);

    [[nodiscard]] static bool validate(const Path& path,
                                       const Volume& volume,
                                       const QueryOptions& options,
                                       std::size_t* validationSamples = nullptr);
};

} // namespace beyond_the_stars

#pragma once

#include <beyond_the_stars/navigation/pathfinding/post_processing/navigation_path_post_processor.h>

namespace beyond_the_stars::post_processing_detail {

class PathSegmentEvaluator final {
public:
    [[nodiscard]] static NavigationPathSegmentEvaluation
    evaluate(const Volume& volume, Vec3 start, Vec3 end, const QueryOptions& options);

    [[nodiscard]] static bool validate(const Path& path,
                                       const Volume& volume,
                                       const QueryOptions& options,
                                       std::size_t* validationSamples = nullptr);

    [[nodiscard]] static float clearanceHorizon(const Volume& volume,
                                                const QueryOptions& options) noexcept;
};

} // namespace beyond_the_stars::post_processing_detail

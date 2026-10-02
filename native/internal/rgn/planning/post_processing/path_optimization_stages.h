#pragma once

#include <rgn/planning/core/navigation_pathing_types.h>

namespace rgn::post_processing_detail {

class PathOptimizationStages final {
public:
    static void apply(Path& path, const Volume& volume, const QueryOptions& options);
};

} // namespace rgn::post_processing_detail

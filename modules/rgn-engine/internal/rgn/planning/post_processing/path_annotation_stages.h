#pragma once

#include <rgn/planning/core/navigation_path.h>
#include <rgn/planning/core/navigation_pathing_types.h>

namespace rgn::post_processing_detail {

class PathAnnotationStages final {
public:
    /// Refresh measurements on an already validated single-volume route without
    /// changing its geometry. The caller owns validation and processing counters.
    static void finish(Path& path, const Volume& volume, const QueryOptions& options) {
        // Keep this orchestration visible to the caller: an out-of-line wrapper
        // changes inlining/layout of the shared annotation kernels in ordinary
        // queries. This is a constant-factor code-generation choice, not an
        // asymptotic improvement. For R points and S corridor/trajectory probes,
        // the delegated stages visit O(R+S) items and retain O(S) annotations;
        // this wrapper adds O(1) state, with no allocation or callback of its own.
        // Volume queries, callback work and allocator/reclamation costs remain
        // those of the delegated stages. Geometry and validation are unchanged.
        // Evidence: test/benchmarks/reports/accepted-route-continuation-20261025/README.md.
        path.postProcess.finalPointCount = path.points.size();
        buildCorridor(path, volume, options);
        annotateTrajectory(path, volume, options);
        path.length = pathLength(path);
    }

    static void buildCorridor(Path& path, const Volume& volume, const QueryOptions& options);

    static void annotateTrajectory(Path& path, const Volume& volume, const QueryOptions& options);
};

} // namespace rgn::post_processing_detail

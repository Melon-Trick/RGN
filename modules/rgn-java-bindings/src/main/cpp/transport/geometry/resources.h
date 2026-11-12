// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../navigation_context.h"

struct RgnGroundMesh {
    const std::thread::id owner_ = std::this_thread::get_id();
    std::shared_ptr<const rgn::GroundMesh> value_;
    rgn::GroundBuildStatistics statistics_;
};
struct RgnVolume {
    const std::thread::id owner_ = std::this_thread::get_id();
    std::shared_ptr<const rgn::Volume> value_;
    bool external_{};
    uint64_t declaredExternalBytes_{};
};
namespace rgn_java::geometry {
inline rgn::GroundSettings groundSettings(const RgnGroundMeshSettings& s) noexcept {
    return {s.cellSize,
            s.cellHeight,
            s.bodyHeight,
            s.bodyRadius,
            s.climb,
            s.slopeDegrees,
            s.contourErrorCells,
            s.edgeLengthCells,
            s.minimumRegionCells,
            s.mergeRegionCells,
            s.verticesPerPolygon,
            s.inputError};
}
rgn::VolumeStatus hostVolumeState(const RgnVolume&) noexcept;
inline RgnRevision revisionWire(rgn::SourceRevision value) noexcept {
    return {value.identity, value.revision};
}
struct WorkReporter {
    const rgn::WorkBudget& budget;
    uint64_t& output;
    ~WorkReporter() {
        output = budget.used();
    }
};
template <class Handle>
RgnStatus access(const Handle* value) noexcept {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!value)
        return rgnInvalid;
    return value->owner_ == std::this_thread::get_id() ? rgnReady : rgnWrongThread;
}
}

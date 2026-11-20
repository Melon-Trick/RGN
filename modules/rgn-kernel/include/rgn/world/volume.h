// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/world/geometry.h>
#include <rgn/support/source_revision.h>
#include <rgn/support/work_context.h>
#include <cstdint>
#include <memory>

namespace rgn {
enum class VolumeStatus {
    ready,
    outside,
    invalidInput,
    invalidSettings,
    numericRange,
    workLimit,
    cellLimit,
    temporaryMemoryLimit,
    retainedMemoryLimit,
    allocationFailure,
    resourceFailure,
    callbackFailure,
    stale,
    stopped,
    missingData,
    unsupported
};
// free/blocked certify the ENTIRE closed local region. mixed is fully known
// but not homogeneous; mixedUnknown contains unavailable data and may refine
// into known cells. Neither uncertainty kind is a free-space certificate.
enum class VolumeRegion : std::uint8_t {
    free,
    blocked,
    mixed,
    unknown,
    mixedUnknown
};
struct VolumeCheck {
    VolumeStatus status;
    VolumeRegion region;
};
// Geometry only, independent of agent/profile. Borrowed synchronously during
// build, revision stable through callbacks. Classify complete closed AABBs in
// the input's LOCAL frame/units; never infer solids from unclosed triangles.
// Cooperate with work/scratch, retain neither context nor callback-local data.
class VolumeGeometry {
public:
    virtual ~VolumeGeometry() = default;
    virtual SourceRevision revision() const noexcept = 0;
    virtual VolumeCheck classify(const Aabb&, WorkContext&) = 0;
};
struct VolumeSettings {
    explicit constexpr VolumeSettings(std::uint32_t depth) noexcept : maximumDepth(depth) {}
    std::uint32_t maximumDepth;
};
struct VolumeBuildLimits {
    constexpr VolumeBuildLimits(std::size_t scratch,
                                std::size_t retained,
                                std::size_t cells) noexcept
        : maximumTemporaryBytes(scratch), maximumRetainedBytes(retained), maximumCells(cells) {}
    std::size_t maximumTemporaryBytes, maximumRetainedBytes, maximumCells;
};
struct VolumeBuildInput {
    Aabb localBounds;
    Vec3 origin;
    // Composite identity includes geometry, frame and resolution semantics.
    // Operations below are LOCAL; adding/subtracting origin is caller-explicit.
    SourceRevision revision;
};
struct VolumeCellId {
    std::uint32_t value{};
    friend bool operator==(VolumeCellId, VolumeCellId) = default;
};
struct VolumeCell {
    VolumeCellId id;
    Aabb bounds;
    VolumeRegion region;
    std::uint32_t depth;
    bool leaf;
};
struct VolumeQueryStatistics {
    std::uint64_t work{};
    std::size_t peakTemporaryBytes{}, visitedCells{}, offeredCells{};
};
struct VolumeCellResult {
    VolumeStatus status;
    std::optional<VolumeCell> cell;
    VolumeQueryStatistics statistics;
};
struct VolumeVisitResult {
    VolumeStatus status;
    VolumeQueryStatistics statistics;
};
struct VolumeRegionResult {
    VolumeCheck check;
    VolumeQueryStatistics statistics;
};
class VolumeCellSink {
public:
    virtual ~VolumeCellSink() = default;
    // False stops immediately with stopped (or a latched work refusal), never
    // ready for an incomplete enumeration. Borrow cells only during the call.
    virtual bool offer(const VolumeCell&) = 0;
};
struct VolumeBuildStatistics {
    std::uint64_t work{}, classifications{};
    std::size_t cells{}, branches{}, leaves{}, freeLeaves{}, blockedLeaves{}, mixedLeaves{},
        unknownLeaves{};
    std::size_t peakTemporaryBytes{}, retainedBytes{}, peakRetainedBytes{}, controlBytes{},
        descriptorBytes{};
    std::uint32_t deepestLeaf{};
};
// Immutable owned representation, not a body/movement validator or a planner.
// Closed domain; no clipping or implicit expansion. IDs live under revision.
// mixed at configured resolution stays mixed; mixedUnknown becomes unknown.
// All dynamic query scratch has a caller-supplied byte cap; work is cumulative.
// Upstream resource outlives this object; geometry is needed only during build.
// Numerical contract: round-to-nearest and no fast-math. A callback must not
// change the floating-point environment. Unsupported rounding refuses explicitly.
class Volume {
public:
    virtual ~Volume() = default;
    virtual SourceRevision revision() const noexcept = 0;
    virtual Aabb bounds() const noexcept = 0;
    virtual Vec3 origin() const noexcept = 0;
    virtual VolumeSettings settings() const noexcept = 0;
    // Semantic metadata under revision: no unavailable cells IN THIS domain.
    // Known mixed cells remain conservative at the selected resolution. This
    // is not a free-space certificate or a statement about outside the domain.
    virtual bool fullyKnown() const noexcept = 0;
    virtual const VolumeBuildStatistics& statistics() const noexcept = 0;
    virtual VolumeCellResult locate(Vec3 local, WorkContext&) const = 0;
    virtual VolumeCellResult
    cell(VolumeCellId, std::size_t maximumScratchBytes, WorkContext&) const = 0;
    // Visit ALL intersecting leaves, including touching boundaries. Reject a
    // region extending outside the domain. Callback and allocator costs are
    // cooperative; no wall-time preemption or retained query state.
    virtual VolumeVisitResult visit(const Aabb& local,
                                    VolumeCellSink&,
                                    std::size_t maximumScratchBytes,
                                    WorkContext&) const = 0;
    virtual VolumeRegionResult
    classify(const Aabb& local, std::size_t maximumScratchBytes, WorkContext&) const = 0;
};
// Optional metadata for consumers that encode pairs of opaque cell IDs.
// Exclusive bound under the volume revision, independent of diagnostics.
class VolumeCellIdBound {
public:
    virtual ~VolumeCellIdBound() = default;
    virtual std::uint64_t cellIdLimit() const noexcept = 0;
};
struct VolumeBuildResult {
    VolumeStatus status;
    std::unique_ptr<Volume> volume;
    VolumeBuildStatistics statistics;
};
class VolumeBuilder {
public:
    virtual ~VolumeBuilder() = default;
    virtual VolumeBuildResult build(VolumeGeometry&,
                                    const VolumeBuildInput&,
                                    VolumeSettings,
                                    VolumeBuildLimits,
                                    WorkBudget&,
                                    std::pmr::memory_resource&) const = 0;
};
// Original CPU implementation, no external source/runtime dependency. Eight
// subdivisions per internal region, compact masks and implicit leaves. No
// streaming, probabilistic fusion, collision library or production file IO.
class SparseVolumeBuilder final : public VolumeBuilder {
public:
    // Fixed tree control outside the caller's PMR.
    static std::size_t controlBytes() noexcept;
    VolumeBuildResult build(VolumeGeometry&,
                            const VolumeBuildInput&,
                            VolumeSettings,
                            VolumeBuildLimits,
                            WorkBudget&,
                            std::pmr::memory_resource&) const override;
};
} // namespace rgn

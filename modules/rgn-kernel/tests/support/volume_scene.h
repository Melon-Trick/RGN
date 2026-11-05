// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/world/volume.h>
#include <functional>
#include <vector>

namespace rgn_tests {
inline rgn::Aabb box(rgn::Vec3 low, rgn::Vec3 high) {
    return *rgn::Aabb::fromCorners(low, high);
}
inline bool contains(const rgn::Aabb& outer, const rgn::Aabb& inner) {
    return outer.classify(inner.minimum()) == rgn::PointRelation::inside
           && outer.classify(inner.maximum()) == rgn::PointRelation::inside;
}
// Owned geometry fixture, never linked into the delivered kernel. Revision
// mutations/fault hooks are tests; closed AABB containment is the independent
// oracle for the provider/search graph, not an executable movement simulator.
struct BoxVolumeGeometry final : rgn::VolumeGeometry {
    rgn::SourceRevision version{11, 1};
    std::vector<rgn::Aabb> solids, missing;
    std::function<void(rgn::WorkContext&)> hook;
    rgn::SourceRevision revision() const noexcept override {
        return version;
    }
    rgn::VolumeCheck classify(const rgn::Aabb& region, rgn::WorkContext& context) override {
        using namespace rgn;
        if (hook)
            hook(context);
        bool overlap = false, unknown = false;
        for (const auto& solid : solids) {
            if (!context.work.consume(1))
                return {VolumeStatus::workLimit, VolumeRegion::unknown};
            if (contains(solid, region))
                return {VolumeStatus::ready, VolumeRegion::blocked};
            overlap = overlap || solid.overlaps(region);
        }
        for (const auto& absent : missing) {
            if (!context.work.consume(1))
                return {VolumeStatus::workLimit, VolumeRegion::unknown};
            if (contains(absent, region))
                return {VolumeStatus::ready, VolumeRegion::unknown};
            unknown = unknown || absent.overlaps(region);
        }
        return {VolumeStatus::ready,
                unknown   ? VolumeRegion::mixedUnknown
                : overlap ? VolumeRegion::mixed
                          : VolumeRegion::free};
    }
};
} // namespace rgn_tests

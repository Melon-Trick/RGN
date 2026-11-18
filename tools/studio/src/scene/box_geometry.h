// Box wire/face topology adapted from former Studio; licenses/LEGACY_MIT_LICENSE.
#pragma once
#include "box_index.h"
#include <rgn/world/geometry.h>
#include <rgn/world/volume.h>
#include <array>
#include <span>

namespace rgn::studio {
// Closed host solids, shared by the preview and streamed native regions.
// B boxes cost O(B) work per classification and O(1) borrowed storage.
class BoxVolumeGeometry final : public VolumeGeometry {
public:
    BoxVolumeGeometry(std::span<const Aabb> platforms,
                      std::span<const Aabb> obstacles,
                      SourceRevision revision,
                      const BoxIndex* obstacleIndex = nullptr) noexcept
        : platforms_(platforms), obstacles_(obstacles), revision_(revision),
          obstacleIndex_(obstacleIndex) {}
    SourceRevision revision() const noexcept override {
        return revision_;
    }
    VolumeCheck classify(const Aabb& region, WorkContext& context) override {
        auto kind = VolumeRegion::free;
        const auto inspect = [&](const Aabb& box) {
            if (box.classify(region.minimum()) == PointRelation::inside
                && box.classify(region.maximum()) == PointRelation::inside) {
                kind = VolumeRegion::blocked;
                return false;
            }
            kind = VolumeRegion::mixed;
            return true;
        };
        for (const auto boxes : {platforms_, obstacleIndex_ ? std::span<const Aabb>{} : obstacles_})
            for (const auto& box : boxes) {
                if (!context.work.consume(1))
                    return {VolumeStatus::workLimit, VolumeRegion::unknown};
                if (box.overlaps(region) && !inspect(box))
                    return {VolumeStatus::ready, kind};
            }
        if (obstacleIndex_ && !obstacleIndex_->visitOverlapping(region, context.work, inspect))
            return {VolumeStatus::workLimit, VolumeRegion::unknown};
        return {VolumeStatus::ready, kind};
    }

private:
    std::span<const Aabb> platforms_, obstacles_;
    SourceRevision revision_;
    const BoxIndex* obstacleIndex_;
};
// Structural twelve-triangle box, O(1) temporary/storage, no allocation.
// Callback costs excluded. Both scene geometry and body rendering use it.
template <class Emit>
void forBoxTriangle(const Aabb& box, Vec3 origin, Emit emit) {
    const auto a = box.minimum() + origin, b = box.maximum() + origin;
    const std::array<Vec3, 8> p{a,
                                Vec3{b.x, a.y, a.z},
                                Vec3{b.x, b.y, a.z},
                                Vec3{a.x, b.y, a.z},
                                Vec3{a.x, a.y, b.z},
                                Vec3{b.x, a.y, b.z},
                                b,
                                Vec3{a.x, b.y, b.z}};
    constexpr std::array<std::array<int, 3>, 12> faces{{{0, 2, 1},
                                                        {0, 3, 2},
                                                        {4, 5, 6},
                                                        {4, 6, 7},
                                                        {0, 1, 5},
                                                        {0, 5, 4},
                                                        {3, 7, 6},
                                                        {3, 6, 2},
                                                        {0, 4, 7},
                                                        {0, 7, 3},
                                                        {1, 2, 6},
                                                        {1, 6, 5}}};
    for (const auto& f : faces)
        emit(Triangle{p[f[0]], p[f[1]], p[f[2]]});
}
} // namespace rgn::studio

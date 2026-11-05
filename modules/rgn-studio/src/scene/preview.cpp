// Original RGN code; see modules/LICENSE.
#include "preview.h"
#include "box_geometry.h"
#include <stdexcept>
#include <string>

namespace rgn::studio {
namespace {
// Closed box solids in LOCAL coordinates. O(B) classification, O(1) temporary
// and borrowed storage for B boxes, plus work/allocator callbacks. No triangle
// soup is interpreted as a solid or an unobserved region certified free.
class BoxGeometry final : public VolumeGeometry {
public:
    BoxGeometry(std::span<const Aabb> boxes, SourceRevision revision)
        : boxes_(boxes), revision_(revision) {}
    SourceRevision revision() const noexcept override {
        return revision_;
    }
    VolumeCheck classify(const Aabb& region, WorkContext& context) override {
        bool overlap = false;
        for (const auto& box : boxes_) {
            if (!context.work.consume(1))
                return {VolumeStatus::workLimit, VolumeRegion::unknown};
            if (box.classify(region.minimum()) == PointRelation::inside
                && box.classify(region.maximum()) == PointRelation::inside)
                return {VolumeStatus::ready, VolumeRegion::blocked};
            overlap = overlap || box.overlaps(region);
        }
        return {VolumeStatus::ready, overlap ? VolumeRegion::mixed : VolumeRegion::free};
    }

private:
    std::span<const Aabb> boxes_;
    SourceRevision revision_;
};
}
PreviewScene::PreviewScene(PreviewDefinition definition,
                           SceneBuilders builders,
                           SourceRevision revision,
                           std::pmr::memory_resource& memory)
    : definition_(std::move(definition)), bounds_(definition_.localBounds), revision_(revision),
      ground_{GroundBuildStatus::invalidInput, {}, {}},
      volume_{VolumeStatus::invalidInput, {}, {}} {
    const auto& d = definition_;
    if (!d.origin.finite() || !d.bodyHalf.finite() || d.bodyHalf.x <= 0 || d.bodyHalf.y <= 0
        || d.bodyHalf.z <= 0 || !d.spawn.finite() || !d.goal.finite()
        || (d.domain == SceneDomain::ground && (d.platforms.empty() || d.volume))
        || (d.domain == SceneDomain::volume && (!d.platforms.empty() || !d.volume))
        || (d.domain != SceneDomain::ground && d.domain != SceneDomain::volume))
        throw std::invalid_argument("Invalid preview definition");
    const auto count = d.platforms.size() + d.obstacles.size();
    const auto boxesCapacity = d.platforms.capacity() + d.obstacles.capacity();
    constexpr auto bytesPerBox = 12 * sizeof(Triangle) + sizeof(Aabb);
    if (count < d.platforms.size() || boxesCapacity < d.platforms.capacity()
        || boxesCapacity > d.maximumGeometryBytes / sizeof(Aabb)
        || count > d.maximumGeometryBytes / bytesPerBox)
        throw std::length_error("Scene geometry byte limit");
    triangles_.reserve(count * 12);
    if (triangles_.capacity()
        > (d.maximumGeometryBytes - boxesCapacity * sizeof(Aabb)) / sizeof(Triangle))
        throw std::length_error("Scene retained geometry limit");
    WorkBudget work(d.maximumBuildWork);
    for (const auto* boxes : {&d.platforms, &d.obstacles})
        for (const auto& box : *boxes) {
            if (!work.consume(1))
                throw std::runtime_error("Scene geometry work limit");
            if (d.localBounds.classify(box.minimum()) == PointRelation::outside
                || d.localBounds.classify(box.maximum()) == PointRelation::outside)
                throw std::invalid_argument("Box outside preview bounds");
            forBoxTriangle(
                box, d.origin, [&](Triangle triangle) { triangles_.push_back(triangle); });
        }
    auto localBounds = d.domain == SceneDomain::ground ? d.platforms.front() : d.localBounds;
    for (const auto* boxes : {&d.platforms, &d.obstacles})
        for (const auto& box : *boxes)
            localBounds = localBounds.merged(box);
    const auto body = Aabb::fromCorners(d.spawn - d.bodyHalf, d.spawn + d.bodyHalf);
    if (!body)
        throw std::invalid_argument("Invalid preview body");
    localBounds = localBounds.merged(*body);
    const auto worldBounds =
        Aabb::fromCorners(localBounds.minimum() + d.origin, localBounds.maximum() + d.origin);
    if (!worldBounds)
        throw std::invalid_argument("Invalid preview world bounds");
    bounds_ = *worldBounds;
    if (d.domain == SceneDomain::ground) {
        ground_ = builders.ground.build(
            {triangles_, {d.origin, GroundUpAxis::positiveY}, d.localBounds, revision},
            d.ground,
            d.groundLimits,
            work,
            memory);
        if (ground_.status != GroundBuildStatus::built || !ground_.mesh
            || ground_.mesh->revision() != revision)
            throw std::runtime_error("Ground preview build refused: "
                                     + std::to_string(static_cast<int>(ground_.status)));
    } else {
        BoxGeometry geometry(d.obstacles, revision);
        volume_ = builders.volume.build(geometry,
                                        {d.localBounds, d.origin, revision},
                                        d.volume->settings,
                                        d.volume->limits,
                                        work,
                                        memory);
        if (volume_.status != VolumeStatus::ready || !volume_.volume
            || volume_.volume->revision() != revision)
            throw std::runtime_error("Volume preview build refused: "
                                     + std::to_string(static_cast<int>(volume_.status)));
    }
}
} // namespace rgn::studio

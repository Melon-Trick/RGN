// Original RGN code; see modules/LICENSE.
#include "preview.h"
#include "box_geometry.h"
#include <stdexcept>
#include <string>

namespace rgn::studio {
bool fitsSceneGeometry(const PreviewDefinition& definition) noexcept {
    const auto bodyBytes = definition.body.retainedBytes();
    const auto limit = definition.maximumGeometryBytes;
    if (bodyBytes > limit)
        return false;
    const auto boxes = (limit - bodyBytes) / sizeof(Aabb);
    return definition.platforms.size() <= boxes
           && definition.obstacles.size() <= boxes - definition.platforms.size();
}
PreviewScene::PreviewScene(PreviewDefinition definition,
                           SceneBuilders builders,
                           SourceRevision revision,
                           std::pmr::memory_resource& memory,
                           PreviewNavigation navigation)
    : definition_(std::move(definition)), bounds_(definition_.localBounds), revision_(revision),
      ground_{GroundBuildStatus::invalidInput, {}, {}},
      volume_{VolumeStatus::invalidInput, {}, {}} {
    const auto& d = definition_;
    const bool ground = d.domain == SceneDomain::ground || d.domain == SceneDomain::mixed;
    const bool volume = d.domain == SceneDomain::volume || d.domain == SceneDomain::mixed;
    if (!d.origin.finite() || !d.spawn.finite() || !d.goal.finite() || (!ground && !volume)
        || ground == d.platforms.empty() || volume != bool(d.volume))
        throw std::invalid_argument("Invalid preview definition");
    const auto count = d.platforms.size() + d.obstacles.size();
    const auto boxesCapacity = d.platforms.capacity() + d.obstacles.capacity();
    const auto bodyBytes = d.body.retainedBytes();
    if (bodyBytes > d.maximumGeometryBytes)
        throw std::length_error("Scene body geometry byte limit");
    const auto available = d.maximumGeometryBytes - bodyBytes;
    if (count < d.platforms.size() || boxesCapacity < d.platforms.capacity()
        || boxesCapacity > available / sizeof(Aabb))
        throw std::length_error("Scene geometry byte limit");
    const auto maximumTriangles = (available - boxesCapacity * sizeof(Aabb)) / sizeof(Triangle);
    if (count > maximumTriangles / 12)
        throw std::length_error("Scene geometry byte limit");
    triangles_.reserve(count * 12);
    if (triangles_.capacity() > maximumTriangles)
        throw std::length_error("Scene retained geometry limit");
    WorkBudget work(d.maximumBuildWork);
    bool supportsReference = false;
    for (const auto& part : d.body.parts()) {
        if (!work.consume(1))
            throw std::runtime_error("Scene body geometry work limit");
        const auto low = part.minimum(), high = part.maximum();
        if (low.x == high.x || low.y == high.y || low.z == high.z)
            throw std::invalid_argument("Empty scene body part");
        if (low.y == d.body.envelope().minimum().y
            && part.classify({0, low.y, 0}) == PointRelation::inside)
            supportsReference = true;
    }
    if (ground && (!supportsReference || d.body.bottomOffset() < 0))
        throw std::invalid_argument("Ground body requires support below its reference position");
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
    const auto body = Aabb::fromCorners(d.spawn + d.body.envelope().minimum(),
                                        d.spawn + d.body.envelope().maximum());
    if (!body)
        throw std::invalid_argument("Invalid preview body");
    localBounds = localBounds.merged(*body);
    const auto worldBounds =
        Aabb::fromCorners(localBounds.minimum() + d.origin, localBounds.maximum() + d.origin);
    if (!worldBounds)
        throw std::invalid_argument("Invalid preview world bounds");
    bounds_ = *worldBounds;
    if (navigation == PreviewNavigation::regional)
        return;
    if (ground) {
        auto built = builders.ground.build(
            {triangles_, {d.origin, GroundUpAxis::positiveY}, d.localBounds, revision},
            d.ground,
            d.groundLimits,
            work,
            memory);
        // One owner/control for immutable geometry, O(1) transfer with no
        // mesh copy. The existing builder accounts for the mesh payload.
        ground_ = {built.status, std::move(built.mesh), built.statistics};
        if (ground_.status != GroundBuildStatus::built || !ground_.mesh
            || ground_.mesh->revision() != revision)
            throw std::runtime_error("Ground preview build refused: "
                                     + std::to_string(static_cast<int>(ground_.status)));
    }
    if (volume) {
        const auto volumeBounds = d.volume->bounds.value_or(d.localBounds);
        if (d.localBounds.classify(volumeBounds.minimum()) != PointRelation::inside
            || d.localBounds.classify(volumeBounds.maximum()) != PointRelation::inside)
            throw std::invalid_argument("Volume outside preview bounds");
        BoxVolumeGeometry geometry(d.platforms, d.obstacles, revision);
        auto built = builders.volume.build(geometry,
                                           {volumeBounds, d.origin, revision},
                                           d.volume->settings,
                                           d.volume->limits,
                                           work,
                                           memory);
        volume_ = {built.status, std::move(built.volume), built.statistics};
        if (volume_.status != VolumeStatus::ready || !volume_.volume
            || volume_.volume->revision() != revision)
            throw std::runtime_error("Volume preview build refused: "
                                     + std::to_string(static_cast<int>(volume_.status)));
    }
}
} // namespace rgn::studio

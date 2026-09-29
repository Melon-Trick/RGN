#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/native_api.h>
#if defined(BEYONDTHESTARS_HAS_GROUND)
    #include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#endif

#include <beyond_the_stars/ffi/queries/path_conversion.h>
#include <beyond_the_stars/ffi/queries/path_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/world/topology/native_portal.h>
#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_corridor.h>
#include <beyond_the_stars/planning/core/navigation_path.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <memory>
#include <span>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

namespace {
using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;

void require(bool condition) {
    if (!condition)
        throw std::invalid_argument("invalid complete path data");
}
bool nonnegative(float value) {
    return std::isfinite(value) && value >= 0;
}
bool clearance(float value) {
    return !std::isnan(value) && value >= 0;
}
std::size_t index(uint64_t value) {
    require(value <= std::numeric_limits<std::size_t>::max());
    return static_cast<std::size_t>(value);
}
template <typename T>
std::span<const T> buffer(const T* data, uint64_t count) {
    require((data || count == 0) && count <= std::numeric_limits<std::size_t>::max() / sizeof(T));
    return {data, index(count)};
}
template <typename Output, typename Input, typename Convert>
std::vector<Output> copy(std::span<const Input> values, Convert convertValue) {
    std::vector<Output> result;
    result.reserve(values.size());
    for (const auto& value : values)
        result.push_back(convertValue(value));
    return result;
}

std::shared_ptr<const NavigationCorridorSnapshot> readSnapshot(const BtsPathDataSnapshot& in) {
    auto out = std::make_shared<NavigationCorridorSnapshot>();
    out->domain = NavDomain::fromValue(in.domain);
    out->source = in.source;
    out->revision = in.revision;
    out->referenceFrame = in.reference_frame;
    out->frameRevision = in.frame_revision;
    out->bakedAgentRadius = in.baked_agent_radius;
    out->bakedAgentHeight = in.baked_agent_height;
    out->bakedVerticalResolution = in.baked_vertical_resolution;
    require(in.geometry <= static_cast<uint32_t>(NavigationCorridorGeometry::volume));
    out->geometry = static_cast<NavigationCorridorGeometry>(in.geometry);
    out->vertices =
        copy<Vec3>(buffer(in.vertices, in.vertex_count), [](auto v) { return convert(v); });
    out->triangles = copy<std::array<std::size_t, 3>>(
        buffer(in.triangles, in.triangle_count), [](const auto& t) {
            return std::array<std::size_t, 3>{
                index(t.vertices[0]), index(t.vertices[1]), index(t.vertices[2])};
        });
    out->cells = copy<NavigationCorridorCell>(buffer(in.cells, in.cell_count), [](const auto& c) {
        require(c.reserved == 0 && c.transition <= 1);
        return NavigationCorridorCell{c.reference,
                                      index(c.first_vertex),
                                      index(c.boundary_vertex_count),
                                      index(c.vertex_count),
                                      index(c.first_triangle),
                                      index(c.triangle_count),
                                      c.transition != 0};
    });
    require(out->valid());
    return out;
}

Path read(const BtsNavigationPathData& in) {
    Path out;
    const auto& s = in.summary;
    require(nonnegative(s.cost) && nonnegative(s.length) && clearance(s.minimum_clearance)
            && s.hierarchy_fallback <= 1 && s.reverted_to_raw_path <= 1 && s.reserved == 0
            && (s.hierarchy_layer == UINT32_MAX || s.hierarchy_layer < NodeAddress::invalidLayer));
    out.cost = s.cost;
    out.length = s.length;
    out.minimumClearance = s.minimum_clearance;
    out.hierarchyLayer = s.hierarchy_layer == UINT32_MAX
                             ? NodeAddress::invalidLayer
                             : static_cast<LayerIndex>(s.hierarchy_layer);
    out.expandedNodes = index(s.expanded_nodes);
    out.lineOfSightChecks = index(s.line_of_sight_checks);
    out.volumeRevision = s.volume_revision;
    out.hierarchyExpandedNodes = index(s.hierarchy_expanded_nodes);
    out.hierarchyFallback = s.hierarchy_fallback != 0;
    out.postProcess = {index(s.raw_point_count),
                       index(s.final_point_count),
                       index(s.shortcut_attempts),
                       index(s.accepted_shortcuts),
                       index(s.smoothing_attempts),
                       index(s.accepted_smooth_segments),
                       index(s.validation_samples),
                       s.reverted_to_raw_path != 0};
    out.points = copy<PathPoint>(buffer(in.points, in.point_count), [](const auto& p) {
        require(p.reserved == 0 && convert(p.position).finite() && convert(p.direction).finite()
                && convert(p.facing_direction).finite() && clearance(p.clearance)
                && nonnegative(p.curvature) && nonnegative(p.recommended_speed));
        return PathPoint{convert(p.position),
                         p.volume,
                         {p.voxel.x, p.voxel.y, p.voxel.z},
                         convert(p.direction),
                         convert(p.facing_direction),
                         p.clearance,
                         p.curvature,
                         p.recommended_speed,
                         p.reference_frame};
    });
    out.corridor =
        copy<NavigationPathCorridorSample>(buffer(in.samples, in.sample_count), [](const auto& p) {
            require(p.reserved == 0 && convert(p.center).finite() && clearance(p.available_radius));
            return NavigationPathCorridorSample{convert(p.center),
                                                {p.voxel.x, p.voxel.y, p.voxel.z},
                                                p.available_radius,
                                                p.volume,
                                                p.reference_frame};
        });
    out.volumeRevisions = copy<PathVolumeRevision>(
        buffer(in.volume_revisions, in.volume_revision_count),
        [](const auto& r) { return PathVolumeRevision{r.volume, r.revision}; });
    out.referenceFrameRevisions = copy<PathReferenceFrameRevision>(
        buffer(in.frame_revisions, in.frame_revision_count), [](const auto& r) {
            NavigationTransform transform{
                convert(r.translation), convert(r.forward), convert(r.up)};
            require(r.reserved == 0 && transform.valid());
            return PathReferenceFrameRevision{r.frame, r.revision, transform};
        });
    out.portalTraversals =
        copy<PathPortalTraversal>(buffer(in.portals, in.portal_count), [&](const auto& p) {
            const auto portal = nativePortal(p);
            require(p.reserved == 0 && portal.valid() && p.path_point < out.points.size());
            return PathPortalTraversal{portal, index(p.path_point)};
        });
    out.discontinuities = copy<NavigationPathDiscontinuity>(
        buffer(in.discontinuities, in.discontinuity_count), [](const auto& d) {
            return NavigationPathDiscontinuity{
                d.source, d.reference, index(d.entry_path_point), index(d.exit_path_point)};
        });
    require(validPathDiscontinuities(out));
    std::map<const BtsPathDataSnapshot*, std::shared_ptr<const NavigationCorridorSnapshot>>
        snapshots;
    for (const auto& span : buffer(in.spans, in.span_count)) {
        require(span.snapshot && span.first_path_point <= span.last_path_point
                && span.last_path_point < out.points.size());
        auto [it, inserted] = snapshots.try_emplace(span.snapshot);
        if (inserted)
            it->second = readSnapshot(*span.snapshot);
        NavigationCorridorView view{it->second,
                                    index(span.first_cell),
                                    span.cell_count == UINT64_MAX ? NavigationCorridorView::allCells
                                                                  : index(span.cell_count)};
        require(view.valid());
        out.topology.emplace_back(
            index(span.first_path_point), index(span.last_path_point), std::move(view));
    }
    return out;
}

struct SnapshotCopy {
    BtsPathDataSnapshot data{};
    std::vector<BtsVec3> vertices;
    std::vector<BtsNavigationCorridorTriangle> triangles;
    std::vector<BtsNavigationCorridorCell> cells;
    explicit SnapshotCopy(const NavigationCorridorSnapshot& in) {
        vertices =
            copy<BtsVec3>(std::span<const Vec3>(in.vertices), [](auto v) { return convert(v); });
        triangles = copy<BtsNavigationCorridorTriangle>(std::span(in.triangles), [](const auto& t) {
            return BtsNavigationCorridorTriangle{{t[0], t[1], t[2]}};
        });
        cells = copy<BtsNavigationCorridorCell>(std::span(in.cells), [](const auto& c) {
            return BtsNavigationCorridorCell{c.reference,
                                             c.firstVertex,
                                             c.boundaryVertexCount,
                                             c.vertexCount,
                                             c.firstTriangle,
                                             c.triangleCount,
                                             c.transition ? 1U : 0U,
                                             0};
        });
        data = {in.domain.value(),
                in.source,
                in.revision,
                in.referenceFrame,
                in.frameRevision,
                in.bakedAgentRadius,
                in.bakedAgentHeight,
                in.bakedVerticalResolution,
                static_cast<uint32_t>(in.geometry),
                vertices.size(),
                vertices.data(),
                triangles.size(),
                triangles.data(),
                cells.size(),
                cells.data()};
    }
};
} // namespace

struct BtsNavigationPathDataOwner {
    BtsNavigationPathData data{};
    std::vector<BtsPathDataPoint> points;
    std::vector<BtsPathDataSample> samples;
    std::vector<BtsPathDataRevision> revisions;
    std::vector<BtsPathDataFrame> frames;
    std::vector<BtsPathDataPortal> portals;
    std::vector<BtsPathDataDiscontinuity> discontinuities;
    std::vector<BtsPathDataSpan> spans;
    std::map<const NavigationCorridorSnapshot*, SnapshotCopy> snapshots;

    explicit BtsNavigationPathDataOwner(const beyond_the_stars::Path& in) {
        data.struct_size = sizeof(data);
        data.struct_version = BTS_NATIVE_STRUCT_VERSION_1;
        const auto& s = in.postProcess;
        data.summary = {in.cost,
                        in.length,
                        in.minimumClearance,
                        in.hierarchyLayer == NodeAddress::invalidLayer
                            ? UINT32_MAX
                            : static_cast<uint32_t>(in.hierarchyLayer),
                        in.expandedNodes,
                        in.lineOfSightChecks,
                        in.volumeRevision,
                        in.hierarchyExpandedNodes,
                        in.hierarchyFallback ? 1U : 0U,
                        0,
                        s.rawPointCount,
                        s.finalPointCount,
                        s.shortcutAttempts,
                        s.acceptedShortcuts,
                        s.smoothingAttempts,
                        s.acceptedSmoothSegments,
                        s.validationSamples,
                        s.revertedToRawPath ? 1U : 0U};
        points = copy<BtsPathDataPoint>(std::span(in.points), [](const auto& p) {
            return BtsPathDataPoint{convert(p.position),
                                    {p.voxel.x, p.voxel.y, p.voxel.z},
                                    p.volume,
                                    convert(p.direction),
                                    convert(p.facingDirection),
                                    p.clearance,
                                    p.curvature,
                                    p.recommendedSpeed,
                                    0,
                                    p.referenceFrame};
        });
        samples = copy<BtsPathDataSample>(std::span(in.corridor), [](const auto& p) {
            return BtsPathDataSample{convert(p.center),
                                     {p.voxel.x, p.voxel.y, p.voxel.z},
                                     p.availableRadius,
                                     0,
                                     p.volume,
                                     p.referenceFrame};
        });
        revisions = copy<BtsPathDataRevision>(std::span(in.volumeRevisions), [](const auto& r) {
            return BtsPathDataRevision{r.volume, r.revision};
        });
        frames = copy<BtsPathDataFrame>(std::span(in.referenceFrameRevisions), [](const auto& r) {
            return BtsPathDataFrame{r.frame,
                                    r.revision,
                                    convert(r.transform.translation),
                                    convert(r.transform.forward),
                                    convert(r.transform.up),
                                    0};
        });
        portals = copy<BtsPathDataPortal>(std::span(in.portalTraversals), [](const auto& p) {
            auto result = hostPortal<BtsPathDataPortal>(p.portal);
            result.path_point = p.pathPointIndex;
            return result;
        });
        discontinuities =
            copy<BtsPathDataDiscontinuity>(std::span(in.discontinuities), [](const auto& d) {
                return BtsPathDataDiscontinuity{
                    d.source, d.reference, d.entryPathPoint, d.exitPathPoint};
            });
        for (const auto& span : in.topology) {
            require(span.geometry.snapshot != nullptr);
            const auto [it, inserted] =
                snapshots.try_emplace(span.geometry.snapshot.get(), *span.geometry.snapshot);
            (void)inserted;
            spans.push_back({&it->second.data,
                             span.geometry.firstCell,
                             span.geometry.cellCount == NavigationCorridorView::allCells
                                 ? UINT64_MAX
                                 : span.geometry.cellCount,
                             span.firstPathPoint,
                             span.lastPathPoint});
        }
        data.point_count = points.size();
        data.points = points.data();
        data.sample_count = samples.size();
        data.samples = samples.data();
        data.volume_revision_count = revisions.size();
        data.volume_revisions = revisions.data();
        data.frame_revision_count = frames.size();
        data.frame_revisions = frames.data();
        data.portal_count = portals.size();
        data.portals = portals.data();
        data.span_count = spans.size();
        data.spans = spans.data();
        data.discontinuity_count = discontinuities.size();
        data.discontinuities = discontinuities.data();
    }
};

extern "C" {
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_path_create_data(const BtsNavigationPathData* data, BtsNavigationPath** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null path output");
    *output = nullptr;
    if (!validStructure(data, sizeof(*data)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid path data header");
    return protect([&]() -> BtsNavigationStatus {
        try {
            auto result = std::make_unique<BtsNavigationPath>();
            result->value = read(*data);
            *output = result.release();
            return BTS_NAVIGATION_SUCCESS;
        } catch (const std::invalid_argument& error) {
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, error.what());
        }
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_path_capture_data(const BtsNavigationPath* path,
                                 BtsNavigationPathData* output,
                                 BtsNavigationPathDataOwner** owner) {
    if (!owner)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null path data owner");
    *owner = nullptr;
    if (!path || !validStructure(output, sizeof(*output)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid path data capture");
    return protect([&]() -> BtsNavigationStatus {
        auto result = std::make_unique<BtsNavigationPathDataOwner>(path->value);
        *output = result->data;
        *owner = result.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}
void BTS_NATIVE_CALL bts_navigation_path_data_destroy(BtsNavigationPathDataOwner* owner) {
    delete owner;
}
} // extern "C"

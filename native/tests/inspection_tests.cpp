#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/world/navigation_reference_frame_system.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_inspection.h>
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/providers/volume_navigation_provider.h>
#include <beyond_the_stars/navigation/surface/surface_navigation_provider.h>
#include <beyond_the_stars/planning/core/i_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_capabilities.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/planning/search/navigation_path_heuristic_calculator.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>
#include <beyond_the_stars/world/volume/volume.h>
#include <beyond_the_stars/world/volume/volume_build_settings.h>
#if defined(BEYONDTHESTARS_HAS_GROUND)
    #include <beyond_the_stars/engine/streaming/ground/ground_navigation_stream.h>
    #include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#endif
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <set>
#include <vector>

namespace {
using namespace beyond_the_stars;
bool require(bool value, const char* message) {
    if (!value)
        std::cerr << message << '\n';
    return value;
}
bool sharedContract(const INavigationProvider& provider) {
    bool ok = true;
    const auto capabilities = provider.queryCapabilities();
    ok &= require((capabilities.supported | capabilities.adapted | capabilities.unavailable)
                          == allQueryFeatures
                      && (capabilities.supported & capabilities.adapted) == 0
                      && (capabilities.supported & capabilities.unavailable) == 0
                      && (capabilities.adapted & capabilities.unavailable) == 0
                      && capabilities.support(QueryFeature::expansionBudget)
                             == QueryFeatureSupport::supported,
                  "query features must be classified once by each native provider");
    const auto metadata = provider.inspect(InspectionSettings{}.capacity(0));
    ok &= require(metadata.status == InspectionStatus::success && metadata.primitives.empty(),
                  "metadata-only inspection must not materialize geometry");
    ok &= require((metadata.available & ~metadata.supported) == 0, "availability exceeds support");
    for (std::size_t work : {0U, 1U, 7U}) {
        const auto limited = provider.inspect(InspectionSettings{}.work(work));
        ok &= require(limited.workItems <= work, "inspection work admission exceeded");
        if (work == 0)
            ok &= require(limited.primitives.empty()
                              && limited.status == InspectionStatus::budgetExceeded,
                          "zero work must refuse geometry before traversal");
    }
    const auto invalid = provider.inspect(InspectionSettings{}.include(1U << 31U));
    ok &= require(invalid.status == InspectionStatus::invalidRequest && invalid.primitives.empty(),
                  "unknown layer silently ignored");
    for (const auto layer : {InspectionLayer::occupiedCells,
                             InspectionLayer::surface,
                             InspectionLayer::regions,
                             InspectionLayer::partitions,
                             InspectionLayer::links}) {
        const auto selection = inspectionLayer(layer);
        const auto full = provider.inspect(InspectionSettings{}.include(selection).capacity(10000));
        for (std::size_t cap : {0U, 1U, 3U}) {
            const auto limited =
                provider.inspect(InspectionSettings{}.include(selection).capacity(cap));
            ok &= require(limited.primitives.size() <= cap, "output cap exceeded");
            if (cap != 0 && full.primitives.size() > cap)
                ok &= require((limited.truncated & selection) != 0, "missing truncation signal");
            for (const auto& primitive : limited.primitives) {
                ok &= require(primitive.layer == layer, "wrong semantic layer");
                for (const auto point : primitive.points)
                    ok &= require(point.finite(), "nonfinite geometry");
            }
        }
    }
    return ok;
}
bool rejectedPolygonOptions(const INavigationProvider& provider, float scale) {
    std::vector<QueryOptions> rejected(5);
    rejected[0].search.connectivity = 6;
    rejected[1].search.heuristic = Heuristic::manhattan;
    rejected[2].postProcessing.shortcutPath = false;
    rejected[3].postProcessing.smoothingSubdivisions = 2;
    rejected[4].hierarchy.minimumDistanceVoxels = 1;
    bool ok = true;
    for (const auto& options : rejected) {
        const Vec3 start{-scale, 0, 0}, goal{scale, 0, 0};
        ok &= require(provider.findPath(start, goal, options).status == PathStatus::invalidRequest
                          && provider.estimatePath(start, goal, options).status
                                 == PathStatus::invalidRequest,
                      "unsupported active polygon options must fail queries and estimates");
    }
    return ok;
}
class UndeclaredProvider final : public INavigationProvider {
public:
    NavDomain domain() const noexcept override {
        return navigation_domains::ground;
    }
    bool valid() const noexcept override {
        return true;
    }
    Aabb bounds() const noexcept override {
        return {{-1, -1, -1}, {1, 1, 1}};
    }
    PathResult findPath(Vec3, Vec3, const QueryOptions&) const override {
        return {PathStatus::noPath, {}, "test provider"};
    }
};
TriangleSoup floor(float scale, float altitude = 0) {
    return TriangleSoup({{{-4 * scale, -4 * scale, altitude},
                          {4 * scale, -4 * scale, altitude},
                          {4 * scale, 4 * scale, altitude}},
                         {{-4 * scale, -4 * scale, altitude},
                          {4 * scale, 4 * scale, altitude},
                          {-4 * scale, 4 * scale, altitude}}});
}
bool domains() {
    bool ok = true;
    for (const float scale : {.25F, 1.F, 16.F}) {
        VolumeBuildSettings volumeSettings;
        volumeSettings.voxelSize = scale;
        auto volume = Volume::empty(Aabb{{-4 * scale, -4 * scale, -4 * scale},
                                         {4 * scale, 4 * scale, 4 * scale}},
                                    volumeSettings)
                          .volume;
        if (!require(static_cast<bool>(volume), "volume fixture"))
            return false;
        for (int x : {1, 3, 5})
            volume->setOccupied(Int3{x, 2, 3}, true);
        VolumeNavigationProvider flight(volume);
        ok &= sharedContract(flight);
        const auto regions = flight.inspect(
            InspectionSettings{}.include(inspectionLayer(InspectionLayer::regions)).scratch(0));
        ok &= require(regions.status == InspectionStatus::success && !regions.primitives.empty(),
                      "native free volume regions missing");
        double freeCells{};
        std::set<std::uint64_t> references;
        for (const auto& cell : regions.primitives) {
            const auto size = (cell.points[7] - cell.points[0]) / scale;
            freeCells += static_cast<double>(size.x) * static_cast<double>(size.y)
                         * static_cast<double>(size.z);
            ok &= require(cell.region != 0 && references.insert(cell.reference).second,
                          "native region identities collide");
            for (int x : {1, 3, 5}) {
                const auto center = volume->voxelCenter({x, 2, 3});
                ok &= require(center.x <= cell.points[0].x || center.x >= cell.points[7].x
                                  || center.y <= cell.points[0].y || center.y >= cell.points[7].y
                                  || center.z <= cell.points[0].z || center.z >= cell.points[7].z,
                              "free region contains occupied voxel");
            }
        }
        const auto dimensions = volume->dimensions();
        ok &= require(
            std::abs(freeCells
                     - (static_cast<double>(dimensions.x) * dimensions.y * dimensions.z - 3))
                < .001,
            "free region partition does not cover the volume exactly");
        const auto captured = flight.inspect(
            InspectionSettings{}.include(inspectionLayer(InspectionLayer::occupiedCells)));
        ok &= require(captured.primitives.size() == 3, "occupied flight cell count");
        for (const auto& box : captured.primitives) {
            ok &= require(std::abs(distance(box.points[0], box.points[1]) - scale) < scale * 1e-5F,
                          "voxel x extent mismatch");
            ok &= require(std::abs(distance(box.points[0], box.points[4]) - scale) < scale * 1e-5F,
                          "voxel z extent mismatch");
        }
        volume->setOccupied(Int3{1, 2, 3}, false);
        ok &= require(captured.primitives.size() == 3
                          && captured.revision != flight.inspect().revision,
                      "inspection did not retain its generation");
        SurfaceNavigationProvider surface;
        ok &= require(static_cast<bool>(surface.build(floor(scale))), "surface fixture");
        ok &= sharedContract(surface);
        ok &= rejectedPolygonOptions(surface, scale);
        QueryOptions kinematic;
        kinematic.search.algorithm = SearchAlgorithm::kinematicAStar;
        ok &= require(surface.queryCapabilities().support(kinematic.search.algorithm)
                              == QueryFeatureSupport::unavailable
                          && surface.findPath({-scale, 0, 0}, {scale, 0, 0}, kinematic).status
                                 == PathStatus::invalidRequest,
                      "surface must refuse kinematic search rather than ignore body constraints");
        ok &= require(surface.inspect().primitives.size() == 5,
                      "surface triangles, regions and graph bounds");
#if defined(BEYONDTHESTARS_HAS_GROUND)
        GroundNavigationProvider ground;
        GroundBuildSettings settings;
        settings.cellSize = .25F * scale;
        settings.cellHeight = .125F * scale;
        settings.agentRadius = .25F * scale;
        settings.agentHeight = scale;
        settings.maximumClimb = .25F * scale;
        settings.maximumJumpRise = settings.maximumClimb;
        settings.maximumGeneratedLinks = 0;
        settings.maximumVerticesPerPolygon = 3;
        const Aabb bounds{{-4 * scale, -4 * scale, -scale}, {4 * scale, 4 * scale, 4 * scale}};
        ok &= require(static_cast<bool>(ground.build(floor(scale), bounds, settings)),
                      "ground fixture");
        const auto unavailable = ground.inspect(InspectionSettings{}.capacity(0));
        ok &= require((unavailable.supported & 1U) != 0 && (unavailable.available & 1U) == 0,
                      "unretained raster cells must be distinguished from unsupported cells");
        settings.maximumInspectionCells = 4096;
        ok &= require(static_cast<bool>(ground.build(floor(scale), bounds, settings)),
                      "retained ground fixture");
        ok &= sharedContract(ground);
        ok &= rejectedPolygonOptions(ground, scale);
        bool chargedTraversal = false;
        for (const Vec3 start : {Vec3{-2 * scale, -scale, 0}, Vec3{-scale, -2 * scale, 0}}) {
            const Vec3 goal{-start.x, -start.y, 0};
            QueryOptions fixedCost;
            fixedCost.traversal.fixedTraversalCost = 10 * scale;
            const auto baseline = ground.findPath(start, goal);
            const auto charged = ground.findPath(start, goal, fixedCost);
            const auto estimated = ground.estimatePath(start, goal, fixedCost);
            ok &= require(baseline && charged && estimated
                              && std::abs(charged.path.cost - estimated.cost) < .001F * scale,
                          "Ground fixed costs must agree between query and estimate");
            if (baseline && charged)
                chargedTraversal |= charged.path.cost > baseline.path.cost + scale;
        }
        ok &= require(chargedTraversal, "Ground silently ignored fixed traversal cost");
        QueryOptions limited;
        limited.search.maximumExpandedNodes = 1;
        (void)ground.findPath({-2 * scale, -scale, 0}, {2 * scale, scale, 0}, limited);
        std::size_t explored{};
        for (const auto& polygon : ground.debugSnapshot().polygons)
            explored += polygon.explored ? 1U : 0U;
        ok &= require(explored <= 1, "Ground expansion budget only limited output polygons");
        QueryOptions chargedOptions;
        chargedOptions.traversal.fixedTraversalCost = 10 * scale;
        (void)ground.findPath({-2 * scale, -scale, 0}, {2 * scale, scale, 0}, chargedOptions);
        const auto stationary =
            ground.findPath({2 * scale, scale, 0}, {2 * scale, scale, 0}, chargedOptions);
        ok &= require(stationary && stationary.path.cost == 0,
                      "same-polygon query reused the preceding search cost");
        for (const auto& polygon : ground.debugSnapshot().polygons)
            ok &=
                require(!polygon.explored, "same-polygon query reused the preceding search trace");
        ok &= require(ground.queryCapabilities().support(kinematic.search.algorithm)
                              == QueryFeatureSupport::unavailable
                          && ground.findPath({-scale, 0, 0}, {scale, 0, 0}, kinematic).status
                                 == PathStatus::invalidRequest,
                      "ground must refuse kinematic search rather than ignore body constraints");
        QueryOptions heuristic;
        heuristic.policies.heuristicCalculator = std::make_shared<NavigationEuclideanHeuristic>();
        ok &= require(ground.findPath({-scale, 0, 0}, {scale, 0, 0}, heuristic).status
                          == PathStatus::invalidRequest,
                      "ground must refuse voxel heuristic callbacks");
        const auto raster = ground.inspect(
            InspectionSettings{}.include(inspectionLayer(InspectionLayer::occupiedCells)));
        ok &= require(!raster.primitives.empty() && raster.truncated == 0,
                      "Ground raster was not exported");
        for (const auto& cell : raster.primitives)
            ok &= require(cell.points[0].z <= 0 && cell.points[7].z >= 0,
                          "Ground raster does not contain the source plane");
        settings.maximumInspectionCells = 1;
        ok &= require(static_cast<bool>(ground.build(floor(scale, scale), bounds, settings)),
                      "edited Ground fixture");
        const auto clipped = ground.inspect(
            InspectionSettings{}.include(inspectionLayer(InspectionLayer::occupiedCells)));
        ok &= require(clipped.primitives.size() == 1 && (clipped.truncated & 1U) != 0
                          && clipped.primitives[0].points[7].z >= scale,
                      "edited raster or retention cap ignored");
        const auto oldSource = clipped.source;
        auto invalidSettings = settings;
        invalidSettings.cellSize = 0;
        ok &= require(!ground.build(floor(scale), bounds, invalidSettings)
                          && ground.inspect().source == oldSource,
                      "failed rebuild replaced inspection");
#endif
    }
    return ok;
}
bool adapters() {
    bool ok = true;
    auto undeclared = std::make_shared<UndeclaredProvider>();
    NavigationReferenceFrameProvider undeclaredFrame(91, undeclared, {});
    ok &= require(
        undeclaredFrame.queryCapabilities().support(QueryFeature::agentRadius)
                == QueryFeatureSupport::unknown
            && !NavigationEngine::builtinQueryCapabilities(NavDomain::fromName("test.custom")),
        "a custom domain tag must not manufacture built-in capabilities");
    VolumeBuildSettings settings;
    settings.voxelSize = .5F;
    auto volume = Volume::empty(Aabb{{-2, -2, -2}, {2, 2, 2}}, settings).volume;
    volume->setOccupied(Int3{1, 2, 3}, true);
    auto provider = std::make_shared<VolumeNavigationProvider>(volume);
    const auto local = provider->inspect();
    NavigationTransform transform;
    transform.translation = {17, -8, 3};
    transform.forward = {0, 1, 0};
    auto framed = std::make_shared<NavigationReferenceFrameProvider>(19, provider, transform);
    ok &= sharedContract(*framed);
    const auto world = framed->inspect();
    const auto single = framed->inspect(
        InspectionSettings{}.include(inspectionLayer(InspectionLayer::partitions)).capacity(1));
    ok &= require(single.status == InspectionStatus::success && single.primitives.size() == 1
                      && single.workItems == 9
                      && single.primitives[0].points[0]
                             == transform.transformPoint(local.primitives[0].points[0]),
                  "a full output buffer must still transform its retained primitive");
    ok &= require(world.referenceFrame == 19 && world.source == local.source
                      && world.primitives.size() == local.primitives.size(),
                  "frame lost source metadata");
    for (std::size_t i = 0; i < world.primitives.size(); ++i)
        for (std::size_t j = 0; j < inspectionPointCount(world.primitives[i].kind); ++j)
            ok &= require(distance(world.primitives[i].points[j],
                                   transform.transformPoint(local.primitives[i].points[j]))
                              < 1e-5F,
                          "frame must transform every corner, not just the AABB endpoints");
    NavigationEngine engine;
    const auto region = engine.registerProvider(framed);
    if (!require(static_cast<bool>(region), "engine provider fixture"))
        return false;
    const auto exposed = engine.inspect(region.region);
    const auto declared = engine.queryCapabilities(region.region);
    ok &= require(declared && declared->supported == provider->queryCapabilities().supported
                      && !engine.queryCapabilities({}),
                  "Engine and moving frames must preserve provider capability declarations");
    ok &= require(exposed && exposed->source == world.source
                      && exposed->referenceFrame == world.referenceFrame,
                  "engine lost common inspection");
    const auto revision = world.frameRevision;
    transform.translation.z += 5;
    ok &= require(framed->update(transform) && framed->inspect().frameRevision != revision
                      && world.frameRevision == revision,
                  "frame mutation changed retained snapshot");
    return ok;
}
bool surfaceRegions() {
    SurfaceNavigationProvider provider;
    TriangleSoup geometry({{{0, 0, 0}, {1, 0, 0}, {0, 1, 0}},
                           {{1, 0, 0}, {1, 1, 0}, {0, 1, 0}},
                           {{1, 0, 0}, {2, 0, 0}, {1, 1, 0}}});
    if (!require(static_cast<bool>(provider.build(geometry)), "surface component fixture"))
        return false;
    const auto settings = InspectionSettings{}.include(inspectionLayer(InspectionLayer::regions));
    const auto joined = provider.inspect(settings);
    bool ok = require(joined.primitives.size() == 3 && joined.primitives[0].region != 0
                          && joined.primitives[0].region == joined.primitives[2].region,
                      "surface connected patches must share a region");
    if (joined.primitives.size() != 3)
        return false;
    ok &=
        require(provider.setPatchEnabled(joined.primitives[1].reference, false), "disable bridge");
    const auto split = provider.inspect(settings);
    ok &= require(split.primitives.size() == 2
                      && split.primitives[0].region != split.primitives[1].region
                      && split.revision != joined.revision && joined.primitives.size() == 3,
                  "edited components or retained snapshot are incorrect");
    const auto denied = provider.inspect(InspectionSettings(settings).scratch(0));
    ok &= require(denied.status == InspectionStatus::budgetExceeded && denied.primitives.empty()
                      && denied.truncated == inspectionLayer(InspectionLayer::regions),
                  "scratch refusal must not publish partially labelled regions");
    return ok;
}
bool sparseRegions() {
    VolumeBuildSettings settings;
    settings.voxelSize = 1;
    // The native sparse hierarchy spans a power-of-two cube, including empty cells.
    settings.maximumVoxelCount = 1ULL << 42U;
    const auto built = Volume::empty(Aabb{{0, 0, 0}, {16384, 16384, 16384}}, settings);
    if (!require(static_cast<bool>(built), "large sparse region fixture"))
        return false;
    VolumeNavigationProvider provider(built.volume);
    const auto request = InspectionSettings{}
                             .include(inspectionLayer(InspectionLayer::regions))
                             .capacity(4096)
                             .work(4096)
                             .scratch(0);
    const auto empty = provider.inspect(request);
    bool ok = require(empty.status == InspectionStatus::success && empty.workItems == 2
                          && empty.primitives.size() == 1,
                      "empty sparse space must not enumerate its dense voxel grid");
    built.volume->setOccupied(Int3{8191, 8191, 0}, true);
    const auto edited = provider.inspect(request);
    ok &= require(edited.status == InspectionStatus::success && edited.workItems < 4096
                      && edited.primitives.size() > 1 && edited.revision != empty.revision,
                  "sparse region inspection must follow only materialized hierarchy branches");
    double freeVolume{};
    for (const auto& region : edited.primitives) {
        const auto size = region.points[7] - region.points[0];
        freeVolume +=
            static_cast<double>(size.x) * static_cast<double>(size.y) * static_cast<double>(size.z);
    }
    ok &= require(freeVolume == 16384.0 * 16384.0 * 16384.0 - 1.0,
                  "edited sparse regions lost or duplicated free volume");
    return ok;
}
#if defined(BEYONDTHESTARS_HAS_GROUND)
bool streaming() {
    GroundNavigationStream stream;
    GroundBuildSettings build;
    build.maximumGeneratedLinks = 0;
    GroundStreamingSettings tiles;
    tiles.tileSize = 4;
    tiles.asynchronousRefinement = false;
    tiles.coarseCellScale = 1;
    const Aabb bounds{{-4, -4, -1}, {4, 4, 3}};
    if (!require(static_cast<bool>(stream.synchronize(floor(1), bounds, build, tiles)),
                 "stream fixture"))
        return false;
    bool ok = sharedContract(stream);
    const auto before = stream.inspect(InspectionSettings{}.capacity(0));
    build.maximumInspectionCells = 4096;
    const auto rebuilt = stream.synchronize(floor(1), bounds, build, tiles);
    ok &= require(rebuilt && rebuilt.rebuiltTileCount > 1,
                  "inspection retention setting must invalidate all affected tiles");
    ok &= sharedContract(stream);
    const auto capture = stream.inspect(
        InspectionSettings{}.include(inspectionLayer(InspectionLayer::occupiedCells)));
    ok &= require(capture.revision != before.revision && !capture.primitives.empty()
                      && capture.source == 0,
                  "stream capture must identify an aggregate generation");
    bool distinct = false;
    for (const auto& primitive : capture.primitives) {
        ok &= require(primitive.source != 0, "stream primitive lost its provider identity");
        distinct |= primitive.source != capture.primitives.front().source;
    }
    ok &= require(distinct, "stream inspection omitted other tiles");
    return ok;
}
#endif
} // namespace
int main() {
    bool ok = domains() && adapters() && surfaceRegions() && sparseRegions();
#if defined(BEYONDTHESTARS_HAS_GROUND)
    ok &= streaming();
#endif
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}

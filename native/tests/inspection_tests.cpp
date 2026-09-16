#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/world/navigation_reference_frame_system.h>
#include <beyond_the_stars/navigation/foundation/navigation_inspection.h>
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/providers/volume_navigation_provider.h>
#include <beyond_the_stars/navigation/surface/surface_navigation_provider.h>
#include <beyond_the_stars/planning/core/i_navigation_provider.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>
#include <beyond_the_stars/world/volume/volume.h>
#include <beyond_the_stars/world/volume/volume_build_settings.h>
#if defined(BEYONDTHESTARS_HAS_GROUND)
    #include <beyond_the_stars/engine/streaming/ground/ground_navigation_stream.h>
    #include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#endif
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <memory>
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
    const auto metadata = provider.inspect(InspectionSettings{}.capacity(0));
    ok &= require(metadata.status == InspectionStatus::success && metadata.primitives.empty(),
                  "metadata-only inspection must not materialize geometry");
    ok &= require((metadata.available & ~metadata.supported) == 0, "availability exceeds support");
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
        ok &=
            require(surface.inspect().primitives.size() == 3, "surface triangles and graph bounds");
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
    bool ok = domains() && adapters();
#if defined(BEYONDTHESTARS_HAS_GROUND)
    ok &= streaming();
#endif
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}

#include <beyond_the_stars/navigation/providers/volume_navigation_provider.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>
#include <beyond_the_stars/world/volume/volume_builder.h>

#include <chrono>

#include <bts_editor/timing.h>

#include "beyond_the_stars/navigation/foundation/navigation_domain.h"
#include "beyond_the_stars/world/volume/volume_build_settings.h"
#include "build_work.h"

namespace bts_editor::build_detail {
using namespace beyond_the_stars;
bool BuildWork::volume() {
    if (!uses(navigation_domains::volume))
        return true;
    const auto volumeStarted = std::chrono::steady_clock::now();
    VolumeBuildSettings settings;
    settings.voxelSize = input.voxelSize;
    const auto built = VolumeBuilder{}.build(input.bounds, TriangleSoup(input.triangles), settings);
    result.metrics.volumeMs = elapsedMilliseconds(volumeStarted);
    result.message = built.message;
    if (!built)
        return false;
    result.state.volume = built.volume;
    return true;
}
void BuildWork::inspect() {
    const auto debugStarted = std::chrono::steady_clock::now();
    if (result.state.volume)
        result.state.volumeInspection =
            VolumeNavigationProvider(result.state.volume).inspect(input.inspection);
    if (result.state.ground)
        result.state.groundInspection = result.state.ground->inspect(input.inspection);
    result.metrics.debugMs = elapsedMilliseconds(debugStarted);
}
} // namespace bts_editor::build_detail

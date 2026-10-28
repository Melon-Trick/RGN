#include <rgn/navigation/foundation/navigation_types.h>

#include <cmath>
#include <vector>

#include <rgn_editor/actors/actions/settings.h>

namespace rgn_editor {
bool ActorActionSettings::valid() const noexcept {
    return std::isfinite(timeoutSeconds) && timeoutSeconds > 0 && std::isfinite(gravityAcceleration)
           && gravityAcceleration > 0 && std::isfinite(sampleSeconds) && sampleSeconds > 0
           && std::isfinite(upperEdgeClearance)
           && upperEdgeClearance >= 0
           // Structural storage/representation bound, not an additional behavioral cap.
           && maximumActionPoints <= std::vector<rgn::Vec3>{}.max_size();
}
} // namespace rgn_editor

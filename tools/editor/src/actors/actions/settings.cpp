#include <rgn/navigation/foundation/navigation_types.h>

#include <algorithm>
#include <cmath>
#include <vector>

#include <rgn_editor/actors/actions/settings.h>

namespace rgn_editor {
bool ActorActionSettings::valid() const noexcept {
    return std::isfinite(timeoutSeconds) && timeoutSeconds > 0 && std::isfinite(gravityAcceleration)
           && gravityAcceleration > 0 && std::isfinite(sampleSeconds) && sampleSeconds > 0
           && std::isfinite(upperEdgeClearance) && upperEdgeClearance >= 0
           && std::isfinite(accessProjectionCells)
           && accessProjectionCells >= 0
           // Structural storage/representation bound, not an additional behavioral cap.
           && maximumActionPoints <= std::vector<rgn::Vec3>{}.max_size();
}
bool ActorActionSettings::permitsAccessProjection(rgn::Vec3 requested,
                                                  rgn::Vec3 proposed,
                                                  float cellSize,
                                                  float cellHeight) const noexcept {
    if (!valid() || !requested.finite() || !proposed.finite() || !std::isfinite(cellSize)
        || cellSize <= 0 || !std::isfinite(cellHeight) || cellHeight <= 0)
        return false;
    // Fixed three-dimensional calculation: O(1) time/auxiliary memory, no
    // allocation, callback or reclamation. Double differences/hypot avoid the
    // float squared norm's overflow/underflow: zero admits only coincident points.
    // Products of two finite floats fit in double. This preserves the legacy
    // two-cell allowance mathematically, without treating provider uncertainty
    // as user permission or weakening the subsequent body/route checks.
    const double radius = static_cast<double>(std::max(cellSize, cellHeight))
                          * static_cast<double>(accessProjectionCells);
    const double distance =
        std::hypot(static_cast<double>(proposed.x) - static_cast<double>(requested.x),
                   static_cast<double>(proposed.y) - static_cast<double>(requested.y),
                   static_cast<double>(proposed.z) - static_cast<double>(requested.z));
    return distance <= radius;
}
} // namespace rgn_editor

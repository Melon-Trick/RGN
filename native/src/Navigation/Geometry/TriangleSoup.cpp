#include <BeyondTheStars/Navigation/Geometry/TriangleSoup.h>

namespace beyond_the_stars {

void TriangleSoup::forEachTriangle(
    const std::function<void(const Triangle&)>& visitor) const {
    for (const Triangle& triangle : triangles_) visitor(triangle);
}

} // namespace beyond_the_stars

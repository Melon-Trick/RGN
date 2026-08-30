#include <beyond_the_stars/navigation/geometry/triangle_soup.h>

namespace beyond_the_stars {

void TriangleSoup::forEachTriangle(const std::function<void(const Triangle&)>& visitor) const {
    for (const Triangle& triangle : triangles_)
        visitor(triangle);
}

} // namespace beyond_the_stars

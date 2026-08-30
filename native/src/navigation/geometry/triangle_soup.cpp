#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/geometry/triangle_soup.h>

#include <functional>

namespace beyond_the_stars {

void TriangleSoup::forEachTriangle(const std::function<void(const Triangle&)>& visitor) const {
    for (const Triangle& triangle : triangles_)
        visitor(triangle);
}

} // namespace beyond_the_stars

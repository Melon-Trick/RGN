#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/world/geometry/triangle_soup.h>

#include <functional>

namespace rgn {

void TriangleSoup::forEachTriangle(const std::function<void(const Triangle&)>& visitor) const {
    for (const Triangle& triangle : triangles_)
        visitor(triangle);
}

} // namespace rgn

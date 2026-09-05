#include <beyond_the_stars/world/geometry/triangle_soup.h>
#include <beyond_the_stars/world/spatial/spatial_math.h>

#include <cstddef>

int main() {
    using namespace beyond_the_stars;
    const TriangleSoup soup;
    std::size_t visited = 0;
    soup.forEachTriangle([&visited](const Triangle&) { ++visited; });
    const Int3 position{17, 23, 41};
    const Int3 decoded = spatialDecode(spatialEncode(position));
    return visited == 0 && soup.contiguousTriangles().empty() && decoded.x == position.x
                   && decoded.y == position.y && decoded.z == position.z
               ? 0
               : 1;
}

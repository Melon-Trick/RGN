#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>

#include "ground_builder.h"

namespace rgnGroundBuildMeshInternal
{

inline constexpr int vertexBucketCount = 1 << 12;

// Branch-based cyclic indexing avoids integer division in the triangulation hot path.
inline int prev(int index, int count) noexcept
{
	return index > 0 ? index - 1 : count - 1;
}

inline int next(int index, int count) noexcept
{
	return index + 1 < count ? index + 1 : 0;
}

// Grid-local coordinates are nonnegative int32 values (encoded mesh coordinates
// are uint16). Widen BEFORE subtraction/multiplication. Each difference is at
// most INT_MAX; two products/squares fit int64: 2*(2^31-1)^2 < 2^63-1.
// These exact O(1)-time/O(1)-space primitives share orientation and distance across
// hole bridging, triangulation and polygon merging, without changing tie order.
// No allocation/callback or floating conversion. This repairs overflow, not an
// asymptotic/CPU optimization; full signed-int32 displacements are not the contract.
using CoordinateMeasure = std::int64_t;
static_assert(std::numeric_limits<int>::digits <= 31);

template <class Coordinate>
inline CoordinateMeasure area2(const Coordinate* a, const Coordinate* b,
                               const Coordinate* c) noexcept
{
	const auto bx = static_cast<CoordinateMeasure>(b[0]) - a[0];
	const auto bz = static_cast<CoordinateMeasure>(b[2]) - a[2];
	const auto cx = static_cast<CoordinateMeasure>(c[0]) - a[0];
	const auto cz = static_cast<CoordinateMeasure>(c[2]) - a[2];
	return bx * cz - cx * bz;
}

template <class Coordinate>
inline CoordinateMeasure distanceSquaredXZ(const Coordinate* a, const Coordinate* b) noexcept
{
	const auto dx = static_cast<CoordinateMeasure>(b[0]) - a[0];
	const auto dz = static_cast<CoordinateMeasure>(b[2]) - a[2];
	return dx * dx + dz * dz;
}

struct MeshInputCapacity {
	int vertices{};
	int triangles{};
	int contourVertices{};
};

// Pure preflight of exactly the contours used by BuildPolyMesh. All three stored
// coordinates must fit uint16 before triangulation/narrowing; unused short
// contours need no coordinate storage. Preserve the historical total-input bound
// (<0xfffe), checking by subtraction before adding counts. Large raster dimensions
// alone do not refuse sparse geometry whose active coordinates remain encodable.
// O(C+V) time for C contours/V used vertices, O(1) auxiliary space, no allocation,
// callbacks, publication or mutation of inputs/output. Nullopt is an explicit
// unrepresentable/malformed candidate, never a clamped or wrapped success.
inline std::optional<MeshInputCapacity> prepareMeshInput(const rgnGroundBuildContourSet& contours) noexcept
{
	constexpr int maximumInputVertices = RGN_GROUND_BUILD_MESH_NULL_IDX - 2;
	constexpr int maximumCoordinate = std::numeric_limits<unsigned short>::max();
	if (contours.nconts < 0 || (contours.nconts > 0 && !contours.conts))
		return std::nullopt;
	MeshInputCapacity capacity;
	for (int i = 0; i < contours.nconts; ++i) {
		const auto& contour = contours.conts[i];
		if (contour.nverts < 0)
			return std::nullopt;
		if (contour.nverts < 3)
			continue;
		if (contour.nverts > maximumInputVertices - capacity.vertices || !contour.verts)
			return std::nullopt;
		for (int j = 0; j < contour.nverts; ++j)
			for (int component = 0; component < 3; ++component) {
				const int coordinate = contour.verts[j * 4 + component];
				if (coordinate < 0 || coordinate > maximumCoordinate)
					return std::nullopt;
			}
		capacity.vertices += contour.nverts;
		capacity.triangles += contour.nverts - 2;
		if (contour.nverts > capacity.contourVertices)
			capacity.contourVertices = contour.nverts;
	}
	return capacity;
}

inline bool left(const int* a, const int* b, const int* c) noexcept
{
	return area2(a, b, c) < 0;
}

inline bool leftOn(const int* a, const int* b, const int* c) noexcept
{
	return area2(a, b, c) <= 0;
}

inline bool collinear(const int* a, const int* b, const int* c) noexcept
{
	return area2(a, b, c) == 0;
}

inline bool between(const int* a, const int* b, const int* c) noexcept
{
	if (!collinear(a, b, c))
		return false;
	if (a[0] != b[0])
		return ((a[0] <= c[0]) && (c[0] <= b[0]))
		       || ((a[0] >= c[0]) && (c[0] >= b[0]));
	return ((a[2] <= c[2]) && (c[2] <= b[2]))
	       || ((a[2] >= c[2]) && (c[2] >= b[2]));
}

inline bool intersectProp(const int* a, const int* b, const int* c, const int* d) noexcept
{
	if (collinear(a, b, c) || collinear(a, b, d) || collinear(c, d, a)
		|| collinear(c, d, b))
		return false;
	return (left(a, b, c) ^ left(a, b, d)) && (left(c, d, a) ^ left(c, d, b));
}

inline bool intersect(const int* a, const int* b, const int* c, const int* d) noexcept
{
	return intersectProp(a, b, c, d) || between(a, b, c) || between(a, b, d)
	       || between(c, d, a) || between(c, d, b);
}

inline bool vequal(const int* a, const int* b) noexcept
{
	return a[0] == b[0] && a[2] == b[2];
}

constexpr std::size_t checkedProduct(std::size_t first, std::size_t second) noexcept
{
	if (first == 0U || second == 0U)
		return 0U;
	if (first > std::numeric_limits<std::size_t>::max() / second)
		return std::numeric_limits<std::size_t>::max();
	return first * second;
}

template <typename Count>
constexpr std::size_t bufferCount(Count count) noexcept
{
	return count > 0 ? static_cast<std::size_t>(count) : 0U;
}

template <typename First, typename Second>
constexpr std::size_t bufferCount(First first, Second second) noexcept
{
	return checkedProduct(bufferCount(first), bufferCount(second));
}

template <typename First, typename Second, typename Third>
constexpr std::size_t bufferCount(First first, Second second, Third third) noexcept
{
	return checkedProduct(bufferCount(first, second), bufferCount(third));
}

template <typename Value, typename Count>
constexpr std::size_t bufferBytes(Count count) noexcept
{
	return checkedProduct(sizeof(Value), bufferCount(count));
}

template <typename Value, typename First, typename Second>
constexpr std::size_t bufferBytes(First first, Second second) noexcept
{
	return checkedProduct(sizeof(Value), bufferCount(first, second));
}

template <typename Value, typename First, typename Second, typename Third>
constexpr std::size_t bufferBytes(First first, Second second, Third third) noexcept
{
	return checkedProduct(sizeof(Value), bufferCount(first, second, third));
}

template <typename Value, typename Index>
Value* bufferAt(Value* buffer, Index index, int stride = 1) noexcept
{
	return buffer + static_cast<std::ptrdiff_t>(index) * static_cast<std::ptrdiff_t>(stride);
}

bool buildMeshAdjacency(unsigned short* polys, int npolys, int nverts, int vertsPerPoly);

unsigned short addVertex(unsigned short x,
                         unsigned short y,
                         unsigned short z,
                         unsigned short* verts,
                         int* firstVert,
                         int* nextVert,
                         int& nv);

int triangulate(int n, const int* verts, int* indices, int* tris);

int countPolyVerts(const unsigned short* p, int nvp);

CoordinateMeasure getPolyMergeValue(unsigned short* pa,
                      unsigned short* pb,
                      const unsigned short* verts,
                      int& ea,
                      int& eb,
                      int nvp);

struct PolyMergeCandidate { CoordinateMeasure value{}; int first{}, second{}, firstEdge{}, secondEdge{}; };
PolyMergeCandidate findBestPolyMerge(unsigned short* polygons, int count, const unsigned short* vertices, int nvp);

void mergePolyVerts(unsigned short* pa,
                    unsigned short* pb,
                    int ea,
                    int eb,
                    unsigned short* tmp,
                    int nvp);

bool canRemoveVertex(rgnGroundBuildContext* ctx,
                     rgnGroundBuildPolyMesh& mesh,
                     unsigned short rem);

bool removeVertex(rgnGroundBuildContext* ctx,
                  rgnGroundBuildPolyMesh& mesh,
                  unsigned short rem,
                  int maxTris);

}  // namespace rgnGroundBuildMeshInternal

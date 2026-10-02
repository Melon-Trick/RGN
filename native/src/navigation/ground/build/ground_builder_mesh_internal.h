#pragma once

#include <cstddef>
#include <limits>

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

inline int area2(const int* a, const int* b, const int* c) noexcept
{
	return (b[0] - a[0]) * (c[2] - a[2]) - (c[0] - a[0]) * (b[2] - a[2]);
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

int getPolyMergeValue(unsigned short* pa,
                      unsigned short* pb,
                      const unsigned short* verts,
                      int& ea,
                      int& eb,
                      int nvp);

struct PolyMergeCandidate { int value{}, first{}, second{}, firstEdge{}, secondEdge{}; };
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

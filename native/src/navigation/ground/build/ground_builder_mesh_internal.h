#pragma once

#include <cstddef>

#include "ground_builder.h"

namespace btsGroundBuildMeshInternal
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

constexpr std::size_t bufferCount(int count) noexcept
{
	return static_cast<std::size_t>(count);
}

constexpr std::size_t bufferCount(int first, int second) noexcept
{
	return bufferCount(first) * bufferCount(second);
}

constexpr std::size_t bufferCount(int first, int second, int third) noexcept
{
	return bufferCount(first, second) * bufferCount(third);
}

template <typename Value>
Value* bufferAt(Value* buffer, int index, int stride = 1) noexcept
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

void mergePolyVerts(unsigned short* pa,
                    unsigned short* pb,
                    int ea,
                    int eb,
                    unsigned short* tmp,
                    int nvp);

bool canRemoveVertex(btsGroundBuildContext* ctx,
                     btsGroundBuildPolyMesh& mesh,
                     unsigned short rem);

bool removeVertex(btsGroundBuildContext* ctx,
                  btsGroundBuildPolyMesh& mesh,
                  unsigned short rem,
                  int maxTris);

}  // namespace btsGroundBuildMeshInternal

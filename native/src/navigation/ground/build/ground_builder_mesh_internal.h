#pragma once

#include <cstddef>

#include "ground_builder.h"

namespace btsGroundBuildMeshInternal
{

inline constexpr int vertexBucketCount = 1 << 12;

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

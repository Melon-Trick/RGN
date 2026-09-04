//
// Copyright (c) 2009-2010 Mikko Mononen memon@inside.org
// Substantially modified by BeyondTheStars contributors in 2026.
//
// This software is provided 'as-is', without any express or implied
// warranty.  In no event will the authors be held liable for any damages
// arising from the use of this software.
// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:
// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.
//
#include "ground_builder.h"
#include "ground_builder_allocation.h"
#include "ground_builder_mesh_internal.h"

#include <cstring>
#include <limits>

namespace
{

constexpr int VERTEX_COMPONENT_COUNT = 3;
constexpr int DETAIL_RECORD_COMPONENT_COUNT = 4;

bool accumulateCount(int& total, const int value) noexcept
{
	if (value < 0 || total > std::numeric_limits<int>::max() - value)
		return false;
	total += value;
	return true;
}

} // namespace

bool btsGroundBuildMergePolyMeshDetails(btsGroundBuildContext* ctx,
										btsGroundBuildPolyMeshDetail** meshes,
										const int nmeshes,
										btsGroundBuildPolyMeshDetail& mesh)
{
	if (ctx == nullptr || nmeshes < 0 || (nmeshes > 0 && meshes == nullptr))
		return false;
	if (mesh.meshes != nullptr || mesh.verts != nullptr || mesh.tris != nullptr)
	{
		ctx->log(BTS_GROUND_BUILD_LOG_ERROR,
			"btsGroundBuildMergePolyMeshDetails: destination mesh must be empty.");
		return false;
	}

	btsGroundBuildScopedTimer timer(ctx, BTS_GROUND_BUILD_TIMER_MERGE_POLYMESHDETAIL);
	int maximumVertices = 0;
	int maximumTriangles = 0;
	int maximumMeshes = 0;
	for (int i = 0; i < nmeshes; ++i)
	{
		const btsGroundBuildPolyMeshDetail* const detail = meshes[i];
		if (detail == nullptr)
			continue;
		if (detail->nverts < 0 || detail->ntris < 0 || detail->nmeshes < 0
			|| (detail->nverts > 0 && detail->verts == nullptr)
			|| (detail->ntris > 0 && detail->tris == nullptr)
			|| (detail->nmeshes > 0 && detail->meshes == nullptr))
		{
			ctx->log(BTS_GROUND_BUILD_LOG_ERROR,
				"btsGroundBuildMergePolyMeshDetails: invalid source detail mesh.");
			return false;
		}
		if (!accumulateCount(maximumVertices, detail->nverts)
			|| !accumulateCount(maximumTriangles, detail->ntris)
			|| !accumulateCount(maximumMeshes, detail->nmeshes))
		{
			ctx->log(BTS_GROUND_BUILD_LOG_ERROR,
				"btsGroundBuildMergePolyMeshDetails: aggregate size overflow.");
			return false;
		}
	}

	using btsGroundBuildMeshInternal::bufferAt;
	using btsGroundBuildMeshInternal::bufferBytes;
	btsGroundBuildScopedDelete<unsigned int> mergedMeshes(maximumMeshes > 0
		? static_cast<unsigned int*>(btsGroundBuildAlloc(
			bufferBytes<unsigned int>(maximumMeshes, DETAIL_RECORD_COMPONENT_COUNT),
			BTS_GROUND_BUILD_ALLOC_PERM))
		: nullptr);
	btsGroundBuildScopedDelete<float> mergedVertices(maximumVertices > 0
		? static_cast<float*>(btsGroundBuildAlloc(
			bufferBytes<float>(maximumVertices, VERTEX_COMPONENT_COUNT), BTS_GROUND_BUILD_ALLOC_PERM))
		: nullptr);
	btsGroundBuildScopedDelete<unsigned char> mergedTriangles(maximumTriangles > 0
		? static_cast<unsigned char*>(btsGroundBuildAlloc(
			bufferBytes<unsigned char>(maximumTriangles, DETAIL_RECORD_COMPONENT_COUNT),
			BTS_GROUND_BUILD_ALLOC_PERM))
		: nullptr);
	if ((maximumMeshes > 0 && !mergedMeshes) || (maximumVertices > 0 && !mergedVertices)
		|| (maximumTriangles > 0 && !mergedTriangles))
	{
		ctx->log(BTS_GROUND_BUILD_LOG_ERROR,
			"btsGroundBuildMergePolyMeshDetails: out of memory for merged detail data.");
		return false;
	}

	int outputMeshCount = 0;
	int outputVertexCount = 0;
	int outputTriangleCount = 0;
	for (int i = 0; i < nmeshes; ++i)
	{
		const btsGroundBuildPolyMeshDetail* const detail = meshes[i];
		if (detail == nullptr)
			continue;
		for (int j = 0; j < detail->nmeshes; ++j)
		{
			unsigned int* const destination = bufferAt(
				static_cast<unsigned int*>(mergedMeshes), outputMeshCount, DETAIL_RECORD_COMPONENT_COUNT);
			const unsigned int* const source = bufferAt(
				detail->meshes, j, DETAIL_RECORD_COMPONENT_COUNT);
			destination[0] = static_cast<unsigned int>(outputVertexCount) + source[0];
			destination[1] = source[1];
			destination[2] = static_cast<unsigned int>(outputTriangleCount) + source[2];
			destination[3] = source[3];
			++outputMeshCount;
		}

		if (detail->nverts > 0)
		{
			std::memcpy(bufferAt(static_cast<float*>(mergedVertices), outputVertexCount,
					VERTEX_COMPONENT_COUNT),
				detail->verts, bufferBytes<float>(detail->nverts, VERTEX_COMPONENT_COUNT));
		}
		if (detail->ntris > 0)
		{
			std::memcpy(bufferAt(static_cast<unsigned char*>(mergedTriangles), outputTriangleCount,
					DETAIL_RECORD_COMPONENT_COUNT),
				detail->tris, bufferBytes<unsigned char>(detail->ntris, DETAIL_RECORD_COMPONENT_COUNT));
		}
		outputVertexCount += detail->nverts;
		outputTriangleCount += detail->ntris;
	}

	mesh.meshes = mergedMeshes.release();
	mesh.verts = mergedVertices.release();
	mesh.tris = mergedTriangles.release();
	mesh.nmeshes = outputMeshCount;
	mesh.nverts = outputVertexCount;
	mesh.ntris = outputTriangleCount;
	return true;
}

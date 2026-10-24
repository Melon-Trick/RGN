//
// Copyright (c) 2009-2010 Mikko Mononen memon@inside.org
// Substantially modified by RGN contributors in 2026.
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
#include "ground_builder_assertions.h"
#include "ground_builder_mesh_detail_geometry.h"
#include "ground_builder_mesh_internal.h"

#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace
{

using rgnGroundBuildMeshInternal::bufferAt;
using rgnGroundBuildMeshInternal::bufferBytes;
using rgnGroundBuildDetailGeometry::circumcircle;
using rgnGroundBuildDetailGeometry::cross2;
using rgnGroundBuildDetailGeometry::distance2;
using rgnGroundBuildDetailGeometry::pointSegmentDistanceSquared;
using rgnGroundBuildDetailGeometry::pointSegmentDistanceSquared2d;
using rgnGroundBuildDetailGeometry::pointTriangleMeshDistance;
using rgnGroundBuildDetailGeometry::signedPointPolygonDistanceSquared;

constexpr std::uint16_t UNSET_HEIGHT = 0xffffU;
constexpr int DETAIL_VERTEX_COMPONENT_COUNT = 3;
constexpr int DETAIL_TRIANGLE_COMPONENT_COUNT = 4;

struct rgnGroundBuildHeightPatch final
{
	rgnGroundBuildHeightPatch() = default;
	~rgnGroundBuildHeightPatch() { rgnGroundBuildFree(data); }
	rgnGroundBuildHeightPatch(const rgnGroundBuildHeightPatch&) = delete;
	rgnGroundBuildHeightPatch& operator=(const rgnGroundBuildHeightPatch&) = delete;
	rgnGroundBuildHeightPatch(rgnGroundBuildHeightPatch&&) = delete;
	rgnGroundBuildHeightPatch& operator=(rgnGroundBuildHeightPatch&&) = delete;

	std::uint16_t* data{};
	int xmin{};
	int ymin{};
	int width{};
	int height{};
};


std::uint16_t getHeight(const float fx, const float fy, const float fz,
								const float /*cs*/, const float ics, const float ch,
								const int radius, const rgnGroundBuildHeightPatch& hp)
{
	int ix = static_cast<int>(std::floor(fx*ics + 0.01f));
	int iz = static_cast<int>(std::floor(fz*ics + 0.01f));
	ix = rgnGroundBuildClamp(ix-hp.xmin, 0, hp.width - 1);
	iz = rgnGroundBuildClamp(iz-hp.ymin, 0, hp.height - 1);
	std::uint16_t h = hp.data[ix+iz*hp.width];
	if (h == UNSET_HEIGHT)
	{
		// Special case when data might be bad.
		// Walk adjacent cells in a spiral up to 'radius', and look
		// for a pixel which has a valid height.
		int x = 1, z = 0, dx = 1, dz = 0;
		int maxSize = radius * 2 + 1;
		int maxIter = maxSize * maxSize - 1;

		int nextRingIterStart = 8;
		int nextRingIters = 16;

		float dmin = FLT_MAX;
		for (int i = 0; i < maxIter; i++)
		{
			const int nx = ix + x;
			const int nz = iz + z;

			if (nx >= 0 && nz >= 0 && nx < hp.width && nz < hp.height)
			{
				const std::uint16_t nh = hp.data[nx + nz*hp.width];
				if (nh != UNSET_HEIGHT)
				{
					const float d = std::abs(static_cast<float>(nh)*ch - fy);
					if (d < dmin)
					{
						h = nh;
						dmin = d;
					}
				}
			}

			// We are searching in a grid which looks approximately like this:
			//  __________
			// |2 ______ 2|
			// | |1 __ 1| |
			// | | |__| | |
			// | |______| |
			// |__________|
			// We want to find the best height as close to the center cell as possible. This means that
			// if we find a height in one of the neighbor cells to the center, we don't want to
			// expand further out than the 8 neighbors - we want to limit our search to the closest
			// of these "rings", but the best height in the ring.
			// For example, the center is just 1 cell. We checked that at the entrance to the function.
			// The next "ring" contains 8 cells (marked 1 above). Those are all the neighbors to the center cell.
			// The next one again contains 16 cells (marked 2). In general each ring has 8 additional cells, which
			// can be thought of as adding 2 cells around the "center" of each side when we expand the ring.
			// Here we detect if we are about to enter the next ring, and if we are and we have found
			// a height, we abort the search.
			if (i + 1 == nextRingIterStart)
			{
				if (h != UNSET_HEIGHT)
					break;

				nextRingIterStart += nextRingIters;
				nextRingIters += 8;
			}

			if ((x == z) || ((x < 0) && (x == -z)) || ((x > 0) && (x == 1 - z)))
			{
				int tmp = dx;
				dx = -dz;
				dz = tmp;
			}
			x += dx;
			z += dz;
		}
	}
	return h;
}


enum EdgeValues
{
	EV_UNDEF = -1,
	EV_HULL = -2
};

int findEdge(const int* edges, int nedges, int s, int t)
{
	for (int i = 0; i < nedges; i++)
	{
		const int* e = bufferAt(edges, i, DETAIL_TRIANGLE_COMPONENT_COUNT);
		if ((e[0] == s && e[1] == t) || (e[0] == t && e[1] == s))
			return i;
	}
	return EV_UNDEF;
}

int addEdge(rgnGroundBuildContext* ctx, int* edges, int& nedges, const int maxEdges, int s, int t, int l, int r)
{
	if (nedges >= maxEdges)
	{
		ctx->log(RGN_GROUND_BUILD_LOG_ERROR, "addEdge: Too many edges (%d/%d).", nedges, maxEdges);
		return EV_UNDEF;
	}
	
	// Add edge if not already in the triangulation.
	int e = findEdge(edges, nedges, s, t);
	if (e == EV_UNDEF)
	{
		int* edge = bufferAt(edges, nedges, DETAIL_TRIANGLE_COMPONENT_COUNT);
		edge[0] = s;
		edge[1] = t;
		edge[2] = l;
		edge[3] = r;
		return nedges++;
	}
	else
	{
		return EV_UNDEF;
	}
}

void updateLeftFace(int* e, int s, int t, int f)
{
	if (e[0] == s && e[1] == t && e[2] == EV_UNDEF)
		e[2] = f;
	else if (e[1] == s && e[0] == t && e[3] == EV_UNDEF)
		e[3] = f;
}

int overlapSegSeg2d(const float* a, const float* b, const float* c, const float* d)
{
	const float a1 = cross2(a, b, d);
	const float a2 = cross2(a, b, c);
	if (a1*a2 < 0.0f)
	{
		float a3 = cross2(c, d, a);
		float a4 = a3 + a2 - a1;
		if (a3 * a4 < 0.0f)
			return 1;
	}
	return 0;
}

bool overlapEdges(const float* pts, const int* edges, int nedges, int s1, int t1)
{
	for (int i = 0; i < nedges; ++i)
	{
		const int* const edge = bufferAt(edges, i, DETAIL_TRIANGLE_COMPONENT_COUNT);
		const int s0 = edge[0];
		const int t0 = edge[1];
		// Same or connected edges do not overlap.
		if (s0 == s1 || s0 == t1 || t0 == s1 || t0 == t1)
			continue;
		if (overlapSegSeg2d(bufferAt(pts, s0, DETAIL_VERTEX_COMPONENT_COUNT),
				bufferAt(pts, t0, DETAIL_VERTEX_COMPONENT_COUNT),
				bufferAt(pts, s1, DETAIL_VERTEX_COMPONENT_COUNT),
				bufferAt(pts, t1, DETAIL_VERTEX_COMPONENT_COUNT)))
			return true;
	}
	return false;
}

void completeFacet(rgnGroundBuildContext* ctx, const float* pts, int npts, int* edges, int& nedges, const int maxEdges, int& nfaces, int e)
{
	static const float EPS = 1e-5f;
	
	int* edge = bufferAt(edges, e, DETAIL_TRIANGLE_COMPONENT_COUNT);
	
	// Cache s and t.
	int s = 0;
	int t = 0;
	if (edge[2] == EV_UNDEF)
	{
		s = edge[0];
		t = edge[1];
	}
	else if (edge[3] == EV_UNDEF)
	{
		s = edge[1];
		t = edge[0];
	}
	else
	{
		// Edge already completed.
		return;
	}
    
	// Find best point on left of edge.
	int pt = npts;
	float c[3] = {0,0,0};
	float r = -1;
	for (int u = 0; u < npts; ++u)
	{
		if (u == s || u == t) continue;
		if (cross2(bufferAt(pts, s, DETAIL_VERTEX_COMPONENT_COUNT),
				bufferAt(pts, t, DETAIL_VERTEX_COMPONENT_COUNT),
				bufferAt(pts, u, DETAIL_VERTEX_COMPONENT_COUNT)) > EPS)
		{
			if (r < 0)
			{
				// The circle is not updated yet, do it now.
				pt = u;
				circumcircle(bufferAt(pts, s, DETAIL_VERTEX_COMPONENT_COUNT),
					bufferAt(pts, t, DETAIL_VERTEX_COMPONENT_COUNT),
					bufferAt(pts, u, DETAIL_VERTEX_COMPONENT_COUNT), c, r);
				continue;
			}
			const float d = distance2(c, bufferAt(pts, u, DETAIL_VERTEX_COMPONENT_COUNT));
			const float tol = 0.001f;
			if (d > r*(1+tol))
			{
				// Outside current circumcircle, skip.
				continue;
			}
			else if (d < r*(1-tol))
			{
				// Inside safe circumcircle, update circle.
				pt = u;
				circumcircle(bufferAt(pts, s, DETAIL_VERTEX_COMPONENT_COUNT),
					bufferAt(pts, t, DETAIL_VERTEX_COMPONENT_COUNT),
					bufferAt(pts, u, DETAIL_VERTEX_COMPONENT_COUNT), c, r);
			}
			else
			{
				// Inside epsilon circum circle, do extra tests to make sure the edge is valid.
				// s-u and t-u cannot overlap with s-pt nor t-pt if they exists.
				if (overlapEdges(pts, edges, nedges, s,u))
					continue;
				if (overlapEdges(pts, edges, nedges, t,u))
					continue;
				// Edge is valid.
				pt = u;
				circumcircle(bufferAt(pts, s, DETAIL_VERTEX_COMPONENT_COUNT),
					bufferAt(pts, t, DETAIL_VERTEX_COMPONENT_COUNT),
					bufferAt(pts, u, DETAIL_VERTEX_COMPONENT_COUNT), c, r);
			}
		}
	}
	
	// Add new triangle or update edge info if s-t is on hull.
	if (pt < npts)
	{
		// Update face information of edge being completed.
		updateLeftFace(bufferAt(edges, e, DETAIL_TRIANGLE_COMPONENT_COUNT), s, t, nfaces);
		
		// Add new edge or update face info of old edge.
		e = findEdge(edges, nedges, pt, s);
		if (e == EV_UNDEF)
		    addEdge(ctx, edges, nedges, maxEdges, pt, s, nfaces, EV_UNDEF);
		else
		    updateLeftFace(bufferAt(edges, e, DETAIL_TRIANGLE_COMPONENT_COUNT), pt, s, nfaces);
		
		// Add new edge or update face info of old edge.
		e = findEdge(edges, nedges, t, pt);
		if (e == EV_UNDEF)
		    addEdge(ctx, edges, nedges, maxEdges, t, pt, nfaces, EV_UNDEF);
		else
		    updateLeftFace(bufferAt(edges, e, DETAIL_TRIANGLE_COMPONENT_COUNT), t, pt, nfaces);
		
		nfaces++;
	}
	else
	{
		updateLeftFace(bufferAt(edges, e, DETAIL_TRIANGLE_COMPONENT_COUNT), s, t, EV_HULL);
	}
}

void delaunayHull(rgnGroundBuildContext* ctx, const int npts, const float* pts,
						 const int nhull, const int* hull,
						 rgnGroundBuildTempVector<int>& tris, rgnGroundBuildTempVector<int>& edges)
{
	int nfaces = 0;
	int nedges = 0;
	const int maxEdges = npts*10;
	edges.resize(static_cast<rgnGroundBuildSizeType>(maxEdges) * DETAIL_TRIANGLE_COMPONENT_COUNT);
	
	for (int i = 0, j = nhull-1; i < nhull; j=i++)
		addEdge(ctx, edges.data(), nedges, maxEdges, hull[j],hull[i], EV_HULL, EV_UNDEF);
	
	int currentEdge = 0;
	while (currentEdge < nedges)
	{
		const int* const edge = bufferAt(edges.data(), currentEdge, DETAIL_TRIANGLE_COMPONENT_COUNT);
		if (edge[2] == EV_UNDEF)
			completeFacet(ctx, pts, npts, edges.data(), nedges, maxEdges, nfaces, currentEdge);
		if (edge[3] == EV_UNDEF)
			completeFacet(ctx, pts, npts, edges.data(), nedges, maxEdges, nfaces, currentEdge);
		currentEdge++;
	}
	
	// Create tris
	tris.resize(static_cast<rgnGroundBuildSizeType>(nfaces) * DETAIL_TRIANGLE_COMPONENT_COUNT);
	for (int& triangleValue : tris)
		triangleValue = -1;
	
	for (int i = 0; i < nedges; ++i)
	{
		const int* e = bufferAt(edges.data(), i, DETAIL_TRIANGLE_COMPONENT_COUNT);
		if (e[3] >= 0)
		{
			// Left face
			int* t = bufferAt(tris.data(), e[3], DETAIL_TRIANGLE_COMPONENT_COUNT);
			if (t[0] == -1)
			{
				t[0] = e[0];
				t[1] = e[1];
			}
			else if (t[0] == e[1])
				t[2] = e[0];
			else if (t[1] == e[0])
				t[2] = e[1];
		}
		if (e[2] >= 0)
		{
			// Right
			int* t = bufferAt(tris.data(), e[2], DETAIL_TRIANGLE_COMPONENT_COUNT);
			if (t[0] == -1)
			{
				t[0] = e[1];
				t[1] = e[0];
			}
			else if (t[0] == e[0])
				t[2] = e[1];
			else if (t[1] == e[1])
				t[2] = e[0];
		}
	}
	
	for (int i = 0; i < tris.size()/4; ++i)
	{
		int* t = bufferAt(tris.data(), i, DETAIL_TRIANGLE_COMPONENT_COUNT);
		if (t[0] == -1 || t[1] == -1 || t[2] == -1)
		{
			ctx->log(RGN_GROUND_BUILD_LOG_WARNING, "delaunayHull: Removing dangling face %d [%d,%d,%d].", i, t[0],t[1],t[2]);
			t[0] = tris[tris.size()-4];
			t[1] = tris[tris.size()-3];
			t[2] = tris[tris.size()-2];
			t[3] = tris[tris.size()-1];
			tris.resize(tris.size()-4);
			--i;
		}
	}
}

// Calculate minimum extend of the polygon.
float polyMinExtent(const float* verts, const int nverts)
{
	float minDist = FLT_MAX;
	for (int i = 0; i < nverts; i++)
	{
		const int ni = (i+1) % nverts;
		const float* p1 = bufferAt(verts, i, DETAIL_VERTEX_COMPONENT_COUNT);
		const float* p2 = bufferAt(verts, ni, DETAIL_VERTEX_COMPONENT_COUNT);
		float maxEdgeDist = 0;
		for (int j = 0; j < nverts; j++)
		{
			if (j == i || j == ni) continue;
			float d = pointSegmentDistanceSquared2d(
				bufferAt(verts, j, DETAIL_VERTEX_COMPONENT_COUNT), p1,p2);
			maxEdgeDist = rgnGroundBuildMax(maxEdgeDist, d);
		}
		minDist = rgnGroundBuildMin(minDist, maxEdgeDist);
	}
	return rgnGroundBuildSqrt(minDist);
}

using rgnGroundBuildMeshInternal::next;
using rgnGroundBuildMeshInternal::prev;

void triangulateHull(const int /*nverts*/, const float* verts, const int nhull, const int* hull, const int nin, rgnGroundBuildTempVector<int>& tris)
{
	int start = 0, left = 1, right = nhull-1;
	
	// Start from an ear with shortest perimeter.
	// This tends to favor well formed triangles as starting point.
	float dmin = FLT_MAX;
	for (int i = 0; i < nhull; i++)
	{
		if (hull[i] >= nin) continue; // Ears are triangles with original vertices as middle vertex while others are actually line segments on edges
		int pi = prev(i, nhull);
		int ni = next(i, nhull);
		const float* pv = bufferAt(verts, hull[pi], DETAIL_VERTEX_COMPONENT_COUNT);
		const float* cv = bufferAt(verts, hull[i], DETAIL_VERTEX_COMPONENT_COUNT);
		const float* nv = bufferAt(verts, hull[ni], DETAIL_VERTEX_COMPONENT_COUNT);
		const float d = distance2(pv,cv) + distance2(cv,nv) + distance2(nv,pv);
		if (d < dmin)
		{
			start = i;
			left = ni;
			right = pi;
			dmin = d;
		}
	}
	
	// Add first triangle
	tris.push_back(hull[start]);
	tris.push_back(hull[left]);
	tris.push_back(hull[right]);
	tris.push_back(0);
	
	// Triangulate the polygon by moving left or right,
	// depending on which triangle has shorter perimeter.
	// This heuristic was chose empirically, since it seems
	// handle tessellated straight edges well.
	while (next(left, nhull) != right)
	{
		// Check to see if se should advance left or right.
		int nleft = next(left, nhull);
		int nright = prev(right, nhull);
		
		const float* cvleft = bufferAt(verts, hull[left], DETAIL_VERTEX_COMPONENT_COUNT);
		const float* nvleft = bufferAt(verts, hull[nleft], DETAIL_VERTEX_COMPONENT_COUNT);
		const float* cvright = bufferAt(verts, hull[right], DETAIL_VERTEX_COMPONENT_COUNT);
		const float* nvright = bufferAt(verts, hull[nright], DETAIL_VERTEX_COMPONENT_COUNT);
		const float dleft = distance2(cvleft, nvleft) + distance2(nvleft, cvright);
		const float dright = distance2(cvright, nvright) + distance2(cvleft, nvright);
		
		if (dleft < dright)
		{
			tris.push_back(hull[left]);
			tris.push_back(hull[nleft]);
			tris.push_back(hull[right]);
			tris.push_back(0);
			left = nleft;
		}
		else
		{
			tris.push_back(hull[left]);
			tris.push_back(hull[nright]);
			tris.push_back(hull[right]);
			tris.push_back(0);
			right = nright;
		}
	}
}


float getJitterX(const int i)
{
	constexpr std::uint32_t HASH_MULTIPLIER = 0x8da6b343U;
	constexpr std::uint32_t HASH_MASK = 0xffffU;
	constexpr float HASH_SCALE = 65535.0f;
	const auto hash = (static_cast<std::uint32_t>(i) * HASH_MULTIPLIER) & HASH_MASK;
	return (static_cast<float>(hash) / HASH_SCALE * 2.0f) - 1.0f;
}

float getJitterY(const int i)
{
	constexpr std::uint32_t HASH_MULTIPLIER = 0xd8163841U;
	constexpr std::uint32_t HASH_MASK = 0xffffU;
	constexpr float HASH_SCALE = 65535.0f;
	const auto hash = (static_cast<std::uint32_t>(i) * HASH_MULTIPLIER) & HASH_MASK;
	return (static_cast<float>(hash) / HASH_SCALE * 2.0f) - 1.0f;
}

bool onHull(int a, int b, int nhull, int* hull)
{
	// All internal sampled points come after the hull so we can early out for those.
	if (a >= nhull || b >= nhull)
		return false;

	for (int j = nhull - 1, i = 0; i < nhull; j = i++)
	{
		if (a == hull[j] && b == hull[i])
			return true;
	}

	return false;
}

// Find edges that lie on hull and mark them as such.
void setTriFlags(rgnGroundBuildTempVector<int>& tris, int nhull, int* hull)
{
	// Matches RGN_GROUND_QUERY_DETAIL_EDGE_BOUNDARY
	constexpr unsigned int DETAIL_EDGE_BOUNDARY = 0x1U;

	for (int i = 0; i < tris.size(); i += 4)
	{
		int a = tris[i + 0];
		int b = tris[i + 1];
		int c = tris[i + 2];
		unsigned int flags = 0U;
		flags |= (onHull(a, b, nhull, hull) ? DETAIL_EDGE_BOUNDARY : 0U) << 0U;
		flags |= (onHull(b, c, nhull, hull) ? DETAIL_EDGE_BOUNDARY : 0U) << 2U;
		flags |= (onHull(c, a, nhull, hull) ? DETAIL_EDGE_BOUNDARY : 0U) << 4U;
		tris[i + 3] = static_cast<int>(flags);
	}
}

bool buildPolyDetail(rgnGroundBuildContext* ctx, const float* in, const int nin,
							const float sampleDist, const float sampleMaxError,
							const int heightSearchRadius, const rgnGroundBuildCompactHeightfield& chf,
							const rgnGroundBuildHeightPatch& hp, float* verts, int& nverts,
							rgnGroundBuildTempVector<int>& tris, rgnGroundBuildTempVector<int>& edges, rgnGroundBuildTempVector<int>& samples)
{
	static const int MAX_VERTS = 127;
	static const int MAX_TRIS = 255;	// Max tris for delaunay is 2n-2-k (n=num verts, k=num hull verts).
	static const int MAX_VERTS_PER_EDGE = 32;
	// A polygon needs a triangle and must fit the fixed detail-vertex workspace.
	if (nin < 3 || nin > MAX_VERTS)
		return false;

	float edge[(MAX_VERTS_PER_EDGE+1)*3];
	int hull[MAX_VERTS];
	int nhull = 0;
	
	nverts = nin;
	
	for (int i = 0; i < nin; ++i)
		rgnGroundBuildVcopy(bufferAt(verts, i, DETAIL_VERTEX_COMPONENT_COUNT),
			bufferAt(in, i, DETAIL_VERTEX_COMPONENT_COUNT));
	
	edges.clear();
	tris.clear();
	
	const float cs = chf.cs;
	const float ics = 1.0f/cs;
	
	// Calculate minimum extents of the polygon based on input data.
	float minExtent = polyMinExtent(verts, nverts);
	
	// Tessellate outlines.
	// This is done in separate pass in order to ensure
	// seamless height values across the ply boundaries.
	if (sampleDist > 0)
	{
		for (int i = 0, j = nin-1; i < nin; j=i++)
		{
			const float* vj = bufferAt(in, j, DETAIL_VERTEX_COMPONENT_COUNT);
			const float* vi = bufferAt(in, i, DETAIL_VERTEX_COMPONENT_COUNT);
			bool swapped = false;
			// Make sure the segments are always handled in same order
			// using lexological sort or else there will be seams.
			if (std::abs(vj[0]-vi[0]) < 1e-6f)
			{
				if (vj[2] > vi[2])
				{
					rgnGroundBuildSwap(vj,vi);
					swapped = true;
				}
			}
			else
			{
				if (vj[0] > vi[0])
				{
					rgnGroundBuildSwap(vj,vi);
					swapped = true;
				}
			}
			// Create samples along the edge.
			float dx = vi[0] - vj[0];
			float dy = vi[1] - vj[1];
			float dz = vi[2] - vj[2];
			float d = std::sqrt(dx*dx + dz*dz);
			int nn = 1 + static_cast<int>(std::floor(d/sampleDist));
			if (nn >= MAX_VERTS_PER_EDGE) nn = MAX_VERTS_PER_EDGE-1;
			if (nverts+nn >= MAX_VERTS)
				nn = MAX_VERTS-1-nverts;
			
			for (int k = 0; k <= nn; ++k)
			{
				float u = static_cast<float>(k)/static_cast<float>(nn);
				float* pos = bufferAt(edge, k, DETAIL_VERTEX_COMPONENT_COUNT);
				pos[0] = vj[0] + dx*u;
				pos[1] = vj[1] + dy*u;
				pos[2] = vj[2] + dz*u;
				pos[1] = static_cast<float>(
					getHeight(pos[0],pos[1],pos[2], cs, ics, chf.ch, heightSearchRadius, hp))*chf.ch;
			}
			// Simplify samples.
			int idx[MAX_VERTS_PER_EDGE] = {0,nn};
			int nidx = 2;
			for (int k = 0; k < nidx-1; )
			{
				const int a = idx[k];
				const int b = idx[k+1];
				const float* va = bufferAt(edge, a, DETAIL_VERTEX_COMPONENT_COUNT);
				const float* vb = bufferAt(edge, b, DETAIL_VERTEX_COMPONENT_COUNT);
				// Find maximum deviation along the segment.
				float maxd = 0;
				int maxi = -1;
				for (int m = a+1; m < b; ++m)
				{
					float dev = pointSegmentDistanceSquared(
						bufferAt(edge, m, DETAIL_VERTEX_COMPONENT_COUNT),va,vb);
					if (dev > maxd)
					{
						maxd = dev;
						maxi = m;
					}
				}
				// If the max deviation is larger than accepted error,
				// add new point, else continue to next segment.
				if (maxi != -1 && maxd > rgnGroundBuildSqr(sampleMaxError))
				{
					for (int m = nidx; m > k; --m)
						idx[m] = idx[m-1];
					idx[k+1] = maxi;
					nidx++;
				}
				else
				{
					++k;
				}
			}
			
			hull[nhull++] = j;
			// Add new vertices.
			if (swapped)
			{
				for (int k = nidx-2; k > 0; --k)
				{
					rgnGroundBuildVcopy(bufferAt(verts, nverts, DETAIL_VERTEX_COMPONENT_COUNT),
						bufferAt(edge, idx[k], DETAIL_VERTEX_COMPONENT_COUNT));
					hull[nhull++] = nverts;
					nverts++;
				}
			}
			else
			{
				for (int k = 1; k < nidx-1; ++k)
				{
					rgnGroundBuildVcopy(bufferAt(verts, nverts, DETAIL_VERTEX_COMPONENT_COUNT),
						bufferAt(edge, idx[k], DETAIL_VERTEX_COMPONENT_COUNT));
					hull[nhull++] = nverts;
					nverts++;
				}
			}
		}
	}
	
	else
	{
		// Disabling height samples keeps the original outline as the hull.
		// The triangulator still requires initialized cyclic vertex indices.
		// For V original vertices: O(V) writes, O(1) auxiliary/retained memory
		// beyond the existing fixed hull; no allocation or height callback.
		for (int i = 0; i < nin; ++i)
			hull[nhull++] = i;
	}

	// If the polygon minimum extent is small (sliver or small triangle), do not try to add internal points.
	if (minExtent < sampleDist*2.0f)
	{
		triangulateHull(nverts, verts, nhull, hull, nin, tris);
		setTriFlags(tris, nhull, hull);
		return true;
	}
	
	// Tessellate the base mesh.
	// We're using the triangulateHull instead of delaunayHull as it tends to
	// create a bit better triangulation for long thin triangles when there
	// are no internal points.
	triangulateHull(nverts, verts, nhull, hull, nin, tris);
	
	if (tris.size() == 0)
	{
		// Could not triangulate the poly, make sure there is some valid data there.
		ctx->log(RGN_GROUND_BUILD_LOG_WARNING, "buildPolyDetail: Could not triangulate polygon (%d verts).", nverts);
		return true;
	}
	
	if (sampleDist > 0)
	{
		// Create sample locations in a grid.
		float bmin[3], bmax[3];
		rgnGroundBuildVcopy(bmin, in);
		rgnGroundBuildVcopy(bmax, in);
		for (int i = 1; i < nin; ++i)
		{
			rgnGroundBuildVmin(bmin, bufferAt(in, i, DETAIL_VERTEX_COMPONENT_COUNT));
			rgnGroundBuildVmax(bmax, bufferAt(in, i, DETAIL_VERTEX_COMPONENT_COUNT));
		}
		int x0 = static_cast<int>(std::floor(bmin[0]/sampleDist));
		int x1 = static_cast<int>(std::ceil(bmax[0]/sampleDist));
		int z0 = static_cast<int>(std::floor(bmin[2]/sampleDist));
		int z1 = static_cast<int>(std::ceil(bmax[2]/sampleDist));
		samples.clear();
		for (int z = z0; z < z1; ++z)
		{
			for (int x = x0; x < x1; ++x)
			{
				float pt[3];
				pt[0] = static_cast<float>(x)*sampleDist;
				pt[1] = (bmax[1]+bmin[1])*0.5f;
				pt[2] = static_cast<float>(z)*sampleDist;
				// Make sure the samples are not too close to the edges.
				if (signedPointPolygonDistanceSquared(nin,in,pt) > -sampleDist/2) continue;
				samples.push_back(x);
				samples.push_back(getHeight(pt[0], pt[1], pt[2], cs, ics, chf.ch, heightSearchRadius, hp));
				samples.push_back(z);
				samples.push_back(0); // Not added
			}
		}
		
		// Add the samples starting from the one that has the most
		// error. The procedure stops when all samples are added
		// or when the max error is within treshold.
		const int nsamples = static_cast<int>(samples.size()) / 4;
		for (int iter = 0; iter < nsamples; ++iter)
		{
			if (nverts >= MAX_VERTS)
				break;
			
			// Find sample with most error.
			float bestpt[3] = {0,0,0};
			float bestd = 0;
			int besti = -1;
			for (int i = 0; i < nsamples; ++i)
			{
				const int* s = bufferAt(samples.data(), i, DETAIL_TRIANGLE_COMPONENT_COUNT);
				if (s[3]) continue; // skip added.
				float pt[3];
				// The sample location is jittered to get rid of some bad triangulations
				// which are cause by symmetrical data from the grid structure.
				pt[0] = static_cast<float>(s[0])*sampleDist + getJitterX(i)*cs*0.1f;
				pt[1] = static_cast<float>(s[1])*chf.ch;
				pt[2] = static_cast<float>(s[2])*sampleDist + getJitterY(i)*cs*0.1f;
				if (tris.size() == 0) continue;
				float d = pointTriangleMeshDistance(
					pt, verts, tris.data(), static_cast<int>(tris.size()) / 4);
				if (d < 0) continue; // did not hit the mesh.
				if (d > bestd)
				{
					bestd = d;
					besti = i;
					rgnGroundBuildVcopy(bestpt,pt);
				}
			}
			// If the max error is within accepted threshold, stop tesselating.
			if (bestd <= sampleMaxError || besti == -1)
				break;
			// Mark sample as added.
			bufferAt(samples.data(), besti, DETAIL_TRIANGLE_COMPONENT_COUNT)[3] = 1;
			// Add the new sample point.
			rgnGroundBuildVcopy(bufferAt(verts, nverts, DETAIL_VERTEX_COMPONENT_COUNT),bestpt);
			nverts++;
			
			// Rebuild the bounded local triangulation to preserve the global Delaunay invariant.
			// MAX_VERTS caps this scratch work; a local insertion may replace this only when it
			// reproduces identical detail heights and triangle flags for every regression fixture.
			edges.clear();
			tris.clear();
			delaunayHull(ctx, nverts, verts, nhull, hull, tris, edges);
		}
	}
	
	const int ntris = static_cast<int>(tris.size()) / 4;
	if (ntris > MAX_TRIS)
	{
		tris.resize(static_cast<rgnGroundBuildSizeType>(MAX_TRIS)
			* DETAIL_TRIANGLE_COMPONENT_COUNT);
		ctx->log(RGN_GROUND_BUILD_LOG_ERROR, "rgnGroundBuildBuildPolyMeshDetail: Shrinking triangle count from %d to max %d.", ntris, MAX_TRIS);
	}

	setTriFlags(tris, nhull, hull);
	
	return true;
}

void seedArrayWithPolyCenter(rgnGroundBuildContext* ctx, const rgnGroundBuildCompactHeightfield& chf,
									const unsigned short* poly, const int npoly,
									const unsigned short* verts, const int bs,
									rgnGroundBuildHeightPatch& hp, rgnGroundBuildTempVector<int>& array)
{
	// Note: Reads to the compact heightfield are offset by border size (bs)
	// since border size offset is already removed from the polymesh vertices.
	
	static const int offset[9*2] =
	{
		0,0, -1,-1, 0,-1, 1,-1, 1,0, 1,1, 0,1, -1,1, -1,0,
	};
	
	// Find cell closest to a poly vertex
	int startCellX = 0, startCellY = 0, startSpanIndex = -1;
	int dmin = UNSET_HEIGHT;
	for (int j = 0; j < npoly && dmin > 0; ++j)
	{
		for (int k = 0; k < 9 && dmin > 0; ++k)
		{
			const int ax = static_cast<int>(verts[poly[j]*3+0]) + offset[k*2+0];
			const int ay = static_cast<int>(verts[poly[j]*3+1]);
			const int az = static_cast<int>(verts[poly[j]*3+2]) + offset[k*2+1];
			if (ax < hp.xmin || ax >= hp.xmin+hp.width ||
				az < hp.ymin || az >= hp.ymin+hp.height)
				continue;
			
			const rgnGroundBuildCompactCell& c = chf.cells[(ax+bs)+(az+bs)*chf.width];
			for (int i = static_cast<int>(c.index), ni = (c.index+c.count); i < ni && dmin > 0; ++i)
			{
				const rgnGroundBuildCompactSpan& s = chf.spans[i];
				int d = rgnGroundBuildAbs(ay - static_cast<int>(s.y));
				if (d < dmin)
				{
					startCellX = ax;
					startCellY = az;
					startSpanIndex = i;
					dmin = d;
				}
			}
		}
	}
	
	rgnGroundBuildAssert(startSpanIndex != -1);
	// Find center of the polygon
	int pcx = 0, pcy = 0;
	for (int j = 0; j < npoly; ++j)
	{
		pcx += static_cast<int>(verts[poly[j]*3+0]);
		pcy += static_cast<int>(verts[poly[j]*3+2]);
	}
	pcx /= npoly;
	pcy /= npoly;
	
	// Use seeds array as a stack for DFS
	array.clear();
	array.push_back(startCellX);
	array.push_back(startCellY);
	array.push_back(startSpanIndex);

	int dirs[] = { 0, 1, 2, 3 };
	std::memset(hp.data, 0, bufferBytes<std::uint16_t>(hp.width, hp.height));
	// DFS to move to the center. Note that we need a DFS here and can not just move
	// directly towards the center without recording intermediate nodes, even though the polygons
	// are convex. In very rare we can get stuck due to contour simplification if we do not
	// record nodes.
	int cx = -1, cy = -1, ci = -1;
	while (true)
	{
		if (array.size() < 3)
		{
			ctx->log(RGN_GROUND_BUILD_LOG_WARNING, "Walk towards polygon center failed to reach center");
			break;
		}

		ci = array.back(); array.pop_back();
		cy = array.back(); array.pop_back();
		cx = array.back(); array.pop_back();

		if (cx == pcx && cy == pcy)
			break;

		// If we are already at the correct X-position, prefer direction
		// directly towards the center in the Y-axis; otherwise prefer
		// direction in the X-axis
		int directDir = 0;
		if (cx == pcx)
			directDir = rgnGroundBuildGetDirForOffset(0, pcy > cy ? 1 : -1);
		else
			directDir = rgnGroundBuildGetDirForOffset(pcx > cx ? 1 : -1, 0);

		// Push the direct dir last so we start with this on next iteration
		rgnGroundBuildSwap(dirs[directDir], dirs[3]);

		const rgnGroundBuildCompactSpan& cs = chf.spans[ci];
		for (int dir : dirs)
		{
			if (rgnGroundBuildGetCon(cs, dir) == RGN_GROUND_BUILD_NOT_CONNECTED)
				continue;

			int newX = cx + rgnGroundBuildGetDirOffsetX(dir);
			int newY = cy + rgnGroundBuildGetDirOffsetZ(dir);

			int hpx = newX - hp.xmin;
			int hpy = newY - hp.ymin;
			if (hpx < 0 || hpx >= hp.width || hpy < 0 || hpy >= hp.height)
				continue;

			if (hp.data[hpx+hpy*hp.width] != 0)
				continue;

			hp.data[hpx+hpy*hp.width] = 1;
			array.push_back(newX);
			array.push_back(newY);
			array.push_back(static_cast<int>(chf.cells[(newX+bs)+(newY+bs)*chf.width].index) + rgnGroundBuildGetCon(cs, dir));
        }

        rgnGroundBuildSwap(dirs[directDir], dirs[3]);
	}

	array.clear();
	// getHeightData seeds are given in coordinates with borders
	array.push_back(cx+bs);
	array.push_back(cy+bs);
	array.push_back(ci);

	std::memset(hp.data, 0xff, bufferBytes<std::uint16_t>(hp.width, hp.height));
	const rgnGroundBuildCompactSpan& cs = chf.spans[ci];
	hp.data[cx-hp.xmin+(cy-hp.ymin)*hp.width] = cs.y;
}


void push3(rgnGroundBuildTempVector<int>& queue, int v1, int v2, int v3)
{
	queue.resize(queue.size() + 3);
	queue[queue.size() - 3] = v1;
	queue[queue.size() - 2] = v2;
	queue[queue.size() - 1] = v3;
}

void getHeightData(rgnGroundBuildContext* ctx, const rgnGroundBuildCompactHeightfield& chf,
						  const unsigned short* poly, const int npoly,
						  const unsigned short* verts, const int bs,
						  rgnGroundBuildHeightPatch& hp, rgnGroundBuildTempVector<int>& queue,
						  int region)
{
	// Note: Reads to the compact heightfield are offset by border size (bs)
	// since border size offset is already removed from the polymesh vertices.
	
	queue.clear();
	// Mark the full patch as initially unresolved.
	std::memset(hp.data, 0xff, bufferBytes<std::uint16_t>(hp.width, hp.height));

	bool empty = true;
	
	// We cannot sample from this poly if it was created from polys
	// of different regions. If it was then it could potentially be overlapping
	// with polys of that region and the heights sampled here could be wrong.
	if (region != RGN_GROUND_BUILD_MULTIPLE_REGS)
	{
		// Copy the height from the same region, and mark region borders
		// as seed points to fill the rest.
		for (int hy = 0; hy < hp.height; hy++)
		{
			int y = hp.ymin + hy + bs;
			for (int hx = 0; hx < hp.width; hx++)
			{
				int x = hp.xmin + hx + bs;
				const rgnGroundBuildCompactCell& c = chf.cells[x + y*chf.width];
				for (int i = static_cast<int>(c.index), ni = (c.index + c.count); i < ni; ++i)
				{
					const rgnGroundBuildCompactSpan& s = chf.spans[i];
					if (s.reg == region)
					{
						// Store height
						hp.data[hx + hy*hp.width] = s.y;
						empty = false;

						// If any of the neighbours is not in same region,
						// add the current location as flood fill start
						bool border = false;
						for (int dir = 0; dir < 4; ++dir)
						{
							if (rgnGroundBuildGetCon(s, dir) != RGN_GROUND_BUILD_NOT_CONNECTED)
							{
								const int ax = x + rgnGroundBuildGetDirOffsetX(dir);
								const int ay = y + rgnGroundBuildGetDirOffsetZ(dir);
								const int ai = static_cast<int>(chf.cells[ax + ay*chf.width].index) + rgnGroundBuildGetCon(s, dir);
								const rgnGroundBuildCompactSpan& as = chf.spans[ai];
								if (as.reg != region)
								{
									border = true;
									break;
								}
							}
						}
						if (border)
							push3(queue, x, y, i);
						break;
					}
				}
			}
		}
	}
	
	// if the polygon does not contain any points from the current region (rare, but happens)
	// or if it could potentially be overlapping polygons of the same region,
	// then use the center as the seed point.
	if (empty)
		seedArrayWithPolyCenter(ctx, chf, poly, npoly, verts, bs, hp, queue);
	
	static const int RETRACT_SIZE = 256;
	int head = 0;
	
	// We assume the seed is centered in the polygon, so a BFS to collect
	// height data will ensure we do not move onto overlapping polygons and
	// sample wrong heights.
	while (head < queue.size() / 3)
	{
		const int* const queuedCell = bufferAt(queue.data(), head, 3);
		int cx = queuedCell[0];
		int cy = queuedCell[1];
		int ci = queuedCell[2];
		head++;
		if (head >= RETRACT_SIZE)
		{
			head = 0;
			const auto retractedValueCount = static_cast<rgnGroundBuildSizeType>(RETRACT_SIZE) * 3;
			if (queue.size() > retractedValueCount)
			{
				const auto remainingValues = queue.size() - retractedValueCount;
				std::memmove(queue.data(), bufferAt(queue.data(), RETRACT_SIZE, 3),
					bufferBytes<int>(remainingValues));
			}
			queue.resize(queue.size()-retractedValueCount);
		}
		
		const rgnGroundBuildCompactSpan& cs = chf.spans[ci];
		for (int dir = 0; dir < 4; ++dir)
		{
			if (rgnGroundBuildGetCon(cs, dir) == RGN_GROUND_BUILD_NOT_CONNECTED) continue;
			
			const int ax = cx + rgnGroundBuildGetDirOffsetX(dir);
			const int ay = cy + rgnGroundBuildGetDirOffsetZ(dir);
			const int hx = ax - hp.xmin - bs;
			const int hy = ay - hp.ymin - bs;
			
			if (static_cast<unsigned int>(hx) >= static_cast<unsigned int>(hp.width) || static_cast<unsigned int>(hy) >= static_cast<unsigned int>(hp.height))
				continue;
			
			if (hp.data[hx + hy*hp.width] != UNSET_HEIGHT)
				continue;
			
			const int ai = static_cast<int>(chf.cells[ax + ay*chf.width].index) + rgnGroundBuildGetCon(cs, dir);
			const rgnGroundBuildCompactSpan& as = chf.spans[ai];
			
			hp.data[hx + hy*hp.width] = as.y;
			
			push3(queue, ax, ay, ai);
		}
	}
}

} // namespace

using rgnGroundBuildMeshInternal::bufferBytes;

/// @par
///
/// See the #rgnGroundBuildConfig documentation for more information on the configuration parameters.
///
/// @see rgnGroundBuildAllocPolyMeshDetail, rgnGroundBuildPolyMesh, rgnGroundBuildCompactHeightfield, rgnGroundBuildPolyMeshDetail, rgnGroundBuildConfig
bool rgnGroundBuildBuildPolyMeshDetail(rgnGroundBuildContext* ctx, const rgnGroundBuildPolyMesh& mesh, const rgnGroundBuildCompactHeightfield& chf,
						   const float sampleDist, const float sampleMaxError,
						   rgnGroundBuildPolyMeshDetail& dmesh)
{
	rgnGroundBuildAssert(ctx);
	
	rgnGroundBuildScopedTimer timer(ctx, RGN_GROUND_BUILD_TIMER_BUILD_POLYMESHDETAIL);
	
	if (mesh.nverts == 0 || mesh.npolys == 0)
		return true;
	
	const int nvp = mesh.nvp;
	const float cs = mesh.cs;
	const float ch = mesh.ch;
	const float* orig = mesh.bmin;
	const int borderSize = mesh.borderSize;
	const int heightSearchRadius = rgnGroundBuildMax(1, static_cast<int>(std::ceil(mesh.maxEdgeError)));
	
	rgnGroundBuildTempVector<int> edges(64);
	rgnGroundBuildTempVector<int> tris(512);
	rgnGroundBuildTempVector<int> arr(512);
	rgnGroundBuildTempVector<int> samples(512);
	float verts[256*3];
	rgnGroundBuildHeightPatch hp;
	int nPolyVerts = 0;
	int maxhw = 0, maxhh = 0;

    rgnGroundBuildScopedDelete<int> bounds(static_cast<int*>(
		rgnGroundBuildAlloc(bufferBytes<int>(mesh.npolys, 4), RGN_GROUND_BUILD_ALLOC_TEMP)));
    if (!bounds)
	{
		ctx->log(RGN_GROUND_BUILD_LOG_ERROR, "rgnGroundBuildBuildPolyMeshDetail: Out of memory 'bounds' (%d).", mesh.npolys*4);
		return false;
	}
    rgnGroundBuildScopedDelete<float> poly(static_cast<float*>(
		rgnGroundBuildAlloc(bufferBytes<float>(nvp, DETAIL_VERTEX_COMPONENT_COUNT), RGN_GROUND_BUILD_ALLOC_TEMP)));
    if (!poly)
	{
		ctx->log(RGN_GROUND_BUILD_LOG_ERROR, "rgnGroundBuildBuildPolyMeshDetail: Out of memory 'poly' (%d).", nvp*3);
		return false;
	}
	
	// Find max size for a polygon area.
	for (int i = 0; i < mesh.npolys; ++i)
	{
		const unsigned short* p = bufferAt(mesh.polys, i, nvp*2);
		int* const polygonBounds = bufferAt(static_cast<int*>(bounds), i, 4);
		int& xmin = polygonBounds[0];
		int& xmax = polygonBounds[1];
		int& ymin = polygonBounds[2];
		int& ymax = polygonBounds[3];
		xmin = chf.width;
		xmax = 0;
		ymin = chf.height;
		ymax = 0;
		for (int j = 0; j < nvp; ++j)
		{
			if(p[j] == RGN_GROUND_BUILD_MESH_NULL_IDX) break;
			const unsigned short* v = bufferAt(mesh.verts, p[j], DETAIL_VERTEX_COMPONENT_COUNT);
			xmin = rgnGroundBuildMin(xmin, static_cast<int>(v[0]));
			xmax = rgnGroundBuildMax(xmax, static_cast<int>(v[0]));
			ymin = rgnGroundBuildMin(ymin, static_cast<int>(v[2]));
			ymax = rgnGroundBuildMax(ymax, static_cast<int>(v[2]));
			nPolyVerts++;
		}
		xmin = rgnGroundBuildMax(0,xmin-1);
		xmax = rgnGroundBuildMin(chf.width,xmax+1);
		ymin = rgnGroundBuildMax(0,ymin-1);
		ymax = rgnGroundBuildMin(chf.height,ymax+1);
		if (xmin >= xmax || ymin >= ymax) continue;
		maxhw = rgnGroundBuildMax(maxhw, xmax-xmin);
		maxhh = rgnGroundBuildMax(maxhh, ymax-ymin);
	}
	
	hp.data = static_cast<std::uint16_t*>(
		rgnGroundBuildAlloc(bufferBytes<std::uint16_t>(maxhw, maxhh), RGN_GROUND_BUILD_ALLOC_TEMP));
	if (!hp.data)
	{
		ctx->log(RGN_GROUND_BUILD_LOG_ERROR, "rgnGroundBuildBuildPolyMeshDetail: Out of memory 'hp.data' (%d).", maxhw*maxhh);
		return false;
	}
	
	dmesh.nmeshes = mesh.npolys;
	dmesh.nverts = 0;
	dmesh.ntris = 0;
	dmesh.meshes = static_cast<unsigned int*>(rgnGroundBuildAlloc(
		bufferBytes<unsigned int>(dmesh.nmeshes, DETAIL_TRIANGLE_COMPONENT_COUNT), RGN_GROUND_BUILD_ALLOC_PERM));
	if (!dmesh.meshes)
	{
		ctx->log(RGN_GROUND_BUILD_LOG_ERROR, "rgnGroundBuildBuildPolyMeshDetail: Out of memory 'dmesh.meshes' (%d).", dmesh.nmeshes*4);
		return false;
	}
	
	int vcap = nPolyVerts+nPolyVerts/2;
	int tcap = vcap*2;
	
	dmesh.nverts = 0;
	dmesh.verts = static_cast<float*>(rgnGroundBuildAlloc(
		bufferBytes<float>(vcap, DETAIL_VERTEX_COMPONENT_COUNT), RGN_GROUND_BUILD_ALLOC_PERM));
	if (!dmesh.verts)
	{
		ctx->log(RGN_GROUND_BUILD_LOG_ERROR, "rgnGroundBuildBuildPolyMeshDetail: Out of memory 'dmesh.verts' (%d).", vcap*3);
		return false;
	}
	dmesh.ntris = 0;
	dmesh.tris = static_cast<unsigned char*>(rgnGroundBuildAlloc(
		bufferBytes<unsigned char>(tcap, DETAIL_TRIANGLE_COMPONENT_COUNT), RGN_GROUND_BUILD_ALLOC_PERM));
	if (!dmesh.tris)
	{
		ctx->log(RGN_GROUND_BUILD_LOG_ERROR, "rgnGroundBuildBuildPolyMeshDetail: Out of memory 'dmesh.tris' (%d).", tcap*4);
		return false;
	}
	
	for (int i = 0; i < mesh.npolys; ++i)
	{
		const unsigned short* p = bufferAt(mesh.polys, i, nvp*2);
		
		// Store polygon vertices for processing.
		int npoly = 0;
		for (int j = 0; j < nvp; ++j)
		{
			if(p[j] == RGN_GROUND_BUILD_MESH_NULL_IDX) break;
			const unsigned short* v = bufferAt(mesh.verts, p[j], DETAIL_VERTEX_COMPONENT_COUNT);
			float* const polygonVertex = bufferAt(
				static_cast<float*>(poly), j, DETAIL_VERTEX_COMPONENT_COUNT);
			polygonVertex[0] = static_cast<float>(v[0])*cs;
			polygonVertex[1] = static_cast<float>(v[1])*ch;
			polygonVertex[2] = static_cast<float>(v[2])*cs;
			npoly++;
		}
		
		// Get the height data from the area of the polygon.
		const int* const polygonBounds = bufferAt(static_cast<int*>(bounds), i, 4);
		hp.xmin = polygonBounds[0];
		hp.ymin = polygonBounds[2];
		hp.width = polygonBounds[1]-polygonBounds[0];
		hp.height = polygonBounds[3]-polygonBounds[2];
		getHeightData(ctx, chf, p, npoly, mesh.verts, borderSize, hp, arr, mesh.regs[i]);
		
		// Build detail mesh.
		int nverts = 0;
		if (!buildPolyDetail(ctx, poly, npoly,
							 sampleDist, sampleMaxError,
							 heightSearchRadius, chf, hp,
							 verts, nverts, tris,
							 edges, samples))
		{
			return false;
		}
		
		// Move detail verts to world space.
		for (int j = 0; j < nverts; ++j)
		{
			float* const vertex = bufferAt(verts, j, DETAIL_VERTEX_COMPONENT_COUNT);
			vertex[0] += orig[0];
			vertex[1] += orig[1] + chf.ch; // Is this offset necessary?
			vertex[2] += orig[2];
		}
		// Offset poly too, will be used to flag checking.
		for (int j = 0; j < npoly; ++j)
		{
			float* const polygonVertex = bufferAt(
				static_cast<float*>(poly), j, DETAIL_VERTEX_COMPONENT_COUNT);
			polygonVertex[0] += orig[0];
			polygonVertex[1] += orig[1];
			polygonVertex[2] += orig[2];
		}
		
		// Store detail submesh.
		const int ntris = static_cast<int>(tris.size()) / 4;
		
		unsigned int* const detailRecord = bufferAt(
			dmesh.meshes, i, DETAIL_TRIANGLE_COMPONENT_COUNT);
		detailRecord[0] = static_cast<unsigned int>(dmesh.nverts);
		detailRecord[1] = static_cast<unsigned int>(nverts);
		detailRecord[2] = static_cast<unsigned int>(dmesh.ntris);
		detailRecord[3] = static_cast<unsigned int>(ntris);
		
		// Store vertices, allocate more memory if necessary.
		if (dmesh.nverts+nverts > vcap)
		{
			while (dmesh.nverts+nverts > vcap)
				vcap += 256;
			
			float* newv = static_cast<float*>(rgnGroundBuildAlloc(
				bufferBytes<float>(vcap, DETAIL_VERTEX_COMPONENT_COUNT), RGN_GROUND_BUILD_ALLOC_PERM));
			if (!newv)
			{
				ctx->log(RGN_GROUND_BUILD_LOG_ERROR, "rgnGroundBuildBuildPolyMeshDetail: Out of memory 'newv' (%d).", vcap*3);
				return false;
			}
			if (dmesh.nverts)
				std::memcpy(newv, dmesh.verts,
					bufferBytes<float>(dmesh.nverts, DETAIL_VERTEX_COMPONENT_COUNT));
			rgnGroundBuildFree(dmesh.verts);
			dmesh.verts = newv;
		}
		for (int j = 0; j < nverts; ++j)
		{
			rgnGroundBuildVcopy(
				bufferAt(dmesh.verts, dmesh.nverts, DETAIL_VERTEX_COMPONENT_COUNT),
				bufferAt(verts, j, DETAIL_VERTEX_COMPONENT_COUNT));
			dmesh.nverts++;
		}
		
		// Store triangles, allocate more memory if necessary.
		if (dmesh.ntris+ntris > tcap)
		{
			while (dmesh.ntris+ntris > tcap)
				tcap += 256;
			unsigned char* newt = static_cast<unsigned char*>(rgnGroundBuildAlloc(
				bufferBytes<unsigned char>(tcap, DETAIL_TRIANGLE_COMPONENT_COUNT), RGN_GROUND_BUILD_ALLOC_PERM));
			if (!newt)
			{
				ctx->log(RGN_GROUND_BUILD_LOG_ERROR, "rgnGroundBuildBuildPolyMeshDetail: Out of memory 'newt' (%d).", tcap*4);
				return false;
			}
			if (dmesh.ntris)
				std::memcpy(newt, dmesh.tris,
					bufferBytes<unsigned char>(dmesh.ntris, DETAIL_TRIANGLE_COMPONENT_COUNT));
			rgnGroundBuildFree(dmesh.tris);
			dmesh.tris = newt;
		}
		for (int j = 0; j < ntris; ++j)
		{
			const int* t = bufferAt(tris.data(), j, DETAIL_TRIANGLE_COMPONENT_COUNT);
			unsigned char* const triangle = bufferAt(
				dmesh.tris, dmesh.ntris, DETAIL_TRIANGLE_COMPONENT_COUNT);
			triangle[0] = static_cast<unsigned char>(t[0]);
			triangle[1] = static_cast<unsigned char>(t[1]);
			triangle[2] = static_cast<unsigned char>(t[2]);
			triangle[3] = static_cast<unsigned char>(t[3]);
			dmesh.ntris++;
		}
	}
	
	return true;
}

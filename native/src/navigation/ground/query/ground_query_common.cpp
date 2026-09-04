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
#include "ground_query_common.h"
#include "ground_query_math.h"

//////////////////////////////////////////////////////////////////////////////////////////

void btsGroundQueryClosestPtPointTriangle(float* closest, const float* p,
							  const float* a, const float* b, const float* c)
{
	// Check if P in vertex region outside A
	float ab[3]{};
	float ac[3]{};
	float ap[3]{};
	btsGroundQueryVsub(ab, b, a);
	btsGroundQueryVsub(ac, c, a);
	btsGroundQueryVsub(ap, p, a);
	float d1 = btsGroundQueryVdot(ab, ap);
	float d2 = btsGroundQueryVdot(ac, ap);
	if (d1 <= 0.0f && d2 <= 0.0f)
	{
		// barycentric coordinates (1,0,0)
		btsGroundQueryVcopy(closest, a);
		return;
	}

	// Check if P in vertex region outside B
	float bp[3]{};
	btsGroundQueryVsub(bp, p, b);
	float d3 = btsGroundQueryVdot(ab, bp);
	float d4 = btsGroundQueryVdot(ac, bp);
	if (d3 >= 0.0f && d4 <= d3)
	{
		// barycentric coordinates (0,1,0)
		btsGroundQueryVcopy(closest, b);
		return;
	}

	// Check if P in edge region of AB, if so return projection of P onto AB
	float vc = d1*d4 - d3*d2;
	if (vc <= 0.0f && d1 >= 0.0f && d3 <= 0.0f)
	{
		// barycentric coordinates (1-v,v,0)
		float v = d1 / (d1 - d3);
		closest[0] = a[0] + v * ab[0];
		closest[1] = a[1] + v * ab[1];
		closest[2] = a[2] + v * ab[2];
		return;
	}

	// Check if P in vertex region outside C
	float cp[3]{};
	btsGroundQueryVsub(cp, p, c);
	float d5 = btsGroundQueryVdot(ab, cp);
	float d6 = btsGroundQueryVdot(ac, cp);
	if (d6 >= 0.0f && d5 <= d6)
	{
		// barycentric coordinates (0,0,1)
		btsGroundQueryVcopy(closest, c);
		return;
	}

	// Check if P in edge region of AC, if so return projection of P onto AC
	float vb = d5*d2 - d1*d6;
	if (vb <= 0.0f && d2 >= 0.0f && d6 <= 0.0f)
	{
		// barycentric coordinates (1-w,0,w)
		float w = d2 / (d2 - d6);
		closest[0] = a[0] + w * ac[0];
		closest[1] = a[1] + w * ac[1];
		closest[2] = a[2] + w * ac[2];
		return;
	}

	// Check if P in edge region of BC, if so return projection of P onto BC
	float va = d3*d6 - d5*d4;
	if (va <= 0.0f && (d4 - d3) >= 0.0f && (d5 - d6) >= 0.0f)
	{
		// barycentric coordinates (0,1-w,w)
		float w = (d4 - d3) / ((d4 - d3) + (d5 - d6));
		closest[0] = b[0] + w * (c[0] - b[0]);
		closest[1] = b[1] + w * (c[1] - b[1]);
		closest[2] = b[2] + w * (c[2] - b[2]);
		return;
	}

	// P inside face region. Compute Q through its barycentric coordinates (u,v,w)
	float denom = 1.0f / (va + vb + vc);
	float v = vb * denom;
	float w = vc * denom;
	closest[0] = a[0] + ab[0] * v + ac[0] * w;
	closest[1] = a[1] + ab[1] * v + ac[1] * w;
	closest[2] = a[2] + ab[2] * v + ac[2] * w;
}

bool btsGroundQueryIntersectSegmentPoly2D(const float* p0, const float* p1,
							  const float* verts, int nverts,
							  float& tmin, float& tmax,
							  int& segMin, int& segMax)
{
	static const float EPS = 0.000001f;

	tmin = 0.0f;
	tmax = 1.0f;
	segMin = -1;
	segMax = -1;

	float dir[3]{};
	btsGroundQueryVsub(dir, p1, p0);

	for (int i = 0, j = nverts-1; i < nverts; j=i++)
	{
		float edge[3]{};
		float diff[3]{};
		btsGroundQueryVsub(edge, btsGroundQueryTupleAt(verts, i, 3), btsGroundQueryTupleAt(verts, j, 3));
		btsGroundQueryVsub(diff, p0, btsGroundQueryTupleAt(verts, j, 3));
		const float n = btsGroundQueryVperp2D(edge, diff);
		const float d = btsGroundQueryVperp2D(dir, edge);
		if (btsGroundQueryAbs(d) < EPS)
		{
			// S is nearly parallel to this edge
			if (n < 0)
				return false;
			else
				continue;
		}
		const float t = n / d;
		if (d < 0)
		{
			// segment S is entering across this edge
			if (t > tmin)
			{
				tmin = t;
				segMin = j;
				// S enters after leaving polygon
				if (tmin > tmax)
					return false;
			}
		}
		else
		{
			// segment S is leaving across this edge
			if (t < tmax)
			{
				tmax = t;
				segMax = j;
				// S leaves before entering polygon
				if (tmax < tmin)
					return false;
			}
		}
	}

	return true;
}

float btsGroundQueryDistancePtSegSqr2D(const float* pt, const float* p, const float* q, float& t)
{
	float pqx = q[0] - p[0];
	float pqz = q[2] - p[2];
	float dx = pt[0] - p[0];
	float dz = pt[2] - p[2];
	float d = pqx*pqx + pqz*pqz;
	t = pqx*dx + pqz*dz;
	if (d > 0.0f) t /= d;
	if (t < 0.0f) t = 0.0f;
	else if (t > 1.0f) t = 1.0f;
	dx = p[0] + t*pqx - pt[0];
	dz = p[2] + t*pqz - pt[2];
	return dx*dx + dz*dz;
}

void btsGroundQueryCalcPolyCenter(float* tc, const unsigned short* idx, int nidx, const float* verts)
{
	tc[0] = 0.0f;
	tc[1] = 0.0f;
	tc[2] = 0.0f;
	for (int j = 0; j < nidx; ++j)
	{
		const float* v = btsGroundQueryTupleAt(verts, idx[j], 3);
		tc[0] += v[0];
		tc[1] += v[1];
		tc[2] += v[2];
	}
	const float s = 1.0f / static_cast<float>(nidx);
	tc[0] *= s;
	tc[1] *= s;
	tc[2] *= s;
}

bool btsGroundQueryClosestHeightPointTriangle(const float* p, const float* a, const float* b, const float* c, float& h)
{
	const float EPS = 1e-6f;
	float v0[3]{};
	float v1[3]{};
	float v2[3]{};

	btsGroundQueryVsub(v0, c, a);
	btsGroundQueryVsub(v1, b, a);
	btsGroundQueryVsub(v2, p, a);

	// Compute scaled barycentric coordinates
	float denom = v0[0] * v1[2] - v0[2] * v1[0];
	if (btsGroundQueryAbs(denom) < EPS)
		return false;

	float u = v1[2] * v2[0] - v1[0] * v2[2];
	float v = v0[0] * v2[2] - v0[2] * v2[0];

	if (denom < 0) {
		denom = -denom;
		u = -u;
		v = -v;
	}

	// If point lies inside the triangle, return interpolated ycoord.
	if (u >= 0.0f && v >= 0.0f && (u + v) <= denom) {
		h = a[1] + (v0[1] * u + v1[1] * v) / denom;
		return true;
	}
	return false;
}

namespace
{
bool btsGroundQueryClassifyPolygonEdges(const float* pt, const float* verts,
											  const int nverts, float* ed, float* et)
{
	// Keep the orientation-independent crossing test. Ground polygons are normally convex, but
	// imported/query fixtures are not required to share one winding; a tri-area half-space test
	// would silently change that contract. Edge distances are accumulated in the same pass.
	int i = 0;
	int j = 0;
	bool c = false;
	for (i = 0, j = nverts-1; i < nverts; j = i++)
	{
		const float* vi = btsGroundQueryTupleAt(verts, i, 3);
		const float* vj = btsGroundQueryTupleAt(verts, j, 3);
		if (((vi[2] > pt[2]) != (vj[2] > pt[2])) &&
			(pt[0] < (vj[0]-vi[0]) * (pt[2]-vi[2]) / (vj[2]-vi[2]) + vi[0]) )
			c = !c;
		if (ed && et)
			ed[j] = btsGroundQueryDistancePtSegSqr2D(pt, vj, vi, et[j]);
	}
	return c;
}
}

/// @par
///
/// All points are projected onto the xz-plane, so the y-values are ignored.
bool btsGroundQueryPointInPolygon(const float* pt, const float* verts, const int nverts)
{
	return btsGroundQueryClassifyPolygonEdges(pt, verts, nverts, nullptr, nullptr);
}

bool btsGroundQueryDistancePtPolyEdgesSqr(const float* pt, const float* verts, const int nverts,
							  float* ed, float* et)
{
	return btsGroundQueryClassifyPolygonEdges(pt, verts, nverts, ed, et);
}

namespace
{
void projectPoly(const float* axis, const float* poly, const int npoly,
						float& rmin, float& rmax)
{
	rmin = rmax = btsGroundQueryVdot2D(axis, &poly[0]);
	for (int i = 1; i < npoly; ++i)
	{
		const float d = btsGroundQueryVdot2D(axis, btsGroundQueryTupleAt(poly, i, 3));
		rmin = btsGroundQueryMin(rmin, d);
		rmax = btsGroundQueryMax(rmax, d);
	}
}

bool overlapRange(const float amin, const float amax,
						 const float bmin, const float bmax,
						 const float eps)
{
	return (amin+eps) <= bmax && (amax-eps) >= bmin;
}
}

/// @par
///
/// All vertices are projected onto the xz-plane, so the y-values are ignored.
bool btsGroundQueryOverlapPolyPoly2D(const float* polya, const int npolya,
						 const float* polyb, const int npolyb)
{
	const float eps = 1e-4f;

	for (int i = 0, j = npolya-1; i < npolya; j=i++)
	{
		const float* va = btsGroundQueryTupleAt(polya, j, 3);
		const float* vb = btsGroundQueryTupleAt(polya, i, 3);
		const float n[3] = { vb[2]-va[2], 0.0f, -(vb[0]-va[0]) };
		float amin = 0.0f;
		float amax = 0.0f;
		float bmin = 0.0f;
		float bmax = 0.0f;
		projectPoly(n, polya, npolya, amin,amax);
		projectPoly(n, polyb, npolyb, bmin,bmax);
		if (!overlapRange(amin,amax, bmin,bmax, eps))
		{
			// Found separating axis
			return false;
		}
	}
	for (int i = 0, j = npolyb-1; i < npolyb; j=i++)
	{
		const float* va = btsGroundQueryTupleAt(polyb, j, 3);
		const float* vb = btsGroundQueryTupleAt(polyb, i, 3);
		const float n[3] = { vb[2]-va[2], 0.0f, -(vb[0]-va[0]) };
		float amin = 0.0f;
		float amax = 0.0f;
		float bmin = 0.0f;
		float bmax = 0.0f;
		projectPoly(n, polya, npolya, amin,amax);
		projectPoly(n, polyb, npolyb, bmin,bmax);
		if (!overlapRange(amin,amax, bmin,bmax, eps))
		{
			// Found separating axis
			return false;
		}
	}
	return true;
}

// Returns a random point in a convex polygon.
// Adapted from Graphics Gems article.
void btsGroundQueryRandomPointInConvexPoly(const float* pts, const int npts, float* areas,
							   const float s, const float t, float* out)
{
	// Calc triangle araes
	float areasum = 0.0f;
	for (int i = 2; i < npts; i++) {
		areas[i] = btsGroundQueryTriArea2D(pts,
			btsGroundQueryTupleAt(pts, i - 1, 3), btsGroundQueryTupleAt(pts, i, 3));
		areasum += btsGroundQueryMax(0.001f, areas[i]);
	}
	// Find sub triangle weighted by area.
	const float thr = s*areasum;
	float acc = 0.0f;
	float u = 1.0f;
	int tri = npts - 1;
	for (int i = 2; i < npts; i++) {
		const float dacc = areas[i];
		if (thr >= acc && thr < (acc+dacc))
		{
			u = (thr - acc) / dacc;
			tri = i;
			break;
		}
		acc += dacc;
	}

	float v = btsGroundQueryMathSqrtf(t);

	const float a = 1.0f - v;
	const float b = (1.0f - u) * v;
	const float c = u * v;
	const float* pa = pts;
	const float* pb = btsGroundQueryTupleAt(pts, tri - 1, 3);
	const float* pc = btsGroundQueryTupleAt(pts, tri, 3);

	out[0] = a*pa[0] + b*pb[0] + c*pc[0];
	out[1] = a*pa[1] + b*pb[1] + c*pc[1];
	out[2] = a*pa[2] + b*pb[2] + c*pc[2];
}

namespace
{
float vperpXZ(const float* a, const float* b) { return a[0]*b[2] - a[2]*b[0]; }
}

bool btsGroundQueryIntersectSegSeg2D(const float* ap, const float* aq,
						 const float* bp, const float* bq,
						 float& s, float& t)
{
	float u[3]{};
	float v[3]{};
	float w[3]{};
	btsGroundQueryVsub(u,aq,ap);
	btsGroundQueryVsub(v,bq,bp);
	btsGroundQueryVsub(w,ap,bp);
	float d = vperpXZ(u,v);
	if (btsGroundQueryAbs(d) < 1e-6f) return false;
	s = vperpXZ(v,w) / d;
	t = vperpXZ(u,w) / d;
	return true;
}

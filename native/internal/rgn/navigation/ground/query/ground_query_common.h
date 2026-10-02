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
#ifndef RGN_GROUND_QUERY_COMMON_H
#define RGN_GROUND_QUERY_COMMON_H

#include "../ground_vector_math.h"

#include "ground_query_math.h"
#include <stddef.h>

/**
@defgroup rgn_ground_query RGN Ground Query

Members in this module are used to create, manipulate, and query navigation 
meshes.

@note This is a summary list of members.  Use the index or search 
feature to find minor members.
*/

/// @name General helper functions
/// @{

/// Used to ignore a function parameter.  VS complains about unused parameters
/// and this silences the warning.
template<class T> void rgnGroundQueryIgnoreUnused(const T&) { }

/// Swaps the values of the two parameters.
///  @param[in,out]	a	Value A
///  @param[in,out]	b	Value B
template<class T> inline void rgnGroundQuerySwap(T& a, T& b) { T t = a; a = b; b = t; }

/// Returns the first element of a fixed-width tuple in a validated flat array.
/// Indices and widths must be non-negative; public entry points validate them
/// before the numerical kernel uses this helper.
template<class T, class Index, class Width>
inline T* rgnGroundQueryTupleAt(T* values, const Index index, const Width width)
{
	return values + static_cast<size_t>(index) * static_cast<size_t>(width);
}

/// Returns the minimum of two values.
///  @param[in]		a	Value A
///  @param[in]		b	Value B
///  @return The minimum of the two values.
template<class T> inline T rgnGroundQueryMin(T a, T b) { return a < b ? a : b; }

/// Returns the maximum of two values.
///  @param[in]		a	Value A
///  @param[in]		b	Value B
///  @return The maximum of the two values.
template<class T> inline T rgnGroundQueryMax(T a, T b) { return a > b ? a : b; }

/// Returns the absolute value.
///  @param[in]		a	The value.
///  @return The absolute value of the specified value.
template<class T> inline T rgnGroundQueryAbs(T a) { return a < 0 ? -a : a; }

/// Returns the square of the value.
///  @param[in]		a	The value.
///  @return The square of the value.
template<class T> inline T rgnGroundQuerySqr(T a) { return a*a; }

/// Clamps the value to the specified range.
///  @param[in]		v	The value to clamp.
///  @param[in]		mn	The minimum permitted return value.
///  @param[in]		mx	The maximum permitted return value.
///  @return The value, clamped to the specified range.
template<class T> inline T rgnGroundQueryClamp(T v, T mn, T mx) { return v < mn ? mn : (v > mx ? mx : v); }

/// @}
/// @name Vector helper functions.
/// @{

/// Derives the cross product of two vectors. (@p v1 x @p v2)
///  @param[out]	dest	The cross product. [(x, y, z)]
///  @param[in]		v1		A Vector [(x, y, z)]
///  @param[in]		v2		A vector [(x, y, z)]
inline void rgnGroundQueryVcross(float* dest, const float* v1, const float* v2)
{
	rgn::ground_detail::cross(dest, v1, v2);
}

/// Derives the dot product of two vectors. (@p v1 . @p v2)
///  @param[in]		v1	A Vector [(x, y, z)]
///  @param[in]		v2	A vector [(x, y, z)]
/// @return The dot product.
inline float rgnGroundQueryVdot(const float* v1, const float* v2)
{
	return rgn::ground_detail::dot(v1, v2);
}

/// Performs a scaled vector addition. (@p v1 + (@p v2 * @p s))
///  @param[out]	dest	The result vector. [(x, y, z)]
///  @param[in]		v1		The base vector. [(x, y, z)]
///  @param[in]		v2		The vector to scale and add to @p v1. [(x, y, z)]
///  @param[in]		s		The amount to scale @p v2 by before adding to @p v1.
inline void rgnGroundQueryVmad(float* dest, const float* v1, const float* v2, const float s)
{
	rgn::ground_detail::multiplyAdd(dest, v1, v2, s);
}

/// Performs a linear interpolation between two vectors. (@p v1 toward @p v2)
///  @param[out]	dest	The result vector. [(x, y, x)]
///  @param[in]		v1		The starting vector.
///  @param[in]		v2		The destination vector.
///	 @param[in]		t		The interpolation factor. [Limits: 0 <= value <= 1.0]
inline void rgnGroundQueryVlerp(float* dest, const float* v1, const float* v2, const float t)
{
	dest[0] = v1[0]+(v2[0]-v1[0])*t;
	dest[1] = v1[1]+(v2[1]-v1[1])*t;
	dest[2] = v1[2]+(v2[2]-v1[2])*t;
}

/// Performs a vector addition. (@p v1 + @p v2)
///  @param[out]	dest	The result vector. [(x, y, z)]
///  @param[in]		v1		The base vector. [(x, y, z)]
///  @param[in]		v2		The vector to add to @p v1. [(x, y, z)]
inline void rgnGroundQueryVadd(float* dest, const float* v1, const float* v2)
{
	rgn::ground_detail::add(dest, v1, v2);
}

/// Performs a vector subtraction. (@p v1 - @p v2)
///  @param[out]	dest	The result vector. [(x, y, z)]
///  @param[in]		v1		The base vector. [(x, y, z)]
///  @param[in]		v2		The vector to subtract from @p v1. [(x, y, z)]
inline void rgnGroundQueryVsub(float* dest, const float* v1, const float* v2)
{
	rgn::ground_detail::subtract(dest, v1, v2);
}

/// Scales the vector by the specified value. (@p v * @p t)
///  @param[out]	dest	The result vector. [(x, y, z)]
///  @param[in]		v		The vector to scale. [(x, y, z)]
///  @param[in]		t		The scaling factor.
inline void rgnGroundQueryVscale(float* dest, const float* v, const float t)
{
	dest[0] = v[0]*t;
	dest[1] = v[1]*t;
	dest[2] = v[2]*t;
}

/// Selects the minimum value of each element from the specified vectors.
///  @param[in,out]	mn	A vector.  (Will be updated with the result.) [(x, y, z)]
///  @param[in]	v	A vector. [(x, y, z)]
inline void rgnGroundQueryVmin(float* mn, const float* v)
{
	rgn::ground_detail::minimum(mn, v);
}

/// Selects the maximum value of each element from the specified vectors.
///  @param[in,out]	mx	A vector.  (Will be updated with the result.) [(x, y, z)]
///  @param[in]		v	A vector. [(x, y, z)]
inline void rgnGroundQueryVmax(float* mx, const float* v)
{
	rgn::ground_detail::maximum(mx, v);
}

/// Sets the vector elements to the specified values.
///  @param[out]	dest	The result vector. [(x, y, z)]
///  @param[in]		x		The x-value of the vector.
///  @param[in]		y		The y-value of the vector.
///  @param[in]		z		The z-value of the vector.
inline void rgnGroundQueryVset(float* dest, const float x, const float y, const float z)
{
	dest[0] = x; dest[1] = y; dest[2] = z;
}

/// Performs a vector copy.
///  @param[out]	dest	The result. [(x, y, z)]
///  @param[in]		a		The vector to copy. [(x, y, z)]
inline void rgnGroundQueryVcopy(float* dest, const float* a)
{
	rgn::ground_detail::copy(dest, a);
}

/// Derives the scalar length of the vector.
///  @param[in]		v The vector. [(x, y, z)]
/// @return The scalar length of the vector.
inline float rgnGroundQueryVlen(const float* v)
{
	return rgnGroundQueryMathSqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
}

/// Derives the square of the scalar length of the vector. (len * len)
///  @param[in]		v The vector. [(x, y, z)]
/// @return The square of the scalar length of the vector.
inline float rgnGroundQueryVlenSqr(const float* v)
{
	return v[0]*v[0] + v[1]*v[1] + v[2]*v[2];
}

/// Returns the distance between two points.
///  @param[in]		v1	A point. [(x, y, z)]
///  @param[in]		v2	A point. [(x, y, z)]
/// @return The distance between the two points.
inline float rgnGroundQueryVdist(const float* v1, const float* v2)
{
	const float dx = v2[0] - v1[0];
	const float dy = v2[1] - v1[1];
	const float dz = v2[2] - v1[2];
	return rgnGroundQueryMathSqrtf(dx*dx + dy*dy + dz*dz);
}

/// Returns the square of the distance between two points.
///  @param[in]		v1	A point. [(x, y, z)]
///  @param[in]		v2	A point. [(x, y, z)]
/// @return The square of the distance between the two points.
inline float rgnGroundQueryVdistSqr(const float* v1, const float* v2)
{
	return rgn::ground_detail::distanceSquared(v1, v2);
}

/// Derives the distance between the specified points on the xz-plane.
///  @param[in]		v1	A point. [(x, y, z)]
///  @param[in]		v2	A point. [(x, y, z)]
/// @return The distance between the point on the xz-plane.
///
/// The vectors are projected onto the xz-plane, so the y-values are ignored.
inline float rgnGroundQueryVdist2D(const float* v1, const float* v2)
{
	const float dx = v2[0] - v1[0];
	const float dz = v2[2] - v1[2];
	return rgnGroundQueryMathSqrtf(dx*dx + dz*dz);
}

/// Derives the square of the distance between the specified points on the xz-plane.
///  @param[in]		v1	A point. [(x, y, z)]
///  @param[in]		v2	A point. [(x, y, z)]
/// @return The square of the distance between the point on the xz-plane.
inline float rgnGroundQueryVdist2DSqr(const float* v1, const float* v2)
{
	return rgn::ground_detail::distanceSquaredXZ(v1, v2);
}

/// Normalizes the vector.
///  @param[in,out]	v	The vector to normalize. [(x, y, z)]
inline void rgnGroundQueryVnormalize(float* v)
{
	rgn::ground_detail::normalize<rgnGroundQueryMathSqrtf>(v);
}

/// Performs a 'sloppy' colocation check of the specified points.
///  @param[in]		p0	A point. [(x, y, z)]
///  @param[in]		p1	A point. [(x, y, z)]
/// @return True if the points are considered to be at the same location.
///
/// Basically, this function will return true if the specified points are 
/// close enough to eachother to be considered colocated.
inline bool rgnGroundQueryVequal(const float* p0, const float* p1)
{
	static const float thr = rgnGroundQuerySqr(1.0f/16384.0f);
	const float d = rgnGroundQueryVdistSqr(p0, p1);
	return d < thr;
}

/// Checks that the specified vector's components are all finite.
///  @param[in]		v	A point. [(x, y, z)]
/// @return True if all of the point's components are finite, i.e. not NaN
/// or any of the infinities.
inline bool rgnGroundQueryVisfinite(const float* v)
{
	bool result =
		rgnGroundQueryMathIsfinite(v[0]) &&
		rgnGroundQueryMathIsfinite(v[1]) &&
		rgnGroundQueryMathIsfinite(v[2]);

	return result;
}

/// Checks that the specified vector's 2D components are finite.
///  @param[in]		v	A point. [(x, y, z)]
inline bool rgnGroundQueryVisfinite2D(const float* v)
{
	bool result = rgnGroundQueryMathIsfinite(v[0]) && rgnGroundQueryMathIsfinite(v[2]);
	return result;
}

/// Derives the dot product of two vectors on the xz-plane. (@p u . @p v)
///  @param[in]		u		A vector [(x, y, z)]
///  @param[in]		v		A vector [(x, y, z)]
/// @return The dot product on the xz-plane.
///
/// The vectors are projected onto the xz-plane, so the y-values are ignored.
inline float rgnGroundQueryVdot2D(const float* u, const float* v)
{
	return u[0]*v[0] + u[2]*v[2];
}

/// Derives the xz-plane 2D perp product of the two vectors. (uz*vx - ux*vz)
///  @param[in]		u		The LHV vector [(x, y, z)]
///  @param[in]		v		The RHV vector [(x, y, z)]
/// @return The perp dot product on the xz-plane.
///
/// The vectors are projected onto the xz-plane, so the y-values are ignored.
inline float rgnGroundQueryVperp2D(const float* u, const float* v)
{
	return u[2]*v[0] - u[0]*v[2];
}

/// @}
/// @name Computational geometry helper functions.
/// @{

/// Derives the signed xz-plane area of the triangle ABC, or the relationship of line AB to point C.
///  @param[in]		a		Vertex A. [(x, y, z)]
///  @param[in]		b		Vertex B. [(x, y, z)]
///  @param[in]		c		Vertex C. [(x, y, z)]
/// @return The signed xz-plane area of the triangle.
inline float rgnGroundQueryTriArea2D(const float* a, const float* b, const float* c)
{
	const float abx = b[0] - a[0];
	const float abz = b[2] - a[2];
	const float acx = c[0] - a[0];
	const float acz = c[2] - a[2];
	return acx*abz - abx*acz;
}

namespace rgnGroundQueryDetail
{
template <typename Component>
inline bool overlapBounds(const Component* amin, const Component* amax,
                          const Component* bmin, const Component* bmax)
{
	bool overlap = true;
	overlap = (amin[0] > bmax[0] || amax[0] < bmin[0]) ? false : overlap;
	overlap = (amin[1] > bmax[1] || amax[1] < bmin[1]) ? false : overlap;
	overlap = (amin[2] > bmax[2] || amax[2] < bmin[2]) ? false : overlap;
	return overlap;
}
} // namespace rgnGroundQueryDetail

/// Determines if two axis-aligned bounding boxes overlap.
///  @param[in]		amin	Minimum bounds of box A. [(x, y, z)]
///  @param[in]		amax	Maximum bounds of box A. [(x, y, z)]
///  @param[in]		bmin	Minimum bounds of box B. [(x, y, z)]
///  @param[in]		bmax	Maximum bounds of box B. [(x, y, z)]
/// @return True if the two AABB's overlap.
/// @see rgnGroundQueryOverlapBounds
inline bool rgnGroundQueryOverlapQuantBounds(const unsigned short amin[3], const unsigned short amax[3],
								 const unsigned short bmin[3], const unsigned short bmax[3])
{
	return rgnGroundQueryDetail::overlapBounds(amin, amax, bmin, bmax);
}

/// Determines if two axis-aligned bounding boxes overlap.
///  @param[in]		amin	Minimum bounds of box A. [(x, y, z)]
///  @param[in]		amax	Maximum bounds of box A. [(x, y, z)]
///  @param[in]		bmin	Minimum bounds of box B. [(x, y, z)]
///  @param[in]		bmax	Maximum bounds of box B. [(x, y, z)]
/// @return True if the two AABB's overlap.
/// @see rgnGroundQueryOverlapQuantBounds
inline bool rgnGroundQueryOverlapBounds(const float* amin, const float* amax,
							const float* bmin, const float* bmax)
{
	return rgnGroundQueryDetail::overlapBounds(amin, amax, bmin, bmax);
}

/// Derives the closest point on a triangle from the specified reference point.
///  @param[out]	closest	The closest point on the triangle.	
///  @param[in]		p		The reference point from which to test. [(x, y, z)]
///  @param[in]		a		Vertex A of triangle ABC. [(x, y, z)]
///  @param[in]		b		Vertex B of triangle ABC. [(x, y, z)]
///  @param[in]		c		Vertex C of triangle ABC. [(x, y, z)]
void rgnGroundQueryClosestPtPointTriangle(float* closest, const float* p,
							  const float* a, const float* b, const float* c);

/// Derives the y-axis height of the closest point on the triangle from the specified reference point.
///  @param[in]		p		The reference point from which to test. [(x, y, z)]
///  @param[in]		a		Vertex A of triangle ABC. [(x, y, z)]
///  @param[in]		b		Vertex B of triangle ABC. [(x, y, z)]
///  @param[in]		c		Vertex C of triangle ABC. [(x, y, z)]
///  @param[out]	h		The resulting height.
bool rgnGroundQueryClosestHeightPointTriangle(const float* p, const float* a, const float* b, const float* c, float& h);

bool rgnGroundQueryIntersectSegmentPoly2D(const float* p0, const float* p1,
							  const float* verts, int nverts,
							  float& tmin, float& tmax,
							  int& segMin, int& segMax);

bool rgnGroundQueryIntersectSegSeg2D(const float* ap, const float* aq,
						 const float* bp, const float* bq,
						 float& s, float& t);

/// Determines if the specified point is inside the convex polygon on the xz-plane.
///  @param[in]		pt		The point to check. [(x, y, z)]
///  @param[in]		verts	The polygon vertices. [(x, y, z) * @p nverts]
///  @param[in]		nverts	The number of vertices. [Limit: >= 3]
/// @return True if the point is inside the polygon.
bool rgnGroundQueryPointInPolygon(const float* pt, const float* verts, int nverts);

bool rgnGroundQueryDistancePtPolyEdgesSqr(const float* pt, const float* verts, int nverts,
							float* ed, float* et);

float rgnGroundQueryDistancePtSegSqr2D(const float* pt, const float* p, const float* q, float& t);

/// Derives the centroid of a convex polygon.
///  @param[out]	tc		The centroid of the polgyon. [(x, y, z)]
///  @param[in]		idx		The polygon indices. [(vertIndex) * @p nidx]
///  @param[in]		nidx	The number of indices in the polygon. [Limit: >= 3]
///  @param[in]		verts	The polygon vertices. [(x, y, z) * vertCount]
void rgnGroundQueryCalcPolyCenter(float* tc, const unsigned short* idx, int nidx, const float* verts);

/// Determines if the two convex polygons overlap on the xz-plane.
///  @param[in]		polya		Polygon A vertices.	[(x, y, z) * @p npolya]
///  @param[in]		npolya		The number of vertices in polygon A.
///  @param[in]		polyb		Polygon B vertices.	[(x, y, z) * @p npolyb]
///  @param[in]		npolyb		The number of vertices in polygon B.
/// @return True if the two polygons overlap.
bool rgnGroundQueryOverlapPolyPoly2D(const float* polya, int npolya,
						 const float* polyb, int npolyb);

/// @}
/// @name Miscellanious functions.
/// @{

inline unsigned int rgnGroundQueryNextPow2(unsigned int v)
{
	v--;
	v |= v >> 1U;
	v |= v >> 2U;
	v |= v >> 4U;
	v |= v >> 8U;
	v |= v >> 16U;
	v++;
	return v;
}

inline unsigned int rgnGroundQueryIlog2(unsigned int v)
{
	unsigned int r = static_cast<unsigned int>(v > 0xffffU) << 4U; v >>= r;
	unsigned int shift = static_cast<unsigned int>(v > 0xffU) << 3U; v >>= shift; r |= shift;
	shift = static_cast<unsigned int>(v > 0xfU) << 2U; v >>= shift; r |= shift;
	shift = static_cast<unsigned int>(v > 0x3U) << 1U; v >>= shift; r |= shift;
	r |= (v >> 1U);
	return r;
}

inline int rgnGroundQueryAlign4(int x) { return static_cast<int>(static_cast<unsigned int>(x+3) & ~3U); }

inline int rgnGroundQueryOppositeTile(int side) { return static_cast<int>(static_cast<unsigned int>(side+4) & 0x7U); }

inline void rgnGroundQuerySwapByte(unsigned char* a, unsigned char* b)
{
	unsigned char tmp = *a;
	*a = *b;
	*b = tmp;
}

namespace rgnGroundQueryDetail
{
template <size_t Width>
inline void swapEndianBytes(unsigned char* bytes)
{
	static_assert(Width == 2 || Width == 4);
	for (size_t index = 0; index < Width / 2; ++index)
		rgnGroundQuerySwapByte(bytes + index, bytes + Width - index - 1);
}
} // namespace rgnGroundQueryDetail

inline void rgnGroundQuerySwapEndian(unsigned short* v)
{
	rgnGroundQueryDetail::swapEndianBytes<2>(reinterpret_cast<unsigned char*>(v));
}

inline void rgnGroundQuerySwapEndian(short* v)
{
	rgnGroundQueryDetail::swapEndianBytes<2>(reinterpret_cast<unsigned char*>(v));
}

inline void rgnGroundQuerySwapEndian(unsigned int* v)
{
	rgnGroundQueryDetail::swapEndianBytes<4>(reinterpret_cast<unsigned char*>(v));
}

inline void rgnGroundQuerySwapEndian(int* v)
{
	rgnGroundQueryDetail::swapEndianBytes<4>(reinterpret_cast<unsigned char*>(v));
}

inline void rgnGroundQuerySwapEndian(float* v)
{
	rgnGroundQueryDetail::swapEndianBytes<4>(reinterpret_cast<unsigned char*>(v));
}

void rgnGroundQueryRandomPointInConvexPoly(const float* pts, int npts, float* areas,
							   float s, float t, float* out);

template<typename TypeToRetrieveAs>
TypeToRetrieveAs* rgnGroundQueryGetThenAdvanceBufferPointer(const unsigned char*& buffer, const size_t distanceToAdvance)
{
	TypeToRetrieveAs* returnPointer = reinterpret_cast<TypeToRetrieveAs*>(buffer);
	buffer += distanceToAdvance;
	return returnPointer;
}

template<typename TypeToRetrieveAs>
TypeToRetrieveAs* rgnGroundQueryGetThenAdvanceBufferPointer(unsigned char*& buffer, const size_t distanceToAdvance)
{
	TypeToRetrieveAs* returnPointer = reinterpret_cast<TypeToRetrieveAs*>(buffer);
	buffer += distanceToAdvance;
	return returnPointer;
}


/// @}

#endif // RGN_GROUND_QUERY_COMMON_H

///////////////////////////////////////////////////////////////////////////

// This section contains detailed documentation for members that don't have
// a source file. It reduces clutter in the main section of the header.

/**

@fn float rgnGroundQueryTriArea2D(const float* a, const float* b, const float* c)
@par

The vertices are projected onto the xz-plane, so the y-values are ignored.

This is a low cost function than can be used for various purposes.  Its main purpose
is for point/line relationship testing.

In all cases: A value of zero indicates that all vertices are collinear or represent the same point.
(On the xz-plane.)

When used for point/line relationship tests, AB usually represents a line against which
the C point is to be tested.  In this case:

A positive value indicates that point C is to the left of line AB, looking from A toward B.<br/>
A negative value indicates that point C is to the right of lineAB, looking from A toward B.

When used for evaluating a triangle:

The absolute value of the return value is two times the area of the triangle when it is
projected onto the xz-plane.

A positive return value indicates:

<ul>
<li>The vertices are wrapped in the normal RGN Ground Query wrap direction.</li>
<li>The triangle's 3D face normal is in the general up direction.</li>
</ul>

A negative return value indicates:

<ul>
<li>The vertices are reverse wrapped. (Wrapped opposite the normal RGN Ground Query wrap direction.)</li>
<li>The triangle's 3D face normal is in the general down direction.</li>
</ul>

*/

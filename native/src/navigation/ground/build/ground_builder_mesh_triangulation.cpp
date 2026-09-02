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
#include "ground_builder_mesh_internal.h"

namespace
{

constexpr int indexMask = 0x0fffffff;
constexpr int diagonalFlag = 0x10000000;

int decodeIndex(int encodedIndex) noexcept
{
	return encodedIndex & indexMask;
}

const int* vertexAt(const int* vertices, int encodedIndex) noexcept
{
	return btsGroundBuildMeshInternal::bufferAt(vertices, decodeIndex(encodedIndex), 4);
}

// The branch form compiles to a conditional move on supported targets and avoids integer division.
inline int prev(int i, int n) { return i-1 >= 0 ? i-1 : n-1; }
inline int next(int i, int n) { return i+1 < n ? i+1 : 0; }

inline int area2(const int* a, const int* b, const int* c)
{
	return (b[0] - a[0]) * (c[2] - a[2]) - (c[0] - a[0]) * (b[2] - a[2]);
}

// Returns true iff c is strictly to the left of the directed
// line through a to b.
inline bool left(const int* a, const int* b, const int* c)
{
	return area2(a, b, c) < 0;
}

inline bool leftOn(const int* a, const int* b, const int* c)
{
	return area2(a, b, c) <= 0;
}

inline bool collinear(const int* a, const int* b, const int* c)
{
	return area2(a, b, c) == 0;
}

//	Returns true iff ab properly intersects cd: they share
//	a point interior to both segments.  The properness of the
//	intersection is ensured by using strict leftness.
bool intersectProp(const int* a, const int* b, const int* c, const int* d)
{
	// Eliminate improper cases.
	if (collinear(a,b,c) || collinear(a,b,d) ||
		collinear(c,d,a) || collinear(c,d,b))
		return false;

	return (left(a,b,c) ^ left(a,b,d)) && (left(c,d,a) ^ left(c,d,b));
}

// Returns T iff (a,b,c) are collinear and point c lies
// on the closed segement ab.
bool between(const int* a, const int* b, const int* c)
{
	if (!collinear(a, b, c))
		return false;
	// If ab not vertical, check betweenness on x; else on y.
	if (a[0] != b[0])
		return	((a[0] <= c[0]) && (c[0] <= b[0])) || ((a[0] >= c[0]) && (c[0] >= b[0]));

	return	((a[2] <= c[2]) && (c[2] <= b[2])) || ((a[2] >= c[2]) && (c[2] >= b[2]));
}

// Returns true iff segments ab and cd intersect, properly or improperly.
bool intersect(const int* a, const int* b, const int* c, const int* d)
{
	if (intersectProp(a, b, c, d))
		return true;

	if (between(a, b, c) || between(a, b, d) ||
		between(c, d, a) || between(c, d, b))
		return true;

	return false;
}

bool vequal(const int* a, const int* b)
{
	return a[0] == b[0] && a[2] == b[2];
}

// Returns T iff (v_i, v_j) is a proper internal *or* external
// diagonal of P, *ignoring edges incident to v_i and v_j*.
bool diagonalie(int i, int j, int n, const int* verts, int* indices)
{
	const int* d0 = vertexAt(verts, indices[i]);
	const int* d1 = vertexAt(verts, indices[j]);

	// For each edge (k,k+1) of P
	for (int k = 0; k < n; k++)
	{
		int k1 = next(k, n);
		// Skip edges incident to i or j
		if (k != i && k1 != i && k != j && k1 != j)
		{
			const int* p0 = vertexAt(verts, indices[k]);
			const int* p1 = vertexAt(verts, indices[k1]);

			if (vequal(d0, p0) || vequal(d1, p0) || vequal(d0, p1) || vequal(d1, p1))
				continue;

			if (intersect(d0, d1, p0, p1))
				return false;
		}
	}
	return true;
}

// Returns true iff the diagonal (i,j) is strictly internal to the
// polygon P in the neighborhood of the i endpoint.
bool inCone(int i, int j, int n, const int* verts, int* indices)
{
	const int* pi = vertexAt(verts, indices[i]);
	const int* pj = vertexAt(verts, indices[j]);
	const int* pi1 = vertexAt(verts, indices[next(i, n)]);
	const int* pin1 = vertexAt(verts, indices[prev(i, n)]);

	// If P[i] is a convex vertex [ i+1 left or on (i-1,i) ].
	if (leftOn(pin1, pi, pi1))
		return left(pi, pj, pin1) && left(pj, pi, pi1);
	// Assume (i-1,i,i+1) not collinear.
	// else P[i] is reflex.
	return !(leftOn(pi, pj, pi1) && leftOn(pj, pi, pin1));
}

// Returns T iff (v_i, v_j) is a proper internal
// diagonal of P.
bool diagonal(int i, int j, int n, const int* verts, int* indices)
{
	return inCone(i, j, n, verts, indices) && diagonalie(i, j, n, verts, indices);
}


bool diagonalieLoose(int i, int j, int n, const int* verts, int* indices)
{
	const int* d0 = vertexAt(verts, indices[i]);
	const int* d1 = vertexAt(verts, indices[j]);

	// For each edge (k,k+1) of P
	for (int k = 0; k < n; k++)
	{
		int k1 = next(k, n);
		// Skip edges incident to i or j
		if (k != i && k1 != i && k != j && k1 != j)
		{
			const int* p0 = vertexAt(verts, indices[k]);
			const int* p1 = vertexAt(verts, indices[k1]);

			if (vequal(d0, p0) || vequal(d1, p0) || vequal(d0, p1) || vequal(d1, p1))
				continue;

			if (intersectProp(d0, d1, p0, p1))
				return false;
		}
	}
	return true;
}

bool inConeLoose(int i, int j, int n, const int* verts, int* indices)
{
	const int* pi = vertexAt(verts, indices[i]);
	const int* pj = vertexAt(verts, indices[j]);
	const int* pi1 = vertexAt(verts, indices[next(i, n)]);
	const int* pin1 = vertexAt(verts, indices[prev(i, n)]);

	// If P[i] is a convex vertex [ i+1 left or on (i-1,i) ].
	if (leftOn(pin1, pi, pi1))
		return leftOn(pi, pj, pin1) && leftOn(pj, pi, pi1);
	// Assume (i-1,i,i+1) not collinear.
	// else P[i] is reflex.
	return !(leftOn(pi, pj, pi1) && leftOn(pj, pi, pin1));
}

bool diagonalLoose(int i, int j, int n, const int* verts, int* indices)
{
	return inConeLoose(i, j, n, verts, indices) && diagonalieLoose(i, j, n, verts, indices);
}

}  // namespace

int btsGroundBuildMeshInternal::triangulate(int n, const int* verts, int* indices, int* tris)
{
	int ntris = 0;
	int* dst = tris;

	// The last bit of the index is used to indicate if the vertex can be removed.
	for (int i = 0; i < n; i++)
	{
		int i1 = next(i, n);
		int i2 = next(i1, n);
		if (diagonal(i, i2, n, verts, indices))
			indices[i1] |= diagonalFlag;
	}

	while (n > 3)
	{
		int minLen = -1;
		int mini = -1;
		for (int i = 0; i < n; i++)
		{
			int i1 = next(i, n);
			if ((indices[i1] & diagonalFlag) != 0)
			{
				const int* p0 = vertexAt(verts, indices[i]);
				const int* p2 = vertexAt(verts, indices[next(i1, n)]);

				int dx = p2[0] - p0[0];
				int dy = p2[2] - p0[2];
				int len = dx*dx + dy*dy;

				if (minLen < 0 || len < minLen)
				{
					minLen = len;
					mini = i;
				}
			}
		}

		if (mini == -1)
		{
			// We might get here because the contour has overlapping segments, like this:
			//
			//  A o-o=====o---o B
			//   /  |C   D|    \.
			//  o   o     o     o
			//  :   :     :     :
			// We'll try to recover by loosing up the inCone test a bit so that a diagonal
			// like A-B or C-D can be found and we can continue.
			minLen = -1;
			mini = -1;
			for (int i = 0; i < n; i++)
			{
				int i1 = next(i, n);
				int i2 = next(i1, n);
				if (diagonalLoose(i, i2, n, verts, indices))
				{
					const int* p0 = vertexAt(verts, indices[i]);
					const int* p2 = vertexAt(verts, indices[next(i2, n)]);
					int dx = p2[0] - p0[0];
					int dy = p2[2] - p0[2];
					int len = dx*dx + dy*dy;

					if (minLen < 0 || len < minLen)
					{
						minLen = len;
						mini = i;
					}
				}
			}
			if (mini == -1)
			{
				// The contour is messed up. This sometimes happens
				// if the contour simplification is too aggressive.
				return -ntris;
			}
		}

		int i = mini;
		int i1 = next(i, n);
		int i2 = next(i1, n);

		*dst++ = decodeIndex(indices[i]);
		*dst++ = decodeIndex(indices[i1]);
		*dst++ = decodeIndex(indices[i2]);
		ntris++;

		// Removes P[i1] by copying P[i+1]...P[n-1] left one index.
		n--;
		for (int k = i1; k < n; k++)
			indices[k] = indices[k+1];

		if (i1 >= n) i1 = 0;
		i = prev(i1,n);
		// Update diagonal flags.
		if (diagonal(prev(i, n), i1, n, verts, indices))
			indices[i] |= diagonalFlag;
		else
			indices[i] = decodeIndex(indices[i]);

		if (diagonal(i, next(i1, n), n, verts, indices))
			indices[i1] |= diagonalFlag;
		else
			indices[i1] = decodeIndex(indices[i1]);
	}

	// Append the remaining triangle.
	*dst++ = decodeIndex(indices[0]);
	*dst++ = decodeIndex(indices[1]);
	*dst++ = decodeIndex(indices[2]);
	ntris++;

	return ntris;
}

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
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <ground_builder.h>
#include <ground_builder_allocation.h>

#include "ground_builder_contours_internal.h"
#include "ground_builder_mesh_internal.h"
namespace btsGroundBuildContoursInternal {
using btsGroundBuildMeshInternal::next;
using btsGroundBuildMeshInternal::vequal;
namespace {
float distancePtSeg(
    const int x, const int z, const int px, const int pz, const int qx, const int qz) {
    float pqx = static_cast<float>(qx - px);
    float pqz = static_cast<float>(qz - pz);
    float dx = static_cast<float>(x - px);
    float dz = static_cast<float>(z - pz);
    float d = pqx * pqx + pqz * pqz;
    float t = pqx * dx + pqz * dz;
    if (d > 0)
        t /= d;
    if (t < 0)
        t = 0;
    else if (t > 1)
        t = 1;

    dx = static_cast<float>(px) + t * pqx - static_cast<float>(x);
    dz = static_cast<float>(pz) + t * pqz - static_cast<float>(z);

    return dx * dx + dz * dz;
}

} // namespace

bool simplifyContour(btsGroundBuildTempVector<int>& points,
                     btsGroundBuildTempVector<int>& simplified,
                     const float maxError,
                     const int maxEdgeLen,
                     const int buildFlags) {
    if (points.empty() || !simplified.reserve(points.size()))
        return false;
    // Add initial points.
    bool hasConnections = false;
    for (int i = 0; i < points.size(); i += 4) {
        if ((points[i + 3] & BTS_GROUND_BUILD_CONTOUR_REG_MASK) != 0) {
            hasConnections = true;
            break;
        }
    }

    if (hasConnections) {
        // The contour has some portals to other regions.
        // Add a new point to every location where the region changes.
        for (int i = 0, ni = static_cast<int>(points.size()) / 4; i < ni; ++i) {
            int ii = (i + 1) % ni;
            const bool differentRegs = (points[i * 4 + 3] & BTS_GROUND_BUILD_CONTOUR_REG_MASK)
                                       != (points[ii * 4 + 3] & BTS_GROUND_BUILD_CONTOUR_REG_MASK);
            const bool areaBorders = (points[i * 4 + 3] & BTS_GROUND_BUILD_AREA_BORDER)
                                     != (points[ii * 4 + 3] & BTS_GROUND_BUILD_AREA_BORDER);
            if (differentRegs || areaBorders) {
                simplified.push_back(points[i * 4 + 0]);
                simplified.push_back(points[i * 4 + 1]);
                simplified.push_back(points[i * 4 + 2]);
                simplified.push_back(i);
            }
        }
    }

    if (simplified.size() == 0) {
        // If there is no connections at all,
        // create some initial points for the simplification process.
        // Find lower-left and upper-right vertices of the contour.
        int llx = points[0];
        int lly = points[1];
        int llz = points[2];
        int lli = 0;
        int urx = points[0];
        int ury = points[1];
        int urz = points[2];
        int uri = 0;
        for (int i = 0; i < points.size(); i += 4) {
            int x = points[i + 0];
            int y = points[i + 1];
            int z = points[i + 2];
            if (x < llx || (x == llx && z < llz)) {
                llx = x;
                lly = y;
                llz = z;
                lli = i / 4;
            }
            if (x > urx || (x == urx && z > urz)) {
                urx = x;
                ury = y;
                urz = z;
                uri = i / 4;
            }
        }
        simplified.push_back(llx);
        simplified.push_back(lly);
        simplified.push_back(llz);
        simplified.push_back(lli);

        simplified.push_back(urx);
        simplified.push_back(ury);
        simplified.push_back(urz);
        simplified.push_back(uri);
    }

    // Add points until all raw points are within
    // error tolerance to the simplified shape.
    const int pn = static_cast<int>(points.size()) / 4;
    for (int i = 0; i < simplified.size() / 4;) {
        int ii = (i + 1) % (static_cast<int>(simplified.size() / 4));

        int ax = simplified[i * 4 + 0];
        int az = simplified[i * 4 + 2];
        int ai = simplified[i * 4 + 3];

        int bx = simplified[ii * 4 + 0];
        int bz = simplified[ii * 4 + 2];
        int bi = simplified[ii * 4 + 3];

        // Find maximum deviation from the segment.
        float maxd = 0;
        int maxi = -1;
        int ci = 0;
        int cinc = 0;
        int endi = 0;

        // Traverse the segment in lexilogical order so that the
        // max deviation is calculated similarly when traversing
        // opposite segments.
        if (bx > ax || (bx == ax && bz > az)) {
            cinc = 1;
            ci = (ai + cinc) % pn;
            endi = bi;
        } else {
            cinc = pn - 1;
            ci = (bi + cinc) % pn;
            endi = ai;
            btsGroundBuildSwap(ax, bx);
            btsGroundBuildSwap(az, bz);
        }

        // Tessellate only outer edges or edges between areas.
        if ((points[ci * 4 + 3] & BTS_GROUND_BUILD_CONTOUR_REG_MASK) == 0
            || (points[ci * 4 + 3] & BTS_GROUND_BUILD_AREA_BORDER)) {
            while (ci != endi) {
                float d = distancePtSeg(points[ci * 4 + 0], points[ci * 4 + 2], ax, az, bx, bz);
                if (d > maxd) {
                    maxd = d;
                    maxi = ci;
                }
                ci = (ci + cinc) % pn;
            }
        }

        // If the max deviation is larger than accepted error,
        // add new point, else continue to next segment.
        if (maxi != -1 && maxd > (maxError * maxError)) {
            // Add space for the new point.
            simplified.resize(simplified.size() + 4);
            const int n = static_cast<int>(simplified.size()) / 4;
            for (int j = n - 1; j > i; --j) {
                simplified[j * 4 + 0] = simplified[(j - 1) * 4 + 0];
                simplified[j * 4 + 1] = simplified[(j - 1) * 4 + 1];
                simplified[j * 4 + 2] = simplified[(j - 1) * 4 + 2];
                simplified[j * 4 + 3] = simplified[(j - 1) * 4 + 3];
            }
            // Add the point.
            simplified[(i + 1) * 4 + 0] = points[maxi * 4 + 0];
            simplified[(i + 1) * 4 + 1] = points[maxi * 4 + 1];
            simplified[(i + 1) * 4 + 2] = points[maxi * 4 + 2];
            simplified[(i + 1) * 4 + 3] = maxi;
        } else {
            ++i;
        }
    }

    // Split too long edges.
    if (maxEdgeLen > 0
        && (buildFlags
            & (BTS_GROUND_BUILD_CONTOUR_TESS_WALL_EDGES | BTS_GROUND_BUILD_CONTOUR_TESS_AREA_EDGES))
               != 0) {
        for (int i = 0; i < simplified.size() / 4;) {
            const int ii = (i + 1) % (static_cast<int>(simplified.size() / 4));

            const int ax = simplified[i * 4 + 0];
            const int az = simplified[i * 4 + 2];
            const int ai = simplified[i * 4 + 3];

            const int bx = simplified[ii * 4 + 0];
            const int bz = simplified[ii * 4 + 2];
            const int bi = simplified[ii * 4 + 3];

            // Find maximum deviation from the segment.
            int maxi = -1;
            int ci = (ai + 1) % pn;

            // Tessellate only outer edges or edges between areas.
            bool tess = false;
            // Wall edges.
            if ((buildFlags & BTS_GROUND_BUILD_CONTOUR_TESS_WALL_EDGES)
                && (points[ci * 4 + 3] & BTS_GROUND_BUILD_CONTOUR_REG_MASK) == 0)
                tess = true;
            // Edges between areas.
            if ((buildFlags & BTS_GROUND_BUILD_CONTOUR_TESS_AREA_EDGES)
                && (points[ci * 4 + 3] & BTS_GROUND_BUILD_AREA_BORDER))
                tess = true;

            if (tess) {
                const auto dx = static_cast<std::int64_t>(bx) - ax;
                const auto dz = static_cast<std::int64_t>(bz) - az;
                if (dx * dx + dz * dz > static_cast<std::int64_t>(maxEdgeLen) * maxEdgeLen) {
                    // Round based on the segments in lexilogical order so that the
                    // max tesselation is consistent regardless in which direction
                    // segments are traversed.
                    const int n = bi < ai ? (bi + pn - ai) : (bi - ai);
                    if (n > 1) {
                        if (bx > ax || (bx == ax && bz > az))
                            maxi = (ai + n / 2) % pn;
                        else
                            maxi = (ai + (n + 1) / 2) % pn;
                    }
                }
            }

            // If the max deviation is larger than accepted error,
            // add new point, else continue to next segment.
            if (maxi != -1) {
                // Add space for the new point.
                simplified.resize(simplified.size() + 4);
                const int n = static_cast<int>(simplified.size()) / 4;
                for (int j = n - 1; j > i; --j) {
                    simplified[j * 4 + 0] = simplified[(j - 1) * 4 + 0];
                    simplified[j * 4 + 1] = simplified[(j - 1) * 4 + 1];
                    simplified[j * 4 + 2] = simplified[(j - 1) * 4 + 2];
                    simplified[j * 4 + 3] = simplified[(j - 1) * 4 + 3];
                }
                // Add the point.
                simplified[(i + 1) * 4 + 0] = points[maxi * 4 + 0];
                simplified[(i + 1) * 4 + 1] = points[maxi * 4 + 1];
                simplified[(i + 1) * 4 + 2] = points[maxi * 4 + 2];
                simplified[(i + 1) * 4 + 3] = maxi;
            } else {
                ++i;
            }
        }
    }

    for (int i = 0; i < simplified.size() / 4; ++i) {
        // The edge vertex flag is take from the current raw point,
        // and the neighbour region is take from the next raw point.
        const int ai = (simplified[i * 4 + 3] + 1) % pn;
        const int bi = simplified[i * 4 + 3];
        simplified[i * 4 + 3] =
            (points[ai * 4 + 3]
             & (BTS_GROUND_BUILD_CONTOUR_REG_MASK | BTS_GROUND_BUILD_AREA_BORDER))
            | (points[bi * 4 + 3] & BTS_GROUND_BUILD_BORDER_VERTEX);
    }
    return true;
}

void removeDegenerateSegments(btsGroundBuildTempVector<int>& simplified) {
    // Remove adjacent vertices which are equal on xz-plane,
    // or else the triangulator will get confused.
    int npts = static_cast<int>(simplified.size()) / 4;
    for (int i = 0; i < npts; ++i) {
        int ni = next(i, npts);

        if (vequal(btsGroundBuildMeshInternal::bufferAt(simplified.data(), i, 4),
                   btsGroundBuildMeshInternal::bufferAt(simplified.data(), ni, 4))) {
            // Degenerate segment, remove.
            for (int j = i; j < simplified.size() / 4 - 1; ++j) {
                simplified[j * 4 + 0] = simplified[(j + 1) * 4 + 0];
                simplified[j * 4 + 1] = simplified[(j + 1) * 4 + 1];
                simplified[j * 4 + 2] = simplified[(j + 1) * 4 + 2];
                simplified[j * 4 + 3] = simplified[(j + 1) * 4 + 3];
            }
            simplified.resize(simplified.size() - 4);
            npts--;
            --i; // Recheck shifted vertices after removing a duplicate.
        }
    }
}

} // namespace btsGroundBuildContoursInternal

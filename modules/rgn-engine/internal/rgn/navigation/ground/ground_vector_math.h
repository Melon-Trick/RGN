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
#pragma once

#include <cmath>

namespace rgn::ground_detail {

// Preserve the kernels' component order and pointer aliasing behavior.

inline void cross(float* dest, const float* v1, const float* v2) {
    dest[0] = v1[1] * v2[2] - v1[2] * v2[1];
    dest[1] = v1[2] * v2[0] - v1[0] * v2[2];
    dest[2] = v1[0] * v2[1] - v1[1] * v2[0];
}

inline float dot(const float* v1, const float* v2) {
    return v1[0] * v2[0] + v1[1] * v2[1] + v1[2] * v2[2];
}

inline void multiplyAdd(float* dest, const float* v1, const float* v2, const float s) {
    dest[0] = v1[0] + v2[0] * s;
    dest[1] = v1[1] + v2[1] * s;
    dest[2] = v1[2] + v2[2] * s;
}

inline void add(float* dest, const float* v1, const float* v2) {
    dest[0] = v1[0] + v2[0];
    dest[1] = v1[1] + v2[1];
    dest[2] = v1[2] + v2[2];
}

inline void subtract(float* dest, const float* v1, const float* v2) {
    dest[0] = v1[0] - v2[0];
    dest[1] = v1[1] - v2[1];
    dest[2] = v1[2] - v2[2];
}

inline void copy(float* dest, const float* v) {
    dest[0] = v[0];
    dest[1] = v[1];
    dest[2] = v[2];
}

inline float distanceSquared(const float* v1, const float* v2) {
    float dx = v2[0] - v1[0];
    float dy = v2[1] - v1[1];
    float dz = v2[2] - v1[2];
    return dx * dx + dy * dy + dz * dz;
}

inline void minimum(float* mn, const float* v) {
    mn[0] = (mn[0] < v[0] ? mn[0] : v[0]);
    mn[1] = (mn[1] < v[1] ? mn[1] : v[1]);
    mn[2] = (mn[2] < v[2] ? mn[2] : v[2]);
}

inline void maximum(float* mx, const float* v) {
    mx[0] = (mx[0] > v[0] ? mx[0] : v[0]);
    mx[1] = (mx[1] > v[1] ? mx[1] : v[1]);
    mx[2] = (mx[2] > v[2] ? mx[2] : v[2]);
}

inline float distanceSquaredXZ(const float* v1, const float* v2) {
    const float dx = v2[0] - v1[0];
    const float dz = v2[2] - v1[2];
    return dx * dx + dz * dz;
}
template <auto SquareRoot>
inline void normalize(float* v) {
    const float d = 1.0F / SquareRoot(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    v[0] *= d;
    v[1] *= d;
    v[2] *= d;
}

// Triangle-normal value contract. Inputs are finite binary32 positions and the
// output does not alias an input. Preserve the old component/rounding order for
// a finite positive binary32 squared norm. If that arithmetic collapses or
// overflows, recompute from the original positions in binary64; every difference,
// cross component and norm of finite binary32 inputs fits binary64. Degenerate
// or nonfinite input produces the existing zero normal. No slope/tolerance is
// selected here. Three fixed dimensions: O(1) time/auxiliary memory, no allocation,
// retained state or host callback. Standard math/environment costs remain; this
// repairs arithmetic range and claims no CPU/asymptotic gain.
template <auto SquareRoot>
inline void triangleNormal(float* normal, const float* a, const float* b, const float* c) {
    float first[3]{}, second[3]{};
    subtract(first, b, a);
    subtract(second, c, a);
    cross(normal, first, second);
    const float squared = dot(normal, normal);
    if (std::isfinite(squared) && squared > 0) {
        normalize<SquareRoot>(normal);
        return;
    }
    const double ux = static_cast<double>(b[0]) - static_cast<double>(a[0]),
                 uy = static_cast<double>(b[1]) - static_cast<double>(a[1]),
                 uz = static_cast<double>(b[2]) - static_cast<double>(a[2]);
    const double vx = static_cast<double>(c[0]) - static_cast<double>(a[0]),
                 vy = static_cast<double>(c[1]) - static_cast<double>(a[1]),
                 vz = static_cast<double>(c[2]) - static_cast<double>(a[2]);
    const double x = uy * vz - uz * vy, y = uz * vx - ux * vz, z = ux * vy - uy * vx;
    const double length = std::hypot(x, y, z);
    if (std::isfinite(length) && length > 0) {
        normal[0] = static_cast<float>(x / length);
        normal[1] = static_cast<float>(y / length);
        normal[2] = static_cast<float>(z / length);
    } else {
        normal[0] = normal[1] = normal[2] = 0;
    }
}

} // namespace rgn::ground_detail

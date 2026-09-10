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
#pragma once

namespace beyond_the_stars::ground_detail {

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

} // namespace beyond_the_stars::ground_detail

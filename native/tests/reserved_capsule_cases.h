#pragma once

#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <rgn_test/csv_fields.h>

/* Test data only. All three public consumers read the same retained CSV. */
typedef struct ReservedCapsuleCase {
    long id;
    float height, speed, acceleration, deceleration, jerk;
    long quarter_turn, reverse, delay_steps;
} ReservedCapsuleCase;

static inline int read_capsule_case(FILE* source, ReservedCapsuleCase* value) {
    char line[256];
    if (!fgets(line, sizeof(line), source))
        return -1;
    char* cursor = line;
    const int valid = rgn_test_csv_integer(&cursor, ',', &value->id)
                      && rgn_test_csv_float(&cursor, ',', &value->height)
                      && rgn_test_csv_float(&cursor, ',', &value->speed)
                      && rgn_test_csv_float(&cursor, ',', &value->acceleration)
                      && rgn_test_csv_float(&cursor, ',', &value->deceleration)
                      && rgn_test_csv_float(&cursor, ',', &value->jerk)
                      && rgn_test_csv_integer(&cursor, ',', &value->quarter_turn)
                      && rgn_test_csv_integer(&cursor, ',', &value->reverse)
                      && rgn_test_csv_integer(&cursor, '\n', &value->delay_steps)
                      && *cursor == '\0';
    return valid ? 9 : 0;
}

static inline double capsule_double(float value) {
#ifdef __cplusplus
    return static_cast<double>(value);
#else
    return (double)value;
#endif
}

/* Independent minimum distance of two linearly swept equal enclosing spheres.
 * The real capsule fits this sphere (height/2 >= radius); no flat-axis assumption. */
static inline double capsule_swept_gap(const float first[3],
                                       const float next_first[3],
                                       const float second[3],
                                       const float next_second[3],
                                       float height) {
    double relative[3], delta[3], dot = 0, squared = 0;
    for (int axis = 0; axis < 3; ++axis) {
        const double a = capsule_double(first[axis]), b = capsule_double(second[axis]);
        const double next_a = capsule_double(next_first[axis]),
                     next_b = capsule_double(next_second[axis]);
        relative[axis] = a - b;
        delta[axis] = (next_a - next_b) - relative[axis];
        dot += relative[axis] * delta[axis];
        squared += delta[axis] * delta[axis];
    }
    const double fraction = squared > 0 ? fmin(1., fmax(0., -dot / squared)) : 0;
    double distance_squared = 0;
    for (int axis = 0; axis < 3; ++axis) {
        const double component = relative[axis] + fraction * delta[axis];
        distance_squared += component * component;
    }
    const double diameter = capsule_double(height);
    return sqrt(distance_squared) - diameter;
}

/* Portable FNV-1a over little-endian IEEE binary32 positions, observation only. */
#ifdef __cplusplus
static_assert(sizeof(float) == sizeof(uint32_t));
#else
_Static_assert(sizeof(float) == sizeof(uint32_t), "ABI binary32 trace storage");
#endif
static inline uint64_t capsule_trace_hash(uint64_t hash, const float point[3]) {
    for (int axis = 0; axis < 3; ++axis) {
        uint32_t bits = 0;
        /* Equal-size copy proven above; optional Annex K is absent on MinGW/glibc. */
        // NOLINTNEXTLINE(clang-analyzer-security.insecureAPI.DeprecatedOrUnsafeBufferHandling)
        memcpy(&bits, &point[axis], sizeof(bits));
        for (unsigned byte = 0; byte < 4; ++byte) {
            hash ^= (bits >> (byte * 8U)) & 255U;
            hash *= UINT64_C(1099511628211);
        }
    }
    return hash;
}

static inline int capsule_oracle_contract(float diameter) {
    const float zero[3] = {0, 0, 0}, left[3] = {-2 * diameter, 0, 0};
    const float right[3] = {2 * diameter, 0, 0};
    const float tangent[3] = {0, diameter, 0}, vertical[3] = {0, 0, 2 * diameter};
    const double size = capsule_double(diameter);
    return capsule_swept_gap(left, left, right, right, diameter) == 3 * size
           && capsule_swept_gap(left, right, right, left, diameter) == -size
           && capsule_swept_gap(zero, zero, tangent, tangent, diameter) == 0
           && capsule_swept_gap(zero, zero, vertical, vertical, diameter) == size
           && capsule_swept_gap(zero, zero, zero, zero, diameter) == -size;
}

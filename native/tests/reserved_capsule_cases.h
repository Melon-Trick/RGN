#pragma once

#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Test data only. All three public consumers read the same retained CSV. */
typedef struct ReservedCapsuleCase {
    long id;
    float height, speed, acceleration, deceleration, jerk;
    long quarter_turn, reverse, delay_steps;
} ReservedCapsuleCase;

static inline int capsule_float(char** cursor, char delimiter, float* output) {
    char* end = *cursor;
    errno = 0;
    const float value = strtof(*cursor, &end);
    if (end == *cursor || errno || !isfinite(value) || *end != delimiter)
        return 0;
    *output = value;
    *cursor = end + 1;
    return 1;
}
static inline int capsule_integer(char** cursor, char delimiter, long* output) {
    char* end = *cursor;
    errno = 0;
    const long value = strtol(*cursor, &end, 10);
    if (end == *cursor || errno || value < 0 || value > INT_MAX || *end != delimiter)
        return 0;
    *output = value;
    *cursor = end + 1;
    return 1;
}
static inline int read_capsule_case(FILE* source, ReservedCapsuleCase* value) {
    char line[256];
    if (!fgets(line, sizeof(line), source))
        return -1;
    char* cursor = line;
    const int valid = capsule_integer(&cursor, ',', &value->id)
                      && capsule_float(&cursor, ',', &value->height)
                      && capsule_float(&cursor, ',', &value->speed)
                      && capsule_float(&cursor, ',', &value->acceleration)
                      && capsule_float(&cursor, ',', &value->deceleration)
                      && capsule_float(&cursor, ',', &value->jerk)
                      && capsule_integer(&cursor, ',', &value->quarter_turn)
                      && capsule_integer(&cursor, ',', &value->reverse)
                      && capsule_integer(&cursor, '\n', &value->delay_steps) && *cursor == '\0';
    return valid ? 9 : 0;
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
        const double a = first[axis], b = second[axis];
        const double next_a = next_first[axis], next_b = next_second[axis];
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
    const double diameter = height;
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
    const double size = diameter;
    return capsule_swept_gap(left, left, right, right, diameter) == 3 * size
           && capsule_swept_gap(left, right, right, left, diameter) == -size
           && capsule_swept_gap(zero, zero, tangent, tangent, diameter) == 0
           && capsule_swept_gap(zero, zero, vertical, vertical, diameter) == size
           && capsule_swept_gap(zero, zero, zero, zero, diameter) == -size;
}

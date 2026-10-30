#pragma once
/* Shared fixture transport for the C11 and C++ arrival-layout consumers. No algorithm. */
#include <rgn/native_api.h>

#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct ArrivalLayoutCase {
    unsigned group, index, count, option, maximum_options;
    float margin;
    RgnArrivalLayoutParticipant participant;
    unsigned status;
    RgnVec3 expected;
    float tolerance;
} ArrivalLayoutCase;
/* Every field must consume a number and a CSV separator without conversion overflow. */
static inline int arrival_case_unsigned(char** cursor, unsigned* output) {
    char* end = *cursor;
    unsigned long value = 0;
    errno = 0;
    value = strtoul(*cursor, &end, 10);
    if (end == *cursor || **cursor == '-' || errno || value > UINT_MAX
        || (*end != ',' && *end != '\n' && *end != '\r' && *end != '\0'))
        return 0;
#ifdef __cplusplus
    *output = static_cast<unsigned>(value);
#else
    *output = (unsigned)value;
#endif
    *cursor = *end == ',' ? end + 1 : end;
    return 1;
}
static inline int arrival_case_float(char** cursor, float* output) {
    char* end = *cursor;
    errno = 0;
    *output = strtof(*cursor, &end);
    if (end == *cursor || errno || (*end != ',' && *end != '\n' && *end != '\r' && *end != '\0'))
        return 0;
    *cursor = *end == ',' ? end + 1 : end;
    return 1;
}
static inline int read_arrival_layout_case(FILE* source, ArrivalLayoutCase* output) {
    char line[1024];
    char* cursor = line;
    unsigned i = 0;
    RgnArrivalLayoutParticipant initialized = RGN_ARRIVAL_LAYOUT_PARTICIPANT_INIT;
    unsigned* prefix[] = {
        &output->group, &output->index, &output->count, &output->option, &output->maximum_options};
    float* observations[] = {&output->margin,
                             &output->participant.start.x,
                             &output->participant.start.y,
                             &output->participant.start.z,
                             &output->participant.goal.x,
                             &output->participant.goal.y,
                             &output->participant.goal.z,
                             &output->participant.radius,
                             &output->participant.up.x,
                             &output->participant.up.y,
                             &output->participant.up.z,
                             &output->participant.arrival_tolerance,
                             &output->participant.waypoint_tolerance};
    float* result[] = {
        &output->expected.x, &output->expected.y, &output->expected.z, &output->tolerance};
    output->participant = initialized;
    if (!fgets(line, sizeof(line), source))
        return feof(source) ? EOF : 0;
    for (i = 0; i < sizeof(prefix) / sizeof(prefix[0]); ++i)
        if (!arrival_case_unsigned(&cursor, prefix[i]))
            return 0;
    for (i = 0; i < sizeof(observations) / sizeof(observations[0]); ++i)
        if (!arrival_case_float(&cursor, observations[i]))
            return 0;
    if (!arrival_case_unsigned(&cursor, &output->status))
        return 0;
    for (i = 0; i < sizeof(result) / sizeof(result[0]); ++i)
        if (!arrival_case_float(&cursor, result[i]))
            return 0;
    return *cursor == '\n' || *cursor == '\r' || *cursor == '\0' ? 23 : 0;
}
/* FNV-1a over explicitly ordered little-endian 32-bit words; fixture output identity only. */
static inline uint64_t arrival_layout_hash_word(uint64_t hash, uint32_t word) {
    const uint64_t fnv_prime = UINT64_C(1099511628211);
    unsigned shift = 0;
    for (shift = 0; shift < 32; shift += 8) {
        hash ^= (word >> shift) & UINT32_C(255);
        hash *= fnv_prime;
    }
    return hash;
}
static inline uint64_t arrival_layout_hash_float(uint64_t hash, float value) {
    uint32_t word = 0;
#ifdef __cplusplus
    static_assert(sizeof(value) == sizeof(word),
                  "The fixture hashes one float representation as a 32-bit word.");
#else
    _Static_assert(sizeof(value) == sizeof(word),
                   "The fixture hashes one float representation as a 32-bit word.");
#endif
    // Equal-sized local objects (asserted above); byte copy avoids float/integer aliasing.
    // NOLINTNEXTLINE(clang-analyzer-security.insecureAPI.DeprecatedOrUnsafeBufferHandling)
    memcpy(&word, &value, sizeof(word));
    return arrival_layout_hash_word(hash, word);
}

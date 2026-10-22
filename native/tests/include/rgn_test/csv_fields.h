#pragma once
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdlib.h>
// Portable fixture fields: finite floats and nonnegative integers <= INT_MAX.
// This input format is test data, never a behavioral ceiling in production.
static inline int rgn_test_csv_float(char** cursor, char delimiter, float* output) {
    char* end = *cursor;
    errno = 0;
    const float value = strtof(*cursor, &end);
    if (end == *cursor || errno || !isfinite(value) || *end != delimiter)
        return 0;
    *output = value;
    *cursor = end + 1;
    return 1;
}
static inline int rgn_test_csv_integer(char** cursor, char delimiter, long* output) {
    char* end = *cursor;
    errno = 0;
    const long value = strtol(*cursor, &end, 10);
    if (end == *cursor || errno || value < 0 || value > INT_MAX || *end != delimiter)
        return 0;
    *output = value;
    *cursor = end + 1;
    return 1;
}
static inline int rgn_test_csv_unsigned(char** cursor, char delimiter, unsigned* output) {
    long value = 0;
    if (!rgn_test_csv_integer(cursor, delimiter, &value))
        return 0;
#ifdef __cplusplus
    *output = static_cast<unsigned>(value);
#else
    *output = (unsigned)value;
#endif
    return 1;
}

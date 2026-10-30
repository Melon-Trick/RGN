#pragma once
#include <stdio.h>
#include <string.h>

#include <rgn_test/csv_fields.h>
// Shared test-only inputs, never a production capability whitelist. Native/host
// receipts stay distinct where host execution permissions reject before native work.
typedef struct CompositionCase {
    char name[48];
    unsigned domain;
    float velocity;
    unsigned orders, checks, native_status, studio_status;
} CompositionCase;
static inline int read_composition_case(FILE* source, CompositionCase* row) {
    char line[256];
    while (fgets(line, sizeof(line), source)) {
        if (line[0] == '#')
            continue;
        char* cursor = strchr(line, ',');
        if (!cursor)
            return 0;
#ifdef __cplusplus
        const size_t length = static_cast<size_t>(cursor - line);
#else
        const size_t length = (size_t)(cursor - line);
#endif
        if (!length || length >= sizeof(row->name))
            return 0;
        for (size_t i = 0; i < length; ++i)
            row->name[i] = line[i];
        row->name[length] = '\0';
        ++cursor;
        const int valid = rgn_test_csv_unsigned(&cursor, ',', &row->domain)
                          && rgn_test_csv_float(&cursor, ',', &row->velocity)
                          && rgn_test_csv_unsigned(&cursor, ',', &row->orders)
                          && rgn_test_csv_unsigned(&cursor, ',', &row->checks)
                          && rgn_test_csv_unsigned(&cursor, ',', &row->native_status)
                          && rgn_test_csv_unsigned(&cursor, '\n', &row->studio_status)
                          && *cursor == '\0';
        return valid ? 7 : 0;
    }
    return EOF;
}

#ifdef __cplusplus
struct CompositionFileCloser {
    void operator()(FILE* source) const noexcept {
        fclose(source);
    }
};
#endif

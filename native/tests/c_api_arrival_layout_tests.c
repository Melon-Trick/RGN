#include <rgn/native_api.h>

#include <float.h>
#include <inttypes.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arrival_layout_cases.h"

/* Four rounding units permit platform libm evaluation, not geometric clearance relaxation. */
static int close_value(float a, float b) {
    return fabsf(a - b) <= 4 * FLT_EPSILON * fmaxf(1, fabsf(b));
}
static int check_group(const ArrivalLayoutCase* group, uint64_t* hash, unsigned* rows) {
    unsigned i = 0;
    for (i = 0; i < group[0].count; ++i) {
        RgnArrivalLayoutResult result = RGN_ARRIVAL_LAYOUT_RESULT_INIT;
        const ArrivalLayoutCase* row = &group[i];
        if (rgn_navigation_arrival_layout_propose(&group[0].participant,
                                                  group[0].count,
                                                  sizeof(*group),
                                                  i,
                                                  RGN_ARRIVAL_LAYOUT_TANGENT_GRID,
                                                  group[0].option,
                                                  group[0].maximum_options,
                                                  group[0].margin,
                                                  &result)
                != RGN_NAVIGATION_SUCCESS
            || result.status != row->status
            || result.has_subset != (row->status == RGN_ARRIVAL_LAYOUT_SUCCESS))
            return 5;
        if (result.has_subset
            && (!close_value(result.position.x, row->expected.x)
                || !close_value(result.position.y, row->expected.y)
                || !close_value(result.position.z, row->expected.z)
                || result.tolerance != row->tolerance))
            return 6;
        *hash = arrival_layout_hash_word(*hash, result.status);
        *hash = arrival_layout_hash_word(*hash, result.has_subset);
        *hash = arrival_layout_hash_float(*hash, result.position.x);
        *hash = arrival_layout_hash_float(*hash, result.position.y);
        *hash = arrival_layout_hash_float(*hash, result.position.z);
        *hash = arrival_layout_hash_float(*hash, result.tolerance);
        ++*rows;
    }
    return 0;
}

static int check_placement(void) {
    RgnArrivalLayoutParticipant input[4];
    RgnArrivalLayoutResult output[4], saved[4];
    RgnArrivalPlacementInfo info = RGN_ARRIVAL_PLACEMENT_INFO_INIT;
    unsigned i = 0;
    for (i = 0; i < 4; ++i) {
        input[i] = RGN_ARRIVAL_LAYOUT_PARTICIPANT_INIT;
        input[i].start.x = (float)i;
        input[i].start.y = (float)(i * i);
        input[i].goal.x = 8;
        input[i].up.z = 1;
        input[i].radius = .3F;
        input[i].arrival_tolerance = 3;
        input[i].waypoint_tolerance = .25F;
        output[i] = RGN_ARRIVAL_LAYOUT_RESULT_INIT;
    }
    if (rgn_navigation_arrival_placement_prepare(input,
                                                 4,
                                                 sizeof(input[0]),
                                                 RGN_ARRIVAL_PLACEMENT_MINIMUM_COST_PERIMETER,
                                                 1,
                                                 4,
                                                 .05F,
                                                 65536,
                                                 NULL,
                                                 output,
                                                 4,
                                                 &info)
            != RGN_NAVIGATION_SUCCESS
        || info.status != RGN_PATH_SUCCESS || !info.peak_bytes)
        return 20;
    for (i = 0; i < 4; ++i)
        if (!output[i].has_subset || output[i].tolerance != .25F)
            return 21;
    // Equal local arrays; copy their complete representation to test rollback, including padding.
    // NOLINTNEXTLINE(clang-analyzer-security.insecureAPI.DeprecatedOrUnsafeBufferHandling)
    memcpy(saved, output, sizeof(saved));
    if (rgn_navigation_arrival_placement_prepare(input,
                                                 4,
                                                 sizeof(input[0]),
                                                 RGN_ARRIVAL_PLACEMENT_MINIMUM_COST_PERIMETER,
                                                 1,
                                                 4,
                                                 .05F,
                                                 1,
                                                 NULL,
                                                 output,
                                                 4,
                                                 &info)
            != RGN_NAVIGATION_SUCCESS
        || info.status != RGN_PATH_BUDGET_EXCEEDED
        || memcmp((const unsigned char*)saved, (const unsigned char*)output, sizeof(saved)) != 0)
        return 22;
    if (rgn_navigation_arrival_placement_prepare(input,
                                                 4,
                                                 sizeof(input[0]),
                                                 RGN_ARRIVAL_PLACEMENT_MINIMUM_COST_PERIMETER,
                                                 1,
                                                 4,
                                                 .05F,
                                                 65536,
                                                 NULL,
                                                 output,
                                                 3,
                                                 &info)
            != RGN_NAVIGATION_INVALID_ARGUMENT
        || memcmp((const unsigned char*)saved, (const unsigned char*)output, sizeof(saved)) != 0)
        return 23;
    return 0;
}

int main(int argc, char** argv) {
    FILE* source = NULL;
    char header[512];
    unsigned groups = 0, rows = 0;
    uint64_t hash = UINT64_C(14695981039346656037);
    ArrivalLayoutCase first;
    int fields = 0;
    int status = 0;
    ArrivalLayoutCase* group = NULL;
    if (check_placement())
        return 20;
    if (argc != 2)
        return 1;
    source = fopen(argv[1], "r");
    if (!source)
        return 1;
    if (!fgets(header, sizeof(header), source)) {
        fclose(source);
        return 1;
    }
    while ((fields = read_arrival_layout_case(source, &first)) == 23) {
        unsigned i = 0;
        if (first.index || !first.count || first.group != groups) {
            status = 2;
            goto cleanup;
        }
        group = (ArrivalLayoutCase*)calloc(first.count, sizeof(*group));
        if (!group) {
            status = 3;
            goto cleanup;
        }
        group[0] = first;
        for (i = 1; i < first.count; ++i)
            if (read_arrival_layout_case(source, &group[i]) != 23 || group[i].index != i
                || group[i].group != first.group || group[i].count != first.count) {
                status = 4;
                goto cleanup;
            }
        status = check_group(group, &hash, &rows);
        if (status)
            goto cleanup;
        free(group);
        group = NULL;
        ++groups;
    }
cleanup:
    free(group);
    fclose(source);
    if (status)
        return status;
    if (fields != EOF || groups != 216 || rows != 4968)
        return 7;
    printf("arrival_layout_groups=%u rows=%u fingerprint=%" PRIu64 "\n", groups, rows, hash);
    return 0;
}

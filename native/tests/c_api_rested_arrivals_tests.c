#include <rgn/native_api.h>

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct PaddedParticipant {
    RgnRestedArrivalParticipant value;
    uint64_t host_data;
} PaddedParticipant;

static int cohort_case(unsigned mode) {
    PaddedParticipant input[3];
    RgnArrivalLayoutResult output[3], saved[3];
    RgnRestedArrivalInfo info = RGN_RESTED_ARRIVAL_INFO_INIT;
    RgnNativeApi api = RGN_NATIVE_API_INIT;
    uint32_t expected = RGN_RESTED_ARRIVAL_SUCCESS;
    uint64_t maximum = 3, bytes = 65536;
    unsigned i = 0;
    for (i = 0; i < 3; ++i) {
        input[i].value = RGN_RESTED_ARRIVAL_PARTICIPANT_INIT;
        input[i].host_data = UINT64_MAX;
        input[i].value.position.x = (float)i;
        input[i].value.requested_tolerance = 4;
        input[i].value.execution_tolerance = .25F;
        input[i].value.pending = i != 2;
        input[i].value.allow_retarget = i != 2;
        output[i] = RGN_ARRIVAL_LAYOUT_RESULT_INIT;
        output[i].position.x = 123;
        output[i].tolerance = .75F;
    }
    // Equal local arrays; preserve all bytes, including padding, to detect mutation on refusal.
    // NOLINTNEXTLINE(clang-analyzer-security.insecureAPI.DeprecatedOrUnsafeBufferHandling)
    memcpy(saved, output, sizeof output);
    switch (mode) {
        case 1:
            input[1].value.allow_retarget = 0;
            expected = RGN_RESTED_ARRIVAL_DENIED;
            break;
        case 2:
            input[2].value.velocity.z = .001F;
            expected = RGN_RESTED_ARRIVAL_UNAVAILABLE;
            break;
        case 3:
            input[2].value.position.x = nextafterf(4, 5);
            expected = RGN_RESTED_ARRIVAL_UNAVAILABLE;
            break;
        case 4:
            input[1].value.position.x = nextafterf(3.75F, 4);
            expected = RGN_RESTED_ARRIVAL_UNAVAILABLE;
            break;
        case 5:
            input[2].value.pending = 2;
            expected = RGN_RESTED_ARRIVAL_INVALID_INPUT;
            break;
        case 6:
            input[2].value.struct_size = 8;
            expected = RGN_RESTED_ARRIVAL_INVALID_INPUT;
            break;
        case 7:
            input[2].value.allow_retarget = 2;
            expected = RGN_RESTED_ARRIVAL_INVALID_INPUT;
            break;
        case 8:
            bytes = 1;
            expected = RGN_RESTED_ARRIVAL_BUDGET_EXCEEDED;
            break;
        case 9:
            maximum = 2;
            expected = RGN_RESTED_ARRIVAL_BUDGET_EXCEEDED;
            break;
        case 10:
            input[0].value.pending = input[1].value.pending = 0;
            expected = RGN_RESTED_ARRIVAL_NOT_REQUESTED;
            break;
        default:
            break;
    }
    if (rgn_native_get_api(RGN_NATIVE_ABI_VERSION_MAJOR, &api) != RGN_NAVIGATION_SUCCESS
        || !api.rested_arrivals_propose)
        return 1;
    if (api.rested_arrivals_propose(
            &input[0].value, 3, sizeof input[0], maximum, bytes, NULL, output, 3, &info)
            != RGN_NAVIGATION_SUCCESS
        || info.status != expected)
        return 2;
    if (expected != RGN_RESTED_ARRIVAL_SUCCESS)
        return info.proposed == 0
                       && memcmp((const unsigned char*)saved,
                                 (const unsigned char*)output,
                                 sizeof output)
                              == 0
                   ? 0
                   : 3;
    if (info.proposed != 2 || info.peak_bytes == 0
        || memcmp(
               (const unsigned char*)&saved[2], (const unsigned char*)&output[2], sizeof output[2])
               != 0)
        return 4;
    for (i = 0; i < 2; ++i)
        if (!output[i].has_subset || output[i].position.x != input[i].value.position.x
            || output[i].tolerance != input[i].value.execution_tolerance)
            return 5;
    info = RGN_RESTED_ARRIVAL_INFO_INIT;
    if (rgn_navigation_rested_arrivals_propose(
            &input[0].value, 3, 1, 3, bytes, NULL, output, 3, &info)
        != RGN_NAVIGATION_INVALID_ARGUMENT)
        return 6;
    if (rgn_navigation_rested_arrivals_propose(
            &input[0].value, 3, sizeof input[0], 3, bytes, NULL, output, 2, &info)
        != RGN_NAVIGATION_INVALID_ARGUMENT)
        return 7;
    return 0;
}
int main(void) {
    unsigned mode = 0;
    for (mode = 0; mode < 11; ++mode) {
        int result = cohort_case(mode);
        if (result) {
            // Fixed literal format; unsigned/int arguments match its numeric conversions.
            // NOLINTNEXTLINE(clang-analyzer-security.insecureAPI.DeprecatedOrUnsafeBufferHandling)
            fprintf(stderr, "rested arrival C case %u: %d\n", mode, result);
            return result;
        }
    }
    puts("rested arrival C11 transport: 11 cases passed");
    return 0;
}

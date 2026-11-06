// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "probe.h"
#include <stdio.h>

static int32_t covers(void* context, uint64_t body, double minimum, double maximum) {
    const uint64_t expected = *(const uint64_t*)context;
    if (body != expected || minimum > 0 || maximum < 1)
        return -1;
    return 1;
}

int main(void) {
    uint64_t body = UINT64_C(0xfedcba9876543210);
    RgnProbeInput requests[] = {
        {1, 2, 4, 8, 1000, body},
        {1, 2, 0, 8, 1000, body},
        {1, 2, 4, 8, 0, body},
    };
    RgnProbeOutput results[3];
    if (rgnProbePrepare(requests, results, 3, covers, &body) != 0
        || results[0].status != rgnProbeReady || results[0].cost != 2 || results[0].work == 0
        || results[0].validationCalls != 1 || results[1].status != rgnProbeRefused
        || results[1].validationCalls != 0 || results[2].status != rgnProbeWorkLimit
        || results[2].validationCalls != 0) {
        fputs("C contract failed\n", stderr);
        return 1;
    }
    printf("C reference: cost=%.0f work=%llu scratch=%llu calls=%u\n",
           results[0].cost,
           (unsigned long long)results[0].work,
           (unsigned long long)results[0].scratchPeak,
           results[0].validationCalls);
    return 0;
}

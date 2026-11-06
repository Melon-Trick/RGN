// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <stdint.h>

#if defined(_WIN32)
    #if defined(RGN_PROBE_BUILD)
        #define RGN_PROBE_EXPORT __declspec(dllexport)
    #else
        #define RGN_PROBE_EXPORT __declspec(dllimport)
    #endif
#else
    #define RGN_PROBE_EXPORT __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef struct RgnProbeInput {
    double distance, duration, maximumSpeed, maximumAcceleration;
    uint64_t workLimit, body;
} RgnProbeInput;

typedef struct RgnProbeOutput {
    double cost;
    uint64_t work, scratchPeak;
    int32_t status;
    uint32_t validationCalls;
} RgnProbeOutput;

enum RgnProbeStatus {
    rgnProbeReady = 0,
    rgnProbeRefused = 1,
    rgnProbeWorkLimit = 2,
    rgnProbeCallbackFailure = 3,
    rgnProbeInvalid = 4,
    rgnProbeOther = 5
};

// Called synchronously on the caller's thread. 1 means covered, 0 means
// collision and any other value means the host query failed.
typedef int32_t (*RgnProbeValidate)(void* context, uint64_t body, double minimum, double maximum);

// Test-only surface. Returns 0 when all records have a result, -1 on an
// invalid invocation (including same-thread reentry), without writing.
// Arrays hold count aligned, nonoverlapping records and live for this call.
RGN_PROBE_EXPORT int32_t rgnProbePrepare(const RgnProbeInput* input,
                                         RgnProbeOutput* output,
                                         uint32_t count,
                                         RgnProbeValidate validate,
                                         void* context);

#ifdef __cplusplus
}
#endif

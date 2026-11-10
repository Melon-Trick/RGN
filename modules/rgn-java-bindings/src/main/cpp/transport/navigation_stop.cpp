// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation_stop.h"

using namespace rgn;
using namespace rgn_java;

RgnStatus rgn_java::access(const RgnNavigationStop* proof) noexcept {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!proof)
        return rgnInvalid;
    return proof->owner == std::this_thread::get_id() ? rgnReady : rgnWrongThread;
}
RgnStatus rgnExecutionCaptureStop(const RgnPlan* plan,
                                  uint64_t maximumBytes,
                                  RgnNavigationStop** output,
                                  RgnNavigationStopInfo* info) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output || !info)
        return rgnInvalid;
    *output = nullptr;
    *info = {};
    if (const auto status = access(plan); status != rgnReady)
        return status;
    const CallGuard guard;
    // Fixed observation + execution identity: O(1) capture time/retained bytes,
    // independent of graph/path/agent count. No query, callback or old owner pin.
    // Allocator controls, host ID lifetime and final retirement costs excluded.
    const auto value = executionStop(*plan);
    if (!value)
        return rgnAbsent;
    if (maximumBytes < sizeof(RgnNavigationStop))
        return rgnMemoryLimit;
    try {
        auto next = std::make_unique<RgnNavigationStop>(RgnNavigationStop{.value = *value});
        *info = {wireObservation(value->observation()),
                 {value->executionRevision().identity, value->executionRevision().revision},
                 sizeof(RgnNavigationStop)};
        *output = next.release();
        return rgnReady;
    } catch (const std::bad_alloc&) {
        return rgnAllocationFailure;
    } catch (...) {
        return rgnNativeFailure;
    }
}
RgnStatus rgnNavigationStopDestroy(RgnNavigationStop* proof) {
    if (const auto status = access(proof); status != rgnReady)
        return status;
    const CallGuard guard;
    delete proof;
    return rgnReady;
}

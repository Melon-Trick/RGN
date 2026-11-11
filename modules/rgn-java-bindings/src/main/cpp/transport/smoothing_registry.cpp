// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "smoothing_callback.h"
#include "plan.h"
#include <thread>

using namespace rgn;
using namespace rgn_java;

struct RgnSmoothingRegistry {
    explicit RgnSmoothingRegistry(const RgnSmoothingRegistryInput& value)
        : limits(value), work(value.work) {
        (void)work.consume(1);
    }
    const std::thread::id owner{std::this_thread::get_id()};
    const RgnSmoothingRegistryInput limits;
    WorkBudget work;
    uint64_t strategies{}, keyBytes{}, logicalBytes{};
    SmoothingRegistry registry;
};

namespace {
RgnStatus check(const RgnSmoothingRegistry* handle) noexcept {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!handle)
        return rgnInvalid;
    return handle->owner == std::this_thread::get_id() ? rgnReady : rgnWrongThread;
}
void report(const RgnSmoothingRegistry& handle, RgnSmoothingRegistryReport& output) noexcept {
    output = {handle.strategies, handle.keyBytes, handle.logicalBytes, handle.work.used()};
}
}

RgnStatus rgn_java::borrowSmoothingRegistry(const RgnSmoothingRegistry* handle,
                                            const SmoothingRegistry*& output) noexcept {
    output = nullptr;
    if (const auto status = check(handle); status != rgnReady)
        return status;
    output = &handle->registry;
    return rgnReady;
}
RgnStatus rgnSmoothingRegistryCreate(const RgnSmoothingRegistryInput* input,
                                     RgnSmoothingRegistry** output,
                                     RgnSmoothingRegistryReport* details) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output || !details)
        return rgnInvalid;
    *output = nullptr;
    *details = {};
    if (!input || input->maximumKeyBytes > PTRDIFF_MAX)
        return rgnInvalid;
    if (!input->work)
        return rgnWorkLimit;
    const CallGuard call;
    try {
        auto result = std::make_unique<RgnSmoothingRegistry>(*input);
        report(*result, *details);
        *output = result.release();
        return rgnReady;
    } catch (const std::bad_alloc&) {
        return rgnAllocationFailure;
    } catch (...) {
        return rgnNativeFailure;
    }
}
RgnStatus rgnSmoothingRegistryAdd(RgnSmoothingRegistry* handle,
                                  RgnSteeringKey key,
                                  RgnSmoothingCallback callback,
                                  void* user,
                                  RgnSmoothingRegistryReport* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output)
        return rgnInvalid;
    *output = {};
    if (const auto status = check(handle); status != rgnReady)
        return status;
    const CallGuard call;
    struct ReportOnExit {
        RgnSmoothingRegistry& handle;
        RgnSmoothingRegistryReport& output;
        ~ReportOnExit() {
            report(handle, output);
        }
    } onExit{*handle, *output};
    if (!callback || !key.data || !key.bytes || key.bytes > PTRDIFF_MAX)
        return rgnInvalid;
    constexpr uint64_t recordBytes = sizeof(std::string) + sizeof(SmoothingFunction) + 1;
    const auto remainingBytes = handle->limits.maximumBytes - handle->logicalBytes;
    if (handle->strategies >= handle->limits.maximumStrategies
        || key.bytes > handle->limits.maximumKeyBytes - handle->keyBytes
        || recordBytes > remainingBytes || key.bytes > remainingBytes - recordBytes)
        return rgnMemoryLimit;
    if (!handle->work.consume(1) || !handle->work.consume(key.bytes))
        return rgnWorkLimit;
    try {
        // N custom/R integrated entries and K key bytes: O(K log(N+R))
        // comparison/copy time, O(K) new logical payload and O(N+sum(K))
        // retained standard storage. Tree nodes, allocation and host payloads
        // are outside logicalBytes/credits; public N/K caps bound their growth.
        if (!addSmoothing(handle->registry, std::string(key.data, key.bytes), callback, user))
            return rgnInvalid;
        ++handle->strategies;
        handle->keyBytes += key.bytes;
        handle->logicalBytes += recordBytes + key.bytes;
        return rgnReady;
    } catch (const std::bad_alloc&) {
        return rgnAllocationFailure;
    } catch (...) {
        return rgnNativeFailure;
    }
}
RgnStatus rgnSmoothingRegistryInspect(const RgnSmoothingRegistry* handle,
                                      RgnSmoothingRegistryReport* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output)
        return rgnInvalid;
    *output = {};
    if (const auto status = check(handle); status != rgnReady)
        return status;
    report(*handle, *output);
    return rgnReady;
}
RgnStatus rgnSmoothingRegistryDestroy(RgnSmoothingRegistry* handle) {
    if (const auto status = check(handle); status != rgnReady)
        return status;
    const CallGuard call;
    delete handle;
    return rgnReady;
}

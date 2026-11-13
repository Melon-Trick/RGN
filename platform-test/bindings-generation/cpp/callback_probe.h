// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/avoidance.h>
#include <jni.h>
#include <memory>

namespace rgn_probe {
// Explicit test inputs; no production defaults or navigation algorithm here.
struct QueryLimits {
    std::uint64_t work, scratchBytes, repetitions;
    double begin, end;
};
struct QueryReport {
    rgn::MovementBoundsResult result;
    std::uint64_t used, peak;
    bool parentRestored;
};
// JNI-only input shape; borrowed for construction, retained by CallbackDispatch.
struct CallbackSource {
    jobject object;
};
class CallbackOwner {
public:
    CallbackOwner(rgn::MovementContingencyDescription, CallbackSource, std::uint64_t callbackBytes);
    ~CallbackOwner();
    CallbackOwner(const CallbackOwner&) = delete;
    CallbackOwner& operator=(const CallbackOwner&) = delete;
    rgn::MovementContingencyDescription description() const;
    QueryReport query(const QueryLimits&);

private:
    std::unique_ptr<rgn::MovementContingency> callback_;
};
std::uint64_t liveReferences() noexcept;
}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "callback_probe.h"
#include "callback_adapter.h"
#include "jni/support/query_context.h"
#include <rgn/support/quota_resource.h>
#include <limits>
#include <stdexcept>

namespace rgn_probe {
using namespace rgn_java::jni;
CallbackOwner::CallbackOwner(rgn::MovementContingencyDescription description,
                             CallbackSource source,
                             std::uint64_t callbackBytes)
    : callback_(makeContingency(description, source.object, callbackBytes)) {}
CallbackOwner::~CallbackOwner() = default;
rgn::MovementContingencyDescription CallbackOwner::description() const {
    return callback_->description();
}
QueryReport CallbackOwner::query(const QueryLimits& limits) {
    if (limits.scratchBytes > std::numeric_limits<std::size_t>::max())
        throw std::invalid_argument("Scratch size does not fit this platform");
    rgn::WorkBudget work(limits.work);
    rgn::QuotaResource memory(static_cast<std::size_t>(limits.scratchBytes),
                              *std::pmr::new_delete_resource());
    std::pmr::monotonic_buffer_resource scratch(&memory);
    rgn::WorkContext context{work, scratch};
    QueryScope parent(context);
    auto result = rgn::MovementBoundsResult{rgn::MovementStatus::refused, {}};
    bool restored = true;
    // R calls/B scratch allocations: O(R+B + host work), O(1) retained native state. Scratch
    // and callback metadata remain charged to the explicit shared grant; the
    // caller's monotonic resource may retain chunks until this attempt ends.
    for (std::uint64_t i = 0; i < limits.repetitions; ++i) {
        result = callback_->bounds(limits.begin, limits.end, context);
        restored = restored && QueryScope::current() == &parent;
        if (result.status != rgn::MovementStatus::ready || Call::current()->failed())
            break;
    }
    return {result, work.used(), memory.peak(), restored};
}
std::uint64_t liveReferences() noexcept {
    return GlobalReference::liveCount();
}
}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "robot_storage.h"
#include <rgn/support/quota_resource.h>

namespace rgn::mission_detail {
// Shared boundary for synchronous host observations, permit grants and
// demand notifications. A swallowed quota failure invalidates the reply.
template <class Invoke>
DecisionStatus invokeHost(RobotStorage& robot, WorkContext upstream, Invoke invoke) noexcept {
    QuotaResource memory(robot.limits.maximumHostScratchBytes, upstream.memory);
    WorkContext context{upstream.work, memory};
    try {
        invoke(context);
        if (context.work.exhausted())
            return DecisionStatus::workLimit;
        if (memory.exhausted())
            return DecisionStatus::memoryLimit;
        if (memory.allocationFailed())
            return DecisionStatus::allocationFailure;
        return DecisionStatus::ready;
    } catch (const QuotaResource::LimitExceeded&) {
        return DecisionStatus::memoryLimit;
    } catch (const std::bad_alloc&) {
        return DecisionStatus::allocationFailure;
    } catch (...) {
        return DecisionStatus::callbackFailure;
    }
}
} // namespace rgn::mission_detail

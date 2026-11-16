// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../../support/callback_dispatch.h"
#include <rgn/planning/coordination_schedule.h>

namespace rgn_java::jni::navigation::coordination {
jobject slotValue(JNIEnv&, const rgn::CoordinationSlot&);

class ScheduleWorld final : public rgn::CoordinationScheduleWorld {
public:
    ScheduleWorld(JNIEnv&, jobject, std::size_t maximumCallbackBytes);
    rgn::SourceRevision revision() const noexcept override;
    rgn::SearchSourceStatus exhaustionStatus() const noexcept override;
    rgn::CoordinationSlotCheck check(const rgn::CoordinationSlot&, rgn::WorkContext&) override;

private:
    CallbackDispatch dispatch_;
    const std::size_t maximumCallbackBytes_;
    jmethodID revision_, exhaustion_, check_;
};
}

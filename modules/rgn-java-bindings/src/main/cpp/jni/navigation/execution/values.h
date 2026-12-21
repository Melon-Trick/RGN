// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../values.h"
#include <rgn/navigation/execution_release.h>
#include <stdexcept>

namespace rgn_java::jni::navigation::execution {
// O(1) copied diagnostics/stack plus one callback-local native command pointer.
// No allocation, callback, owner, authority, grant or input root is created;
// host/VM conversion and actual kernel operations remain separate costs.
struct View {
    std::optional<rgn::ExecutionReport> report;
    std::optional<rgn::MovementObservation> arrival;
    const rgn::MovementCommand* pending{};
};
inline View view(const std::optional<rgn::MovementExecution>& owner) {
    return owner ? View{owner->report(),
                        owner->arrival(),
                        owner->pending() ? &*owner->pending() : nullptr}
                 : View{};
}
std::optional<rgn::ExecutionUpdate> current(const View&);
inline bool released(const View& owner) {
    const auto authority =
        owner.report ? owner.report->authority : rgn::ExecutionAuthority::notOwned;
    return rgn::executionReleased(authority, owner.pending != nullptr);
}
inline void requireReleased(const View& owner) {
    if (!released(owner))
        throw std::logic_error("Resolve physical authority before closing navigation");
}
rgn::ExecutionEvent readEvent(JNIEnv&, jobject);
rgn::MovementCommandKind readKind(JNIEnv&, jobject);
rgn::ExecutionReceipt readReceipt(JNIEnv&, jobject);
rgn::MovementPhasePermit readPhasePermitHeader(JNIEnv&, Record&);
jobject eventValue(JNIEnv&, rgn::ExecutionEvent);
jobject snapshot(JNIEnv&, const View&, const rgn::ExecutionUpdate&);
jobject command(JNIEnv&, const rgn::MovementCommand&);
jobject result(JNIEnv&,
               const View&,
               const std::optional<rgn::ExecutionUpdate>&,
               const rgn::MovementCommand* = nullptr,
               bool acknowledgeCause = true);
jobject admission(JNIEnv&,
                  const View&,
                  const rgn::NavigationAdmission&,
                  std::uint64_t work,
                  std::size_t controlBytes,
                  bool acknowledgeCause = true);
jobject samples(JNIEnv&,
                rgn::MovementWorld*,
                const rgn::MovementCommand*,
                jlong sequence,
                jobject revision,
                jobject limits);
}

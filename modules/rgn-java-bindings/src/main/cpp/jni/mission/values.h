// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../support/objects.h"
#include <rgn/mission/condition.h>

namespace rgn_java::jni::mission {
std::size_t size(jlong);
jobject status(JNIEnv&, rgn::DecisionStatus);
rgn::DecisionStatus readStatus(JNIEnv&, jobject);
jobject statistics(JNIEnv&, rgn::DecisionStatistics);
jobject reading(JNIEnv&, rgn::ConditionReading);
rgn::ConditionReading readReading(JNIEnv&, jobject);

template <class Peer>
Peer& peer(jlong handle) {
    if (!handle)
        throw std::invalid_argument("Missing mission owner");
    return *reinterpret_cast<Peer*>(static_cast<std::uintptr_t>(handle));
}

template <class Builder, class Limits>
class Setup {
public:
    Setup(Limits limits, jlong work)
        : work_(static_cast<std::uint64_t>(work)),
          builder_(limits, work_, *std::pmr::new_delete_resource()) {}

    Builder& builder() noexcept {
        return builder_;
    }

private:
    rgn::WorkBudget work_;
    Builder builder_;
};

template <class Value>
jobject buildResult(JNIEnv& env,
                    const char* resultType,
                    const char* ownerType,
                    rgn::DecisionStatus outcome,
                    std::optional<Value> value) {
    const auto statusValue = status(env, outcome);
    const auto result = [&](jobject owner) {
        return construct(env,
                         resultType,
                         "(Lrgn/mission/MissionStatus;Ljava/util/Optional;)V",
                         statusValue,
                         optional(env, owner));
    };
    if (!value)
        return result(nullptr);
    return publishPeer(env, std::make_unique<Value>(std::move(*value)), [&](jlong handle) {
        return result(construct(env, ownerType, "(J)V", handle));
    });
}
}

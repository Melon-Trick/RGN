// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "observation_table.h"
#include "input_source.h"
#include "choice_source.h"
#include <rgn/navigation/configuration.h>

namespace rgn_java::jni::steering {
// Synchronous borrowed request. Nonmovable: composition pointers and source
// references point into this exact object until the native builder returns.
class Request {
public:
    Request(JNIEnv&,
            jobject,
            const rgn::SteeringSettings&,
            const std::optional<rgn::SteeringChoice>&,
            rgn::SteeringMovementWorld&,
            const rgn::MovementObservation&,
            double,
            jobject limits,
            rgn::WorkBudget&,
            std::pmr::memory_resource& conversion,
            std::pmr::memory_resource& callback,
            std::optional<std::size_t>& selection,
            std::size_t previousInputBytes = 0,
            rgn::SteeringSettings* observationSettings = nullptr,
            bool standalone = false);
    Request(const Request&) = delete;
    rgn::SteeringRequest value() const {
        return value_;
    }
    [[nodiscard]] std::size_t inputBytes() const noexcept {
        return reader_.payloadBytes();
    }
    void reserveInputBytes(std::size_t bytes) {
        reader_.reservePayloadBytes(bytes);
    }

private:
    Reader reader_;
    CompositionData composition_;
    Reader::CompositionKeys wireKeys_;
    std::optional<rgn::BoundSteeringComposition> bound_;
    std::optional<ObservationTable> table_;
    std::optional<InputSource> source_;
    std::optional<ChoiceSource> acquired_;
    rgn::SteeringRequest value_{rgn::SteeringComposition{}};
};
}

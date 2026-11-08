// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/navigation/execution.h>
#include <cmath>
#include <ostream>
#include <stdexcept>

namespace rgn_parity {
inline void require(bool condition, const char* failure) {
    if (!condition)
        throw std::runtime_error(failure);
}

inline long long units(double value) {
    return std::llround(value * 1'000'000);
}

inline void traceVector(std::ostream& out, rgn::Vec3 value) {
    out << ' ' << units(value.x) << ' ' << units(value.y) << ' ' << units(value.z);
}

// Independent host integration of two acceleration samples over a cubic phase.
// The deterministic test actuator shares neither endpoint nor clock with the
// prediction until the receipt is applied. Fixed three-axis work and storage.
inline void advance(rgn::MovementObservation& observation,
                    const rgn::MovementCommand& command,
                    rgn::MovementWorld& world,
                    std::size_t samplingBytes,
                    std::pmr::memory_resource& memory) {
    rgn::WorkBudget sampleWork(16);
    const auto a = rgn::sampleMovement(*command.model(),
                                       command.candidate(),
                                       command.begin(),
                                       world,
                                       samplingBytes,
                                       sampleWork,
                                       memory);
    const auto b = rgn::sampleMovement(*command.model(),
                                       command.candidate(),
                                       command.end(),
                                       world,
                                       samplingBytes,
                                       sampleWork,
                                       memory);
    require(a.status == rgn::MovementStatus::ready && b.status == rgn::MovementStatus::ready,
            "sampling");
    const auto dt = command.end() - command.begin();
    auto& state = observation.state;
    state.position = state.position + state.velocity * dt
                     + (a.sample.acceleration * 2 + b.sample.acceleration) * (dt * dt / 6);
    state.velocity = state.velocity + (a.sample.acceleration + b.sample.acceleration) * (dt / 2);
    observation.time += dt;
}
}

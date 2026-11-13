// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "population.h"
#include "../../geometry/values.h"

namespace rgn_java::jni::avoidance {
// Synchronous borrow, no grant, index copy or peer registration. Nonmovable:
// the input references its exact owned population snapshot until return.
class Independent {
public:
    Independent(JNIEnv& env, jobject input) {
        if (!input)
            return;
        Record v(env, input);
        population_ =
            readPeer<PopulationPeer>(
                env,
                v.object("population", "Lrgn/internal/jni/motion/avoidance/NativePopulation;"),
                "rgn/internal/jni/motion/avoidance/NativePopulation")
                .value;
        const auto index = v.wide("selfIndex");
        if (index < 0)
            throw std::invalid_argument("Negative self index");
        std::optional<rgn::AvoidanceVelocityPlane> plane;
        if (const auto p = optionalValue(env, v.object("velocityPlane", "Ljava/util/Optional;"))) {
            Record value(env, p);
            plane = rgn::AvoidanceVelocityPlane{
                geometry::vector(env, value.object("normal", "Lrgn/geometry/Vec3;")),
                value.number("offset"),
                value.number("maximumResidual")};
        }
        value_.emplace(*population_,
                       static_cast<std::size_t>(index),
                       std::span<const rgn::AvoidanceCommitment>{},
                       nullptr,
                       v.flag("selfHullCoversPhase"),
                       plane);
    }
    Independent(const Independent&) = delete;
    const rgn::AvoidancePhaseInput* get() const {
        return value_ ? &*value_ : nullptr;
    }

private:
    std::optional<rgn::AvoidancePopulation> population_;
    std::optional<rgn::AvoidancePhaseInput> value_;
};
}

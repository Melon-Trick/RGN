// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "simulation/box_world.h"
#include <functional>
namespace rgn_tests {
using namespace rgn;
// Test defaults/hooks only; the development owner supplies the body validator.
struct BoxWorld final : rgn::studio::simulation::BoxBodyWorld {
    BoxWorld() : BoxBodyWorld({1}, {7, 1}, {0, -10, 0}, {.2, .5, .2}, true, 0, 20) {}
    std::function<std::optional<MovementBodyCheck>(
        const MovementCandidate&, MovementTrajectory&, WorkContext&)>
        hook;
    MovementBodyCheck
    validate(const MovementCandidate& c, MovementTrajectory& path, WorkContext& context) override {
        if (hook)
            if (auto result = hook(c, path, context))
                return *result;
        for (const auto* state : {&c.request().initial, &c.request().terminal})
            if (state->support && state->support->value != 1)
                return answer(MovementStatus::refused, MovementRefusal::support);
        return validateBody(c, path, context);
    }
};
} // namespace rgn_tests

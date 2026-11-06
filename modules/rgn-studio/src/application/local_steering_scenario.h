// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "settings.h"
#include "navigation/local_steering.h"
#include <cstdio>

namespace rgn::studio {
class LocalSteeringScenario {
public:
    LocalSteeringScenario(const Settings& settings, LocalSteeringControl& control)
        : settings_(settings), control_(control) {}
    void advance(double elapsed) {
        control_.frame(settings_.simulationDelta.value_or(elapsed));
    }
    void summary() const {
        const auto report = control_.report();
        const auto view = control_.view();
        const auto& observed = view.observation;
        const auto& boundary = report.localSteering->boundary;
        const auto& peer = view.companion;
        const auto& external = *report.external;
        const auto target = view.steeringTarget->position;
        const auto p = observed.state.position;
        std::printf("RGN Local steering: completed=%s phase=%u retargeted=%s revoked=%s sampled=%s "
                    "bounds=%s time=%.17g position=%.17g,%.17g,%.17g speed=%.17g owner=%llu "
                    "boundary_time=%.17g boundary_owner=%llu receipt=%u peer_time=%.17g "
                    "target=%.17g,%.17g,%.17g problem=%.*s\n",
                    control_.finished() ? "yes" : "no",
                    static_cast<unsigned>(report.phase),
                    report.localSteering->targetChanged ? "yes" : "no",
                    report.localSteering->proofRevoked ? "yes" : "no",
                    external.sampled ? "yes" : "no",
                    external.boundsValid ? "yes" : "no",
                    observed.time,
                    p.x,
                    p.y,
                    p.z,
                    observed.state.velocity.length(),
                    static_cast<unsigned long long>(observed.owner ? observed.owner->identity : 0),
                    boundary ? boundary->time : -1,
                    static_cast<unsigned long long>(
                        boundary && boundary->owner ? boundary->owner->identity : 0),
                    static_cast<unsigned>(external.receipt ? external.receipt->status
                                                           : ExecutionReceiptStatus::unknown),
                    peer ? peer->time : -1,
                    target.x,
                    target.y,
                    target.z,
                    static_cast<int>(report.problem.size()),
                    report.problem.empty() ? "" : report.problem.data());
    }

private:
    const Settings& settings_;
    LocalSteeringControl& control_;
};
}

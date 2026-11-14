// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/navigation/execution.h>
#include <rgn/motion/steering_program.h>
#include <rgn/motion/avoidance.h>
namespace rgn {
// Complete local-control input, independent of route/search/profile state.
// Snapshot values before host calls. Shared choices/upstreams outlive their
// retained copies; preparation never manufactures an authority or a new grant.
struct SteeringConfiguration {
    SourceRevision revision;
    MovementChecks checks;
    MovementExecutionSettings execution;
    SteeringSettings steering;
    std::optional<SteeringChoice> choice;
    std::optional<AvoidancePhaseSettings> avoidance;
};
}

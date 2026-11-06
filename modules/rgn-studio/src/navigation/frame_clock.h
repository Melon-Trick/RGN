// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "journey.h"
#include <algorithm>
#include <cmath>

namespace rgn::studio {
template <class Running, class Clock, class Step>
bool advanceFrameClock(double elapsed,
                       const JourneySettings& settings,
                       double& backlog,
                       Running running,
                       Clock clock,
                       Step step) {
    if (!std::isfinite(elapsed) || elapsed < 0
        || !std::isfinite(backlog + elapsed * settings.playbackRate))
        return false;
    backlog += elapsed * settings.playbackRate;
    for (std::size_t i = 0;
         i < settings.maximumStepsPerFrame && running() && backlog >= settings.physicalStep;
         ++i) {
        const auto before = clock();
        step();
        // Command-only steps do not consume simulated time. The frame cap still
        // bounds their number. Short final intervals charge their observed time.
        backlog = std::max(0., backlog - (clock() - before));
    }
    return true;
}
}

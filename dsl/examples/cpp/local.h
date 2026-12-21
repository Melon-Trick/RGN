// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/dsl/runtime.h>

namespace example {
inline rgn::dsl::Trip start(rgn::dsl::LocalHost& host, rgn::MissionValue destination) {
    auto engine = rgn::runtime().host(host).build().value();
    auto robot = engine.robot(host.body()).build().value();
    return robot.travelTo(destination).start().value();
}

inline rgn::RobotJourneyStep onFrame(rgn::dsl::Trip& trip, const rgn::dsl::Frame& frame) {
    return trip.tick(frame);
}
}

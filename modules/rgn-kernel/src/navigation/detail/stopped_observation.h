// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/movement/movement.h>
#include <cmath>

namespace rgn::navigation_detail {
// Same physical state in an identical source epoch. A host may publish a
// later sample while planning, but cannot assign new facts to an old version.
inline bool confirmsStoppedState(const MovementObservation& previous,
                                 const MovementObservation& current) noexcept {
    return !previous.owner && !current.owner && current.body.value == previous.body.value
           && current.source == previous.source && current.state == previous.state
           && std::isfinite(current.time) && current.version >= previous.version
           && (current.version == previous.version ? current.time == previous.time
                                                   : current.time >= previous.time);
}
} // namespace rgn::navigation_detail

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/movement/movement.h>
#include <cmath>

namespace rgn::navigation_detail {
inline bool sameStoppedBody(const MovementObservation& previous,
                            const MovementObservation& current) noexcept {
    return !previous.owner && !current.owner && current.body.value == previous.body.value
           && current.state == previous.state && std::isfinite(current.time);
}

// Same physical state in an identical source epoch. A host may publish a
// later sample while planning, but cannot assign new facts to an old version.
inline bool confirmsStoppedState(const MovementObservation& previous,
                                 const MovementObservation& current) noexcept {
    return sameStoppedBody(previous, current) && current.source == previous.source
           && current.version >= previous.version
           && (current.version == previous.version ? current.time == previous.time
                                                   : current.time >= previous.time);
}

// Only use this to stage a new physically validated connector. It does not
// qualify admission or refresh an existing movement/stop certificate.
inline bool reobservedStopAfterEdit(const MovementObservation& previous,
                                    const MovementObservation& current) noexcept {
    return sameStoppedBody(previous, current) && current.source.identity == previous.source.identity
           && current.source.revision > previous.source.revision
           && current.version > previous.version && current.time >= previous.time;
}
} // namespace rgn::navigation_detail

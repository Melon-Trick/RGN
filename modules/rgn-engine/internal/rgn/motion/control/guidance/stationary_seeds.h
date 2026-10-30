#pragma once

#include <rgn/motion/control/navigation_stationary_ground.h>

namespace rgn::motion_detail {
/// Borrowed synchronous seed sink. The owner polls execution, certifies each
/// candidate against all bodies/terrain and admits node storage before retaining
/// it. A pattern emits proposals only; it never certifies, searches or publishes.
/// Any callback failure propagates to the common proposer. Neither side retains
/// the other, the query or its observations beyond this invocation.
class StationarySeedSink {
public:
    StationarySeedSink() = default;
    StationarySeedSink(const StationarySeedSink&) = delete;
    StationarySeedSink& operator=(const StationarySeedSink&) = delete;
    StationarySeedSink(StationarySeedSink&&) = delete;
    StationarySeedSink& operator=(StationarySeedSink&&) = delete;
    virtual ~StationarySeedSink() = default;
    virtual void check() const = 0;
    virtual void candidate(Vec3) = 0;
};
/// Stateless built-in pattern contract. Composition selects patterns centrally;
/// graph validation, admission, routing and publication remain shared.
using StationarySeedEmitter = void (*)(const NavigationStationaryGroundQuery&, StationarySeedSink&);
/// Structural upper bounds belong to the registered pattern, not its consumers.
/// emit must submit at most perBody*B + perPair*B*(B-1)/2 candidates.
struct StationarySeedPattern {
    StationarySeedEmitter emit;
    std::size_t perBody, perPair;
};
void seedStationaryCorners(const NavigationStationaryGroundQuery&, StationarySeedSink&);
void seedStationaryGapNecks(const NavigationStationaryGroundQuery&, StationarySeedSink&);
void seedStationaryEndpointTangents(const NavigationStationaryGroundQuery&, StationarySeedSink&);
} // namespace rgn::motion_detail

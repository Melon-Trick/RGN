#pragma once

#include <cstddef>

namespace rgn {
struct AvoidanceIntentSettings;
struct AvoidanceIntentResult;
namespace avoidance_detail {
struct IntentForecast;
struct MotionIntentCache;

/// Ordered distinct slots in one exclusively owned forecast group.
struct IntentForecastPair {
    std::size_t first{}, second{};
};

/// Replace two trajectories in an already completed, pair-certified group.
/// Trials must come from the shared physical rollout, with unchanged slot input
/// metadata and no appended hold. The group owns its admitted terminal holds.
/// Certifies both trials against each other and every untouched participant;
/// reserves both new holds before mutation, then exchanges only forecast payloads
/// using the identical cache resource. Extends existing holds without allocation.
/// On refusal, interruption or allocation exception, the complete group and its
/// commands are unchanged; trial capacities and cumulative work may change.
/// No host/runtime publication occurs. Exceptions propagate to the optional
/// policy owner. The final exchange has no allocation, callback or reclamation;
/// old payload reclamation belongs to the caller's subsequent trial destruction.
[[nodiscard]] bool replaceIntentForecastPair(MotionIntentCache&,
                                             IntentForecastPair,
                                             IntentForecast& first,
                                             IntentForecast& second,
                                             const AvoidanceIntentSettings&,
                                             AvoidanceIntentResult&);
} // namespace avoidance_detail
} // namespace rgn

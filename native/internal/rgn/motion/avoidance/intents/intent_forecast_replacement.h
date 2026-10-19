#pragma once

#include <cstddef>
#include <span>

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

/// Borrowed, ordered replacement in one exclusively owned completed group.
/// Neither the entry nor the pointed trial is retained. Slots and trial objects
/// must be distinct; trials may not alias any cache actor. Null trials are invalid.
struct IntentForecastReplacement {
    std::size_t slot{};
    IntentForecast* trial{};
};

/// Atomically replace a nonempty subset of a completed, pair-certified group.
/// Trials come from the shared physical rollout with unchanged input metadata,
/// the cache allocator, exact terminal rest and no appended hold. The caller owns
/// trial lifetimes and exclusive access to the cache, entries and trial objects.
/// Entries need not be sorted: their order determines pair-oracle/diagnostic order.
/// Certifies every trial pair and each trial against every untouched participant;
/// reserves ALL trial holds before mutation. Refusal/interruption/exception leaves
/// the complete group and commands unchanged; trial capacities and cumulative
/// work may change. Exchanges only payloads; identities and observations stay put.
/// Untouched stationary holds extend without allocation. Final exchange performs
/// no allocation, callback or reclamation; old payload retirement stays with the
/// caller. No runtime publication or progress/arrival guarantee is supplied.
[[nodiscard]] bool replaceIntentForecasts(MotionIntentCache&,
                                          std::span<const IntentForecastReplacement>,
                                          const AvoidanceIntentSettings&,
                                          AvoidanceIntentResult&);

/// Ordered two-entry adapter to replaceIntentForecasts, with identical guarantees.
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

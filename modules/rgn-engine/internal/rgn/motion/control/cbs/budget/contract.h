#pragma once
#include <rgn/motion/control/navigation_reservation_cbs_settings.h>

#include <chrono>
#include <concepts>
#include <cstddef>
#include <limits>

namespace rgn::coordination_detail {
/// Query-local immutable admission plan, composed once. Counts protect their
/// representable counters; memory still belongs to the existing admitted PMR.
/// No settings/control/callback ownership escapes and no restart resets time.
struct CbsBudgetPlan {
    static constexpr std::size_t unlimitedCount = std::numeric_limits<std::size_t>::max();
    std::size_t maximumNodes, maximumExpansions;
    std::chrono::steady_clock::time_point deadline;
};
/// Domain-derived ceiling for optional memoization entries, never a correctness
/// certificate. One slot per candidate route/departure option is an allocation
/// ceiling, not a claim that all pair keys fit; eviction recomputes unchanged
/// physical queries. Cache owners still admit their own byte fractions via PMR.
struct CbsCacheDomainExtent {
    std::size_t agents, maximumRoutes, delaySteps;
};
template <class Policy>
concept CbsBudgetPolicy = requires(const NavigationReservationCbsSettings& settings) {
    { Policy::prepare(settings) } -> std::same_as<CbsBudgetPlan>;
    { Policy::cacheCapacity(settings, CbsCacheDomainExtent{}) } -> std::same_as<std::size_t>;
};
struct CbsFixedBudget {
    static CbsBudgetPlan prepare(const NavigationReservationCbsSettings& settings);
    static std::size_t cacheCapacity(const NavigationReservationCbsSettings&, CbsCacheDomainExtent);
};
struct CbsTimeMemoryBudget {
    static CbsBudgetPlan prepare(const NavigationReservationCbsSettings& settings);
    static std::size_t cacheCapacity(const NavigationReservationCbsSettings&, CbsCacheDomainExtent);
};
/// Select a registered native policy once; reject unsupported identities.
CbsBudgetPlan composeCbsBudget(const NavigationReservationCbsSettings& settings);
std::size_t composeCbsCacheCapacity(const NavigationReservationCbsSettings&, CbsCacheDomainExtent);
} // namespace rgn::coordination_detail

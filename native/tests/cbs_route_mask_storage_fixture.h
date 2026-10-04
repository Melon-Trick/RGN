#pragma once
#include <rgn/motion/control/cbs/difference_bounds_layout.h>
#include <rgn/motion/control/cbs/pair_matching.h>
#include <rgn/motion/control/cbs/retained_capacity.h>
#include <rgn/motion/control/cbs/route_mask_storage.h>
#include <rgn/motion/control/navigation_reservation_catalog.h>
#include <rgn/motion/control/navigation_reservation_recovery.h>
#include <rgn/motion/control/reservation_candidate_view.h>
#include <rgn/motion/control/reservation_cbs_occupancy.h>
#include <rgn/motion/control/reservation_cbs_relative_domain.h>
#include <rgn/motion/control/reservation_cbs_search.h>
#include <rgn/motion/control/reservation_route_mask_storage_contract.h>
#include <rgn/motion/control/route_masks/certified_byte.h>
#include <rgn/motion/control/route_masks/full_word.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_failure.h>

#include <array>
#include <bit>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <limits>
#include <map>
#include <new>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

#include "cbs_difference_bounds_fixture.h"
#include "cbs_route_normalization_fixture.h"
namespace cbs_test::route_mask_storage {
using namespace rgn;
using namespace rgn::coordination_detail;
using ByteDomain = ReservationCbsRelativeStorageDomain<CbsDefaultDifferenceBoundsLayout,
                                                       CbsDefaultPairMatching,
                                                       ReservationCertifiedByteRouteMasks>;
using FullDomain = ReservationCbsRelativeDomain;
inline void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
struct Stats {
    std::size_t masks{}, subsets{}, ordering{}, domainCases{}, prefixes{}, captureCases{},
        dispatchCases{};
};
inline void maskValues(Stats& stats) {
    const ReservationCertifiedByteRouteMasks byte;
    const ReservationFullWordRouteMasks full;
    for (unsigned width = 1; width <= 8; ++width) {
        const auto limit = std::uint64_t{1} << width;
        require(byte.supports(width) && full.supports(width), "admitted width");
        for (std::uint64_t value = 0; value < limit; ++value) {
            const auto narrow = byte.store(value);
            require(narrow == full.store(value), "initial value identity");
            ++stats.masks;
            for (auto subset = value;; subset = (subset - 1) & value) {
                auto stored = narrow;
                assignReservationRouteMask(stored, subset);
                require(stored == subset && std::popcount(stored) == std::popcount(subset),
                        "every subset and high byte bit retained");
                ++stats.subsets;
                if (!subset)
                    break;
            }
        }
    }
}
inline void orderings(Stats& stats) {
    const ReservationCertifiedByteRouteMasks byte;
    for (std::uint64_t a = 0; a < 256; ++a)
        for (std::uint64_t b = 0; b < 256; ++b) {
            const std::array wide{a, b}, nextWide{b, a};
            const std::array narrow{byte.store(a), byte.store(b)},
                nextNarrow{byte.store(b), byte.store(a)};
            require((wide <=> nextWide) == (narrow <=> nextNarrow),
                    "state lexicographic ordering cannot change with word width");
            ++stats.ordering;
        }
}
inline void highIdentities() {
    const ReservationFullWordRouteMasks full;
    for (unsigned bit = 0; bit < 64; ++bit) {
        const auto value = std::uint64_t{1} << bit;
        auto stored = full.store(value);
        assignReservationRouteMask(stored, value);
        require(stored == value && std::countr_zero(stored) == static_cast<int>(bit),
                "fallback must preserve every uint64 route identity");
    }
}
inline std::vector<NavigationPreparedReservation> routes(std::size_t count) {
    std::vector<NavigationPreparedReservation> result(count);
    for (std::size_t i = 0; i < count; ++i) {
        auto& route = result[i];
        route.execution.identity = 17;
        const auto x = static_cast<float>(i);
        route.schedule.points = {{{x, 0, 0}, 0}, {{x + 1, 0, 0}, 1}, {{x + 1, 0, 0}, 2}};
    }
    return result;
}
template <class Domain>
inline std::pair<std::uint64_t, std::size_t>
domain(std::size_t count, std::size_t quota, PathStatus refusal, bool unsupported, Stats& stats) {
    cbs_test::difference_bounds::BoundedMemory memory(std::size_t{1024} * 1024);
    std::uint64_t result{};
    std::size_t work{};
    {
        const auto forecast = routes(count);
        const std::array catalogs{NavigationPreparedReservationCatalog{forecast}};
        const motion_detail::ReservationCandidateView agents(catalogs);
        std::size_t admitted{};
        const auto earliest = [](std::size_t,
                                 std::optional<CbsOption>,
                                 std::span<const CbsFixedOccupancy>,
                                 std::optional<CbsOption> minimum,
                                 std::optional<std::size_t> route = std::nullopt) {
            return std::optional<CbsOption>{minimum.value_or(CbsOption{route.value_or(0), 0})};
        };
        const auto expand = [&] {
            if (work == quota)
                throw query_detail::QueryFailure(refusal);
            ++work;
        };
        auto context = CbsSearchContext{
            std::size_t{1},
            std::size_t{128},
            admitted,
            &memory,
            earliest,
            [](std::size_t, CbsOption, std::size_t, CbsOption) { return false; },
            [](std::size_t, CbsOption option) { return static_cast<double>(option.route); },
            expand,
            [](std::span<const CbsOption>) {}};
        Domain instance(agents, 7, &memory);
        typename Domain::Node node(&memory);
        node.options = {{0, 0}};
        bool refused = false;
        PathStatus status = PathStatus::success;
        try {
            instance.initialize(context, node);
            context.assignCost(node);
            result = node.constraints.routes[0];
            const auto expected = count == 64 ? ~std::uint64_t{} : (std::uint64_t{1} << count) - 1;
            require(result == expected, "initialized masks preserve highest admitted route");
            if (count > 1) {
                const auto children = instance.split(context, node, 0, 0);
                require(children.children[0] && children.children[1], "route partition exhaustive");
                require(children.children[0]->constraints.routes[0] == 1
                            && children.children[1]->constraints.routes[0]
                                   == (expected & ~std::uint64_t{1})
                            && children.children[1]->options[0].route == 1,
                        "fixed and alternative partitions preserve native order and identities");
            }
        } catch (const query_detail::QueryFailure& e) {
            refused = true;
            status = e.status;
        }
        require(unsupported ? (refused && status == PathStatus::invalidRequest && work == 0)
                            : (!refused || status == refusal),
                "explicit unsupported storage or propagated paid control");
        if (!unsupported)
            require(refused == (work == quota), "exact paid prefix cannot complete extra work");
        ++stats.domainCases;
    }
    require(memory.liveBytes() == 0, "route vector, matrix and cloned nodes release PMR");
    return {result, work};
}
inline void domainCampaign(Stats& stats) {
    for (std::size_t count : {1U, 4U, 8U}) {
        const auto baseline = domain<FullDomain>(count,
                                                 std::numeric_limits<std::size_t>::max(),
                                                 PathStatus::budgetExceeded,
                                                 false,
                                                 stats);
        const auto compact = domain<ByteDomain>(count,
                                                std::numeric_limits<std::size_t>::max(),
                                                PathStatus::budgetExceeded,
                                                false,
                                                stats);
        require(baseline == compact, "same initialization/partition trace and bits");
        for (const auto status : {PathStatus::budgetExceeded, PathStatus::cancelled})
            for (std::size_t quota = 0; quota < baseline.second; ++quota) {
                require(domain<FullDomain>(count, quota, status, false, stats)
                            == domain<ByteDomain>(count, quota, status, false, stats),
                        "wide/byte controls and partial initialization exact");
                ++stats.prefixes;
            }
    }
    for (std::size_t count : {9U, 16U, 32U, 64U})
        domain<FullDomain>(count,
                           std::numeric_limits<std::size_t>::max(),
                           PathStatus::budgetExceeded,
                           false,
                           stats);
    domain<ByteDomain>(
        9, std::numeric_limits<std::size_t>::max(), PathStatus::budgetExceeded, true, stats);
    cbs_test::route_support::normalization<FullDomain>();
    cbs_test::route_support::normalization<ByteDomain>();
}
struct Occupant {
    std::vector<NavigationTimedPoint> points;
};
inline void captures(Stats& stats) {
    for (std::size_t count : {1U, 4U, 8U, 9U, 16U, 64U}) {
        cbs_test::difference_bounds::BoundedMemory memory(4096);
        {
            const auto first = routes(count), second = routes(1);
            const std::array catalogs{NavigationPreparedReservationCatalog{first},
                                      NavigationPreparedReservationCatalog{second}};
            const std::map<std::uint64_t, Occupant> empty;
            NavigationReservationSettings settings;
            settings.agents(128).points(1024);
            const auto captured = captureCbsRetainedCapacity(
                motion_detail::ReservationCandidateView(catalogs), empty, settings, 1024, &memory);
            require(captured.maximumRoutes == count && captured.owners.size() == 2
                        && captured.owns(17),
                    "metadata reuses existing captured owner loop and keeps identities");
        }
        require(memory.liveBytes() == 0, "cardinality adds no retained allocation");
        ++stats.captureCases;
    }
}
inline void dispatch(Stats& stats) {
    for (std::size_t maximum : {0U, 1U, 4U, 8U, 9U, 16U, 32U, 64U, 65U}) {
        const auto result =
            withCbsRouteMaskStorage(maximum, [&]<class Layout>(const Layout& layout) {
                return std::pair{sizeof(typename Layout::Storage), layout.supports(maximum)};
            });
        require(result.first == (maximum >= 1 && maximum <= 8 ? 1U : 8U)
                    && result.second == (maximum >= 1 && maximum <= 64),
                "central capability dispatch and unsupported count explicit");
        ++stats.dispatchCases;
    }
}
inline void footprints() {
    for (std::size_t count : {1U, 2U, 8U, 24U, 64U}) {
        cbs_test::difference_bounds::BoundedMemory memory(count);
        {
            ByteDomain::State compact(&memory);
            compact.routes.resize(count);
            require(memory.liveBytes() == count,
                    "compact route vector uses exactly one byte per agent");
        }
        require(memory.liveBytes() == 0, "compact state vector releases its footprint");
        bool refused = false;
        try {
            FullDomain::State wide(&memory);
            wide.routes.resize(count);
        } catch (const std::bad_alloc&) {
            refused = true;
        }
        require(refused && memory.liveBytes() == 0,
                "same cap must reject the previous eight-byte vector without a lease");
    }
}
inline void verify() {
    Stats stats;
    maskValues(stats);
    orderings(stats);
    highIdentities();
    domainCampaign(stats);
    captures(stats);
    dispatch(stats);
    footprints();
    require(stats.masks == 510 && stats.subsets == 9840 && stats.ordering == 65536
                && stats.domainCases == 323 && stats.prefixes == 156 && stats.captureCases == 6
                && stats.dispatchCases == 9,
            "mask storage campaign must remain complete");
    std::cout << "mask_values=" << stats.masks << " subsets=" << stats.subsets
              << " ordering_pairs=" << stats.ordering << " domain_cases=" << stats.domainCases
              << " paid_prefixes=" << stats.prefixes << " captured_counts=" << stats.captureCases
              << " dispatch_cases=" << stats.dispatchCases
              << " normalizations=24 high_identities=64 footprint_caps=5\n";
}
} // namespace cbs_test::route_mask_storage
#pragma once

#include <rgn/motion/control/cbs/pairs/cached_first_contact.h>
#include <rgn/motion/control/cbs/pairs/pair_contact_diagnostic.h>
#include <rgn/motion/control/cbs/pairs/pair_contact_enrichment.h>
#include <rgn/motion/control/cbs/pairs/pair_geometry.h>
#include <rgn/motion/control/cbs/pairs/pair_witness.h>
#include <rgn/motion/control/cbs/relative_conflicts/boolean_storage.h>
#include <rgn/planning/core/query_failure.h>

#include <array>
#include <cstdint>
#include <new>
#include <stdexcept>
#include <utility>

#include "cbs_scratch_resource.h"

namespace cbs_test {
struct PairContactInputs {
    std::array<rgn::NavigationPreparedReservation, 4> routes;
    PairContactInputs() {
        routes[0].schedule.points = {{{-2, 0, 0}, 0}, {{2, 0, 0}, 2}, {{2, 0, 0}, 3}};
        routes[1].schedule.points = {
            {{-2, 0, 0}, 0}, {{-1, 1, 0}, .5}, {{2, 0, 0}, 2}, {{2, 0, 0}, 3}};
        routes[2].schedule.points = {{{0, -2, 0}, 0}, {{0, 2, 0}, 2}, {{0, 2, 0}, 3}};
        routes[3].schedule.points = {
            {{0, -2, 0}, 0}, {{1, -1, 0}, .5}, {{0, 2, 0}, 2}, {{0, 2, 0}, 3}};
        for (std::size_t i = 0; i < routes.size(); ++i) {
            routes[i].execution.identity = i < 2 ? 17 : 39;
            routes[i].execution.radius = i < 2 ? .1F : .25F;
            routes[i].observed.position = routes[i].schedule.points.front().position;
            routes[i].schedule.terminal.position = routes[i].schedule.points.back().position;
        }
    }
    auto catalogs() const {
        using Catalog = rgn::NavigationPreparedReservationCatalog;
        const std::span<const rgn::NavigationPreparedReservation> all(routes);
        return std::array<Catalog, 2>{{{all.first(2)}, {all.last(2)}}};
    }
};

inline auto pairContactCapture(rgn::motion_detail::ReservationCandidateView agents,
                               std::pmr::memory_resource* memory) {
    using namespace rgn::coordination_detail;
    CbsTrajectoryCapture capture(memory);
    for (std::size_t a = 0; a < agents.size(); ++a) {
        auto& indices = capture.routes.emplace_back();
        for (const auto& route : agents.routes(a))
            indices.emplace_back(route.schedule.points, memory, [] {}, a * 2 + indices.size());
    }
    return capture;
}

inline void pairGeometryAndDiagnostics() {
    using namespace rgn;
    using namespace rgn::coordination_detail;
    using Option = motion_detail::ReservationDepartureOption;
    PairContactInputs inputs;
    for (const bool reverse : {false, true}) {
        auto catalogs = inputs.catalogs();
        if (reverse)
            std::swap(catalogs[0], catalogs[1]);
        const motion_detail::ReservationCandidateView agents(catalogs);
        CbsScratchResource memory;
        const auto capture = pairContactCapture(agents, &memory);
        const CbsPairGeometry geometry{agents, capture, .125, 9, .05F};
        const auto allocations = memory.allocations;
        std::size_t work{}, calls{};
        bool clear{}, cancel{}, failAllocation{};
        const auto expand = [&] {
            ++work;
            if (cancel)
                throw query_detail::QueryFailure(PathStatus::cancelled);
        };
        const Option first{1, 3}, second{0, 2};
        const auto query = [&](ReservationTrajectoryIndex::View a,
                               ReservationTrajectoryIndex::View b,
                               rgn::framework_detail::LinearRadiusSum radius,
                               const auto& charge) {
            charge();
            ++calls;
            if (failAllocation)
                throw std::bad_alloc{};
            const rgn::framework_detail::LinearRadiusSum expected{
                static_cast<double>(agents.routes(0)[1].execution.radius + .05F),
                static_cast<double>(agents.routes(1)[0].execution.radius + .05F)};
            if (a.index != &capture.routes[0][1] || b.index != &capture.routes[1][0]
                || a.index->points().borrowedStorage()
                       != agents.routes(0)[1].schedule.points.borrowedStorage()
                || a.delay != .375 || b.delay != .25 || a.horizon != 9 || b.horizon != 9 || !a.held
                || !b.held || radius.first != expected.first || radius.second != expected.second)
                throw std::runtime_error("CBS pair view/radius/borrow changed");
            // Injected certificates isolate the diagnostics consumer from geometry.
            return clear ? std::optional<double>{} : std::optional<double>{0};
        };
        static_assert(CbsPairContactOracle<decltype(query), decltype(expand)>);
        static_assert(!CbsFirstContactOracle<decltype(query), decltype(expand)>);
        NavigationReservationCbsMetrics metrics;
        NavigationReservationRecovery result;
        result.conflict = {ReservationStatus::conflict, 91, 7};
        const auto test = [&] {
            return testCbsPairContact(
                geometry, 0, first, 1, second, query, expand, metrics, result);
        };
        if (test() != std::optional<double>{0} || calls != 1 || work != 1
            || metrics.conflictWitnesses != 1
            || result.conflict.otherAgent != agents.routes(1).front().execution.identity
            || result.conflict.seconds != 0 || result.status != PathStatus::invalidRequest)
            throw std::runtime_error("CBS zero-time contact lost participant diagnostic");
        clear = true;
        if (test() || calls != 2 || work != 2 || metrics.conflictWitnesses != 1
            || result.conflict.seconds != 0)
            throw std::runtime_error("CBS clear pair changed its diagnostic or charges");
        cancel = true;
        bool cancelled{};
        try {
            static_cast<void>(test());
        } catch (const query_detail::QueryFailure& failure) {
            cancelled = failure.status == PathStatus::cancelled;
        }
        if (!cancelled || calls != 2 || work != 3 || metrics.conflictWitnesses != 1)
            throw std::runtime_error("CBS interrupted pair published a witness");
        cancel = false;
        failAllocation = true;
        bool refused{};
        try {
            static_cast<void>(test());
        } catch (const std::bad_alloc&) {
            refused = true;
        }
        if (!refused || calls != 3 || work != 4 || metrics.conflictWitnesses != 1
            || result.conflict.seconds != 0 || memory.allocations != allocations)
            throw std::runtime_error(
                "CBS failed query changed diagnostics or allocated an adapter");
    }
}

struct PairFirstProbe {
    static constexpr auto contactOrder = rgn::coordination_detail::CbsPairContactOrder::first;
    std::size_t& calls;
    template <class Expand>
    std::optional<double> operator()(rgn::coordination_detail::ReservationTrajectoryIndex::View a,
                                     rgn::coordination_detail::ReservationTrajectoryIndex::View b,
                                     rgn::framework_detail::LinearRadiusSum radius,
                                     const Expand& expand) const {
        ++calls;
        return rgn::coordination_detail::ReservationTrajectoryIndex::conflict(a, b, radius, expand);
    }
};

inline void pairWitnessCertificates() {
    using namespace rgn;
    using namespace rgn::coordination_detail;
    using Index = ReservationTrajectoryIndex;
    for (const float scale : {.001F, 1.F, 1000.F})
        for (const bool reverse : {false, true}) {
            std::array<NavigationTimedPoint, 4> path{NavigationTimedPoint{{-2, -2, 0}, 0},
                                                     {{0, 0, 0}, 1},
                                                     {{-2, 2, 0}, 2},
                                                     {{-2, 2, 0}, 3}};
            std::array<NavigationTimedPoint, 3> stationary{
                NavigationTimedPoint{{0, 0, 0}, 0}, {{0, 0, 0}, 2}, {{0, 0, 0}, 3}};
            for (auto& point : path)
                point.position = {point.position.y * scale + 7 * scale,
                                  -point.position.x * scale - 3 * scale,
                                  2 * scale};
            for (auto& point : stationary)
                point.position = {7 * scale, -3 * scale, 2 * scale};
            CbsScratchResource memory;
            const Index a(path, &memory, [] {}, 0), b(stationary, &memory, [] {}, 1);
            const Index::View first{reverse ? &b : &a, 0, 4, true};
            const Index::View second{reverse ? &a : &b, 0, 4, true};
            ReservationConflictCache cache(&memory, 32, 16384);
            const CbsCachedFirstContact cached(cache);
            const auto expand = [] {};
            static_assert(CbsFirstContactOracle<decltype(cached), decltype(expand)>);
            std::size_t fallbackCalls{};
            const PairFirstProbe fallback{fallbackCalls};
            const CbsPairWitness witness(fallback);
            static_assert(CbsPairContactOracle<decltype(witness), decltype(expand)>);
            static_assert(!CbsFirstContactOracle<decltype(witness), decltype(expand)>);
            const auto allocations = memory.allocations;
            const double radius = .4 * static_cast<double>(scale);
            const auto exact = Index::conflict(first, second, radius, expand);
            const auto hit = witness(first, second, radius, expand);
            if (!exact || hit != exact || fallbackCalls != 1
                || cached(first, second, radius, expand) != exact
                || memory.allocations != allocations)
                throw std::runtime_error(
                    "CBS missed chord failed to use the full first-contact oracle");
            auto distant = stationary;
            for (auto& point : distant)
                point.position.z += 10 * scale;
            const Index separated(distant, &memory, expand, 2);
            std::size_t work{};
            const auto clear =
                witness({&a, 0, 4, true}, {&separated, 0, 4, true}, radius, [&] { ++work; });
            if (clear || fallbackCalls != 1 || work != 1)
                throw std::runtime_error("CBS disjoint witness charged or delegated incorrectly");
        }
}

inline void pairEnrichmentCertificates() {
    using namespace rgn;
    using namespace rgn::coordination_detail;
    using Option = motion_detail::ReservationDepartureOption;
    const PairContactInputs inputs;
    const auto catalogs = inputs.catalogs();
    const motion_detail::ReservationCandidateView agents(catalogs);
    CbsScratchResource memory;
    const auto capture = pairContactCapture(agents, &memory);
    const CbsPairGeometry geometry{agents, capture, 1. / 256, 20, .05F};
    const auto allocations = memory.allocations;
    bool firstBlockCertified{}, secondBlockCertified{};
    for (const std::size_t maximum : {8U, 67U})
        for (const bool reverse : {false, true})
            for (const std::size_t route : {0U, 1U})
                for (std::size_t tick = 0; tick <= maximum; ++tick) {
                    const std::size_t a = reverse ? 1 : 0, b = reverse ? 0 : 1;
                    const Option first{route, reverse ? tick : 0};
                    const Option second{route, reverse ? 0 : tick};
                    const auto hit =
                        ReservationTrajectoryIndex::conflict(geometry.view(a, first),
                                                             geometry.view(b, second),
                                                             geometry.radius(a, first, b, second),
                                                             [] {});
                    if (!hit)
                        continue;
                    std::size_t work{}, cancelAt{};
                    const auto expand = [&] {
                        if (++work == cancelAt)
                            throw query_detail::QueryFailure(PathStatus::cancelled);
                    };
                    const CbsPairContactEnrichment enrich(geometry, maximum, expand);
                    static_assert(
                        ReservationContactEnrichment<decltype(enrich), std::optional<double>>);
                    const auto bit = std::uint64_t{1} << (tick % 64);
                    const auto mask = enrich(a, first, b, second, hit, bit, bit);
                    const auto base = tick - tick % 64;
                    firstBlockCertified |= base == 0 && mask != 0;
                    secondBlockCertified |= base == 64 && mask != 0;
                    for (std::size_t offset = 0; offset < 64; ++offset)
                        if ((mask & (std::uint64_t{1} << offset)) != 0) {
                            const auto candidate = base + offset;
                            if (candidate > maximum || candidate == tick
                                || !ReservationTrajectoryIndex::conflict(
                                    geometry.view(a, {route, reverse ? candidate : 0}),
                                    geometry.view(b, {route, reverse ? 0 : candidate}),
                                    geometry.radius(a, first, b, second),
                                    [] {}))
                                throw std::runtime_error(
                                    "CBS enrichment published an uncertified positive bit");
                        }
                    const auto totalWork = work;
                    for (cancelAt = 1; cancelAt <= totalWork; ++cancelAt) {
                        work = 0;
                        bool cancelled{};
                        try {
                            static_cast<void>(enrich(a, first, b, second, hit, bit, bit));
                        } catch (const query_detail::QueryFailure& failure) {
                            cancelled = failure.status == PathStatus::cancelled;
                        }
                        if (!cancelled || work != cancelAt)
                            throw std::runtime_error(
                                "CBS enrichment missed a charged cancellation");
                    }
                    cancelAt = 0;
                    work = 0;
                    if (enrich(a, first, b, second, hit, ~std::uint64_t{}, bit) != 0 || work != 0)
                        throw std::runtime_error("CBS fully known block did additional work");
                }
    if (!firstBlockCertified || !secondBlockCertified)
        throw std::runtime_error("CBS enrichment did not certify both relative-cache blocks");
    if (memory.allocations != allocations)
        throw std::runtime_error("CBS pair enrichment allocated outside its borrowed kernel");
}
} // namespace cbs_test

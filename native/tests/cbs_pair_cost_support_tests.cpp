#include "cbs_pair_cost_support_tests.h"

#include <rgn/framework/math/exact_dyadic_sum.h>
#include <rgn/framework/memory/budget_memory_resource.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/control/cbs/arrival_objective.h>
#include <rgn/motion/control/cbs/complete_pair_cost_support.h>
#include <rgn/motion/control/cbs/disjoint_pair_support_compatibility.h>
#include <rgn/motion/control/cbs/earliest_departure.h>
#include <rgn/motion/control/cbs/pair_cost_support_contract.h>
#include <rgn/motion/control/navigation_reservation_catalog.h>
#include <rgn/motion/control/navigation_reservation_recovery.h>
#include <rgn/motion/control/reservation_candidate_view.h>
#include <rgn/motion/control/reservation_cbs_occupancy.h>
#include <rgn/motion/control/reservation_cbs_search.h>
#include <rgn/motion/control/reservation_departure_options.h>
#include <rgn/motion/control/reservation_pair_estimate_contract.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <memory_resource>
#include <new>
#include <optional>
#include <span>
#include <stdexcept>
#include <type_traits>
#include <vector>

#include "cbs_departure_fixture.h"
#include "cbs_scratch_resource.h"
namespace {
using namespace rgn;
using namespace rgn::coordination_detail;
using Option = motion_detail::ReservationDepartureOption;
using Proof = framework_detail::ExactDyadicSumCertificate;
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
struct SupportInputs {
    std::array<std::array<NavigationPreparedReservation, 3>, 2> storage;
    std::array<NavigationPreparedReservationCatalog, 2> catalogs{{{storage[0]}, {storage[1]}}};
    NavigationReservationRecoverySettings recovery;
    double quantum;
    std::size_t maximum;
    unsigned variant;
    SupportInputs(unsigned value, double q) : quantum(q), maximum(value % 6), variant(value) {
        recovery = recovery.delay((value & 1U) != 0).brake((value & 2U) != 0);
        for (std::size_t a = 0; a < 2; ++a)
            for (std::size_t r = 0; r < 3; ++r) {
                auto& candidate = storage[a][r];
                candidate.canWait = (value & 4U) != 0;
                candidate.observed.velocity = {(value & 8U) != 0 && r == a ? 1.F : 0.F, 0, 0};
                candidate.observed.acceleration = {0, (value & 16U) != 0 && r == 2 ? 1.F : 0.F, 0};
                const double arrival = static_cast<double>(1 + (r + a) % 3) * q;
                candidate.schedule.points = {{{}, 0}, {{}, arrival}, {{}, 16 * q}};
            }
    }
    bool accept(std::size_t actor, Option option) const {
        return (option.tick + option.route + actor + variant) % 5 != 0;
    }
    bool conflict(Option a, Option b) const {
        return (a.tick + 2 * b.tick + a.route + b.route + variant) % 4 == 0;
    }
    auto expected(CbsRoutePairQuery query, double target) const {
        std::vector<CbsPairCostOption> result;
        for (std::size_t r = 0; r < 3; ++r)
            for (std::size_t s = 0; s < 3; ++s)
                for (std::size_t x = query.firstTick; x <= maximum; ++x)
                    for (std::size_t y = query.secondTick; y <= maximum; ++y) {
                        const Option first{r, x}, second{s, y};
                        if (eligible(0, first, query.firstRoutes)
                            && eligible(1, second, query.secondRoutes)
                            && (static_cast<double>(2 + r % 3 + (s + 1) % 3 + x + y) * quantum)
                                   == target
                            && !conflict(first, second))
                            result.push_back({first, second});
                    }
        std::sort(result.begin(), result.end());
        return result;
    }
    bool eligible(std::size_t actor, Option option, std::uint64_t mask) const {
        const auto& candidate = storage[actor][option.route];
        const bool wait = recovery.delayDeparture && !recovery.braking && candidate.canWait
                          && candidate.observed.velocity == Vec3{}
                          && candidate.observed.acceleration == Vec3{};
        return (mask & (std::uint64_t{1} << option.route)) != 0 && (wait || option.tick == 0)
               && accept(actor, option);
    }
};
template <class Earliest, class Cost, class Expand>
auto supportContext(const Earliest& earliest,
                    const Cost& cost,
                    const Expand& expand,
                    const SupportInputs& input,
                    std::size_t& admitted,
                    std::pmr::memory_resource* memory) {
    const auto conflict = [&input](std::size_t, Option a, std::size_t, Option b) {
        return input.conflict(a, b);
    };
    return CbsSearchContext{std::size_t{2},
                            std::size_t{100},
                            admitted,
                            memory,
                            earliest,
                            conflict,
                            cost,
                            expand,
                            [](std::span<const Option>) {}};
}
template <class Context>
void compareSupport(Context& context,
                    const SupportInputs& input,
                    CbsRoutePairQuery query,
                    double cost,
                    Proof proof) {
    static_assert(CbsPairCostSupportStrategy<CbsCompletePairCostSupport<>, Context>);
    const auto actual = CbsCompletePairCostSupport<>{}(context, query, cost, proof);
    require(actual.has_value(), "admitted pair support became unknown");
    std::vector<CbsPairCostOption> options(actual->options.begin(), actual->options.end());
    std::sort(options.begin(), options.end());
    require(options == input.expected(query, cost), "native support differs from exhaustive pairs");
    require(actual->query.firstRoutes == query.firstRoutes
                && actual->query.secondTick == query.secondTick && actual->cost == cost
                && actual->options.get_allocator().resource() == context.memory,
            "support identity or PMR owner changed");
}
void finiteSupports() {
    std::size_t checked = 0;
    for (unsigned variant = 0; variant < 64; ++variant)
        for (double quantum : {.125, 2.}) {
            SupportInputs input(variant, quantum);
            const motion_detail::ReservationCandidateView agents(input.catalogs);
            std::size_t work = 0, admitted = 0;
            const auto expand = [&] { ++work; };
            const auto accept =
                [&](std::size_t a, Option option, std::span<const CbsFixedOccupancy> fixed) {
                    require(fixed.empty(), "pair support accidentally fixed another participant");
                    return input.accept(a, option);
                };
            const CbsEarliestDeparture native(
                agents, input.recovery, input.maximum, quantum, accept, expand);
            const cbs_test::ExhaustiveDeparture independent{
                agents, input.recovery, input.maximum, quantum, accept};
            const CbsArrivalCost cost(agents, quantum, 0);
            auto context = supportContext(
                native, cost, expand, input, admitted, std::pmr::get_default_resource());
            auto alternate =
                supportContext(independent, cost, expand, input, admitted, context.memory);
            const auto proof = Proof::admit(2, input.maximum, quantum, 32, -3);
            require(proof.has_value(), "finite whole objective proof missing");
            const CbsRoutePairQuery query{0, 1, 1 + variant % 7, 1 + (variant / 7) % 7, 0, 0};
            const CbsRoutePairQuery raised{0, 1, 2, 4, variant % 3, (variant / 3) % 3};
            for (std::size_t target = 0; target < 18; ++target) {
                compareSupport(
                    context, input, query, static_cast<double>(target) * quantum, *proof);
                compareSupport(
                    alternate, input, query, static_cast<double>(target) * quantum, *proof);
                compareSupport(
                    context, input, raised, static_cast<double>(target) * quantum, *proof);
                ++checked;
            }
            require(work > 0 && admitted == 0, "support bypassed work or admitted search nodes");
        }
    std::cout << "Pair cost support finite cases=" << checked << " oracles=2 minima=2\n";
}
void compatibilityMatrices() {
    std::size_t admitted = 0;
    const auto earliest = [](std::size_t,
                             std::optional<Option>,
                             std::span<const CbsFixedOccupancy>,
                             std::optional<Option>,
                             std::optional<std::size_t> = std::nullopt) -> std::optional<Option> {
        return std::nullopt;
    };
    for (unsigned pattern = 0; pattern < 65536; ++pattern) {
        std::size_t work = 0;
        const auto conflict = [pattern](std::size_t a, Option x, std::size_t b, Option y) {
            const auto bit = 4 * (2 * a + b - 2) + 2 * x.tick + y.tick;
            return (pattern & (1U << bit)) != 0;
        };
        auto context = CbsSearchContext{std::size_t{4},
                                        std::size_t{100},
                                        admitted,
                                        std::pmr::get_default_resource(),
                                        earliest,
                                        conflict,
                                        [](std::size_t, Option) { return 0.; },
                                        [&] { ++work; },
                                        [](std::span<const Option>) {}};
        static_assert(CbsPairSupportCompatibilityStrategy<CbsDisjointPairSupportCompatibility,
                                                          decltype(context)>);
        CbsPairCostSupport first({0, 1, 1, 1, 0, 0}, 0, context.memory),
            second({2, 3, 1, 1, 0, 0}, 0, context.memory);
        for (std::size_t t = 0; t < 2; ++t) {
            first.options.push_back({Option{0, t}, Option{0, t}});
            second.options.push_back({Option{0, t}, Option{0, t}});
        }
        bool expected = false;
        for (unsigned x = 0; x < 2; ++x)
            for (unsigned y = 0; y < 2; ++y) {
                const unsigned bits = (1U << (2 * x + y)) | (1U << (4 + 2 * x + y))
                                      | (1U << (8 + 2 * x + y)) | (1U << (12 + 2 * x + y));
                expected = expected || (pattern & bits) == 0;
            }
        const auto result = CbsDisjointPairSupportCompatibility{}(context, first, second);
        require(result && *result == expected && work > 0,
                "lost cross contact or incomplete compatibility");
        second.query.a = first.query.b;
        require(!CbsDisjointPairSupportCompatibility{}(context, first, second),
                "overlapping pairs treated as disjoint");
    }
    std::cout << "Disjoint pair support matrices=65536\n";
}
void supportRefusals() {
    SupportInputs input(5, .125);
    const motion_detail::ReservationCandidateView agents(input.catalogs);
    const auto accept = [&](std::size_t a, Option x, std::span<const CbsFixedOccupancy>) {
        return input.accept(a, x);
    };
    const auto proof = Proof::admit(2, 5, .125, 32, -3);
    std::size_t admitted = 0, work = 0, cap = std::numeric_limits<std::size_t>::max();
    const auto expand = [&] {
        if (work == cap)
            throw std::runtime_error("injected work refusal");
        ++work;
    };
    const CbsEarliestDeparture earliest(
        agents, input.recovery, input.maximum, input.quantum, accept, expand);
    const CbsArrivalCost cost(agents, input.quantum, 0);
    auto context =
        supportContext(earliest, cost, expand, input, admitted, std::pmr::get_default_resource());
    const CbsRoutePairQuery query{0, 1, 7, 7, 0, 0};
    const auto full = CbsCompletePairCostSupport<>{}(context, query, 1.125, proof);
    require(full && !full->options.empty(), "refusal test has no support");
    const auto total = work;
    cbs_test::CbsScratchResource scratch;
    context.memory = &scratch;
    for (cap = 0; cap < total; ++cap) {
        work = 0;
        bool rejected = false;
        try {
            static_cast<void>(CbsCompletePairCostSupport<>{}(context, query, 1.125, proof));
        } catch (const std::runtime_error&) {
            rejected = true;
        }
        require(rejected && work == cap && scratch.liveBytes == 0,
                "partial support escaped or leaked on interruption");
    }
    cap = std::numeric_limits<std::size_t>::max();
    require(!CbsCompletePairCostSupport<>{}(context, query, 1.125, std::nullopt),
            "missing whole proof admitted");
    require(!CbsCompletePairCostSupport<>{}(context, query, 1.13, proof),
            "off-lattice cost admitted");
    require(!CbsCompletePairCostSupport<>{}(context, {0, 1, 7, 7, 1, 0}, 1.125, proof),
            "ambiguous tick minimum admitted");
    require(!CbsCompletePairCostSupport<>{}(context, {0, 0, 7, 7, 0, 0}, 1.125, proof),
            "same actor support admitted");
    const auto empty = CbsCompletePairCostSupport<>{}(context, query, 0, proof);
    require(empty && empty->options.empty(),
            "unrealizable relaxed floor became unsupported or feasible");
    std::size_t allocations = 0;
    scratch.allocations = 0;
    {
        const auto completed = CbsCompletePairCostSupport<>{}(context, query, 1.125, proof);
        require(completed && scratch.liveBytes > 0,
                "support ownership is not retained until destruction");
        allocations = scratch.allocations;
    }
    require(scratch.liveBytes == 0, "complete support scratch leaked");
    for (scratch.failAt = 1; scratch.failAt <= allocations; ++scratch.failAt) {
        scratch.allocations = 0;
        bool failed = false;
        try {
            static_cast<void>(CbsCompletePairCostSupport<>{}(context, query, 1.125, proof));
        } catch (const std::bad_alloc&) {
            failed = true;
        }
        require(failed && scratch.allocations == scratch.failAt && scratch.liveBytes == 0,
                "allocation refusal published partial support or leaked storage");
    }
    RetainedMemoryBudget budget(0);
    foundation_detail::BudgetMemoryResource memory(budget);
    context.memory = &memory;
    bool rejected = false;
    try {
        static_cast<void>(CbsCompletePairCostSupport<>{}(context, query, 1.125, proof));
    } catch (const std::bad_alloc&) {
        rejected = true;
    }
    require(rejected && budget.used() == 0,
            "zero byte budget admitted support or leaked allocation");
    std::cout << "Pair support interruption points=" << total << " allocations=" << allocations
              << " unsupported=4 empty=1 bytes=1\n";
}
} // namespace
void verifyCbsPairCostSupport() {
    static_assert(!std::is_copy_constructible_v<CbsPairCostSupport>);
    finiteSupports();
    compatibilityMatrices();
    supportRefusals();
}

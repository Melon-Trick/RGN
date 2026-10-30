#include <rgn/motion/control/cbs/pairs/contact_contract.h>
#include <rgn/motion/control/cbs/pairs/pair_witness.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/continuous_reservation_collision.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/coordination/reservation_trajectory_index.h>
#include <rgn/planning/coordination/witness_hints/global_chord.h>
#include <rgn/planning/coordination/witness_hints/partitioned_chords.h>

#include <algorithm>
#include <cstddef>
#include <exception>
#include <iostream>
#include <memory_resource>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

#include "cbs_scratch_resource.h"
using namespace rgn;
using namespace rgn::coordination_detail;
namespace {
using Index = ReservationTrajectoryIndex;
using Points = std::vector<NavigationTimedPoint>;
Points route(unsigned seed, float scale, bool rotated, double clock) {
    Points result;
    for (unsigned i = 0; i < 5; ++i) {
        const auto x = float(int((seed * 11 + i * 7) % 17) - 8) * scale;
        const auto y = float(int((seed * 3 + i * 13) % 19) - 9) * scale;
        const auto z = float(int((seed * 7 + i * 5) % 11) - 5) * scale;
        result.push_back({rotated ? Vec3{y, -x, z} : Vec3{x, y, z},
                          clock + double(i) * (1. + double(seed % 3) / 4.)});
    }
    result.push_back({result.back().position, clock + 16.});
    return result;
}
bool oracle(const Points& a, const Points& b, Index::View av, Index::View bv, double radius) {
    const auto segments = [](const Points& points, Index::View view) {
        std::vector<std::pair<NavigationTimedPoint, NavigationTimedPoint>> result;
        auto first = points.front(), shifted = first;
        shifted.seconds += view.delay;
        if (view.delay > 0)
            result.emplace_back(first, shifted);
        for (std::size_t i = 1; i < points.size(); ++i) {
            auto af = points[i - 1], al = points[i];
            af.seconds += view.delay;
            al.seconds =
                view.held && i + 1 == points.size() ? view.horizon : al.seconds + view.delay;
            result.emplace_back(af, al);
        }
        return result;
    };
    for (const auto& [af, al] : segments(a, av))
        for (const auto& [bf, bl] : segments(b, bv))
            if (firstConflict(af, al, bf, bl, radius))
                return true;
    return false;
}
struct Stop {};
Points bent(bool first, float scale, bool rotate, double clock) {
    Points result;
    for (unsigned i = 0; i <= 4; ++i) {
        const float coordinate = float(i) * 2 - 4;
        const float x = first ? std::min(coordinate, 0.F) : std::max(coordinate, 0.F);
        const float y = first ? std::max(coordinate, 0.F) : std::min(coordinate, 0.F);
        result.push_back(
            {rotate ? Vec3{y * scale, -x * scale, scale} : Vec3{x * scale, y * scale, scale},
             clock + double(i)});
    }
    result.push_back({result.back().position, clock + 16});
    return result;
}
template <class Policy>
bool check(Index::View a,
           Index::View b,
           double radius,
           std::size_t& work,
           std::size_t& fallbacks,
           std::size_t limit) {
    const auto expand = [&] {
        if (work == limit)
            throw Stop{};
        ++work;
    };
    const auto fallback = [&](auto first,
                              auto second,
                              rgn::framework_detail::LinearRadiusSum clearance,
                              const auto& charge) {
        ++fallbacks;
        return Index::conflict(first, second, clearance, charge);
    };
    return Index::witness(a, b, radius, expand, fallback, Policy{}).has_value();
}
struct Measurements {
    std::size_t models{}, workGlobal{}, workPartitioned{}, fallbackGlobal{}, fallbackPartitioned{},
        prefixes{}, localHints{}, falseChords{}, ownedPolicies{};
};
struct OwnedHint {
    bool propose;
    explicit OwnedHint(bool enabled) : propose(enabled) {}
    OwnedHint(const OwnedHint&) = delete;
    OwnedHint(OwnedHint&&) = default;
    OwnedHint& operator=(const OwnedHint&) = delete;
    OwnedHint& operator=(OwnedHint&&) = default;
    ~OwnedHint() = default;
    template <class View, class Expand, class Visitor>
    std::optional<double>
    operator()(View, View, double, const Expand&, const Visitor& certify) const {
        return propose ? certify(2.) : std::nullopt;
    }
};
struct FirstFallback {
    static constexpr auto contactOrder = CbsPairContactOrder::first;
    mutable std::size_t calls{};
    template <class Expand>
    std::optional<double> operator()(Index::View a,
                                     Index::View b,
                                     rgn::framework_detail::LinearRadiusSum radius,
                                     const Expand& expand) const {
        ++calls;
        return Index::conflict(a, b, radius, expand);
    }
};
void ownedPolicyContracts(Measurements& measured) {
    const auto a = bent(true, 1, false, 0), b = bent(false, 1, false, 0);
    const Index first(
        a, std::pmr::get_default_resource(), [] {}, 0),
        second(b, std::pmr::get_default_resource(), [] {}, 1);
    const Index::View av{&first, 0, 40, true}, bv{&second, 0, 40, true};
    if (!oracle(a, b, av, bv, .5))
        throw std::runtime_error("owned policy fixture has no independent contact");
    for (bool enabled : {false, true}) {
        const FirstFallback fallback;
        const CbsPairWitness witness(fallback, OwnedHint(enabled));
        std::size_t work{};
        const auto expand = [&] { ++work; };
        static_assert(CbsPairContactOracle<decltype(witness), decltype(expand)>);
        static_assert(!CbsFirstContactOracle<decltype(witness), decltype(expand)>);
        if (!witness(av, bv, .5, expand) || fallback.calls != (enabled ? 0U : 1U) || !work)
            throw std::runtime_error("move-only owned hint lost its value or complete fallback");
        ++measured.ownedPolicies;
    }
}
void falseChordRegression(Measurements& measured) {
    const Points a{
        {{-4, 0, 0}, 0}, {{-4, 4, 0}, 1}, {{4, 4, 0}, 2}, {{4, 0, 0}, 4}, {{4, 0, 0}, 16}};
    const Points b{
        {{0, -4, 0}, 0}, {{0, -2, 0}, 1}, {{0, 0, 0}, 2}, {{0, 4, 0}, 4}, {{0, 4, 0}, 16}};
    const Index first(
        a, std::pmr::get_default_resource(), [] {}, 0),
        second(b, std::pmr::get_default_resource(), [] {}, 1);
    const Index::View av{&first, 0, 40, true}, bv{&second, 0, 40, true};
    std::size_t work{}, fallbacks{};
    if (oracle(a, b, av, bv, .5)
        || check<ReservationGlobalChordWitnessHints>(av, bv, .5, work, fallbacks, ~std::size_t{})
        || check<ReservationPartitionedChordWitnessHints>(
            av, bv, .5, work, fallbacks, ~std::size_t{}))
        throw std::runtime_error("a false chord hint escaped real-leaf certification");
    ++measured.falseChords;
}
void oneCurvedRegression(
    Measurements& measured, float scale, bool rotate, double clock, bool swapped) {
    const auto a = bent(!swapped, scale, rotate, clock), b = bent(swapped, scale, rotate, clock);
    const Index first(
        a, std::pmr::get_default_resource(), [] {}, 0),
        second(b, std::pmr::get_default_resource(), [] {}, 1);
    const Index::View av{&first, 0, clock + 40, true}, bv{&second, 0, clock + 40, true};
    std::size_t before{}, after{}, callsBefore{}, callsAfter{};
    if (!oracle(a, b, av, bv, double(scale) / 2)
        || !check<ReservationGlobalChordWitnessHints>(
            av, bv, double(scale) / 2, before, callsBefore, ~std::size_t{})
        || !check<ReservationPartitionedChordWitnessHints>(
            av, bv, double(scale) / 2, after, callsAfter, ~std::size_t{})
        || callsBefore != 1 || callsAfter != 0)
        throw std::runtime_error("local chord failed its independent curved-route regression");
    ++measured.localHints;
}
void curvedRegressions(Measurements& measured) {
    for (float scale : {.001F, 1.F, 10000.F})
        for (bool rotate : {false, true})
            for (double clock : {0., 17.})
                for (bool swapped : {false, true}) {
                    oneCurvedRegression(measured, scale, rotate, clock, swapped);
                }
}
void oneModel(Measurements& measured,
              unsigned seed,
              float scale,
              bool rotate,
              double clock,
              bool held,
              double quantum) {
    const auto a = route(seed, scale, rotate, clock), b = route(seed + 31, scale, rotate, clock);
    const Index first(
        a, std::pmr::get_default_resource(), [] {}, 0),
        second(b, std::pmr::get_default_resource(), [] {}, 1);
    const Index::View av{&first, double(seed % 7) * quantum, clock + 40., held},
        bv{&second, double((seed * 3) % 7) * quantum, clock + 40., held};
    const double radius = double(scale) * (.25 + double(seed % 3));
    const bool expected = oracle(a, b, av, bv, radius);
    if (check<ReservationGlobalChordWitnessHints>(
            av, bv, radius, measured.workGlobal, measured.fallbackGlobal, ~std::size_t{})
            != expected
        || check<ReservationPartitionedChordWitnessHints>(av,
                                                          bv,
                                                          radius,
                                                          measured.workPartitioned,
                                                          measured.fallbackPartitioned,
                                                          ~std::size_t{})
               != expected)
        throw std::runtime_error("hint changed complete trajectory collision existence");
    ++measured.models;
}
void temporalModels(Measurements& measured, unsigned seed, float scale, bool rotate) {
    for (double clock : {0., 17.})
        for (bool held : {false, true})
            for (double quantum : {1. / 64., .5, 2.})
                oneModel(measured, seed, scale, rotate, clock, held, quantum);
}
void variedModels(Measurements& measured) {
    for (unsigned seed = 0; seed < 128; ++seed)
        for (float scale : {.001F, 1.F, 10000.F})
            for (bool rotate : {false, true})
                temporalModels(measured, seed, scale, rotate);
}
void cancellation(Measurements& measured, Index::View av, Index::View bv, double radius) {
    std::size_t total{}, fallbacks{};
    check<ReservationPartitionedChordWitnessHints>(
        av, bv, radius, total, fallbacks, ~std::size_t{});
    for (std::size_t limit = 0; limit < total; ++limit) {
        std::size_t work{}, count{};
        bool stopped{};
        try {
            check<ReservationPartitionedChordWitnessHints>(av, bv, radius, work, count, limit);
        } catch (const Stop&) {
            stopped = true;
        }
        if (!stopped || work != limit)
            throw std::runtime_error("hint bypassed work/cancellation");
        ++measured.prefixes;
    }
}
void resourceContracts(Measurements& measured) {
    cbs_test::CbsScratchResource memory;
    for (bool curved : {false, true}) {
        const auto a = curved ? bent(true, 1, false, 0) : route(4, 1, false, 0);
        const auto b = curved ? bent(false, 1, false, 0) : route(35, 1, false, 0);
        {
            const Index first(a, &memory, [] {}, 0), second(b, &memory, [] {}, 1);
            const Index::View av{&first, curved ? 0. : .5, 40, true}, bv{&second, 0, 40, true};
            const auto allocations = memory.allocations, live = memory.liveBytes;
            memory.failAt = allocations + 1;
            cancellation(measured, av, bv, .5);
            if (memory.allocations != allocations || memory.liveBytes != live)
                throw std::runtime_error("hint allocated query scratch");
        }
        memory.failAt = 0;
        if (memory.liveBytes)
            throw std::runtime_error("hint indices leaked scratch");
    }
}
} // namespace
int main() {
    try {
        Measurements measured;
        falseChordRegression(measured);
        curvedRegressions(measured);
        variedModels(measured);
        resourceContracts(measured);
        ownedPolicyContracts(measured);
        std::cout
            << "models=" << measured.models << " global_work=" << measured.workGlobal
            << " partitioned_work=" << measured.workPartitioned
            << " global_fallbacks=" << measured.fallbackGlobal
            << " partitioned_fallbacks=" << measured.fallbackPartitioned
            << " cancelled_prefixes=" << measured.prefixes
            << " local_hint_regressions=" << measured.localHints
            << " false_chord_regressions=" << measured.falseChords
            << " owned_policy_contracts=" << measured.ownedPolicies
            << " independently_enumerated_segments=passed query_allocations=0 release=passed\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

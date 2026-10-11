#include <rgn/motion/control/cbs/relative_conflicts/boolean_storage.h>
#include <rgn/motion/control/reservation/departure/options.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/coordination/contact_bands/fixed_probe.h>
#include <rgn/planning/coordination/contact_bands/positive_scan.h>
#include <rgn/planning/coordination/reservation_contact_band.h>
#include <rgn/planning/coordination/reservation_trajectory_index.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <memory_resource>
#include <stdexcept>
#include <utility>
#include <vector>

#include "cbs_timestamp_lookup_fixture.h"
#include "cbs_entry_prediction_fixture.h"
#include "cbs_contact_probe_limits_fixture.h"
#include "cbs_distinct_contact_fixture.h"
#include "cbs_following_contact_fixture.h"

using namespace rgn;
using namespace rgn::coordination_detail;
namespace {
using Points = std::vector<NavigationTimedPoint>;
using Option = motion_detail::ReservationDepartureOption;
using Index = ReservationTrajectoryIndex;
constexpr double quantum = 1. / 64.;
constexpr std::size_t maximum = 128;

std::pair<Option, Option> shiftedDepartures(std::size_t tick, std::size_t common, bool negative) {
    return {{0, common + (negative ? 0 : tick)}, {0, common + (negative ? tick : 0)}};
}
template <class Cache, class View, class Oracle, class Enrich>
void verifyDeparturePair(Cache& cache, const View& view, const Oracle& oracle,
                         const Enrich& enrich, double radius, Option p, Option q) {
    const bool expected=Index::conflict(view(0,p),view(1,q),radius,[]{}).has_value();
    for(bool swapped:{false,true}) {
        const bool actual=swapped?cache.conflict(1,q,0,p,oracle,[]{},enrich)
                                 :cache.conflict(0,p,1,q,oracle,[]{},enrich);
        if(actual!=expected)
            throw std::runtime_error("contact band changed continuous collision existence");
    }
}
template <class Cache, class View, class Oracle, class Enrich>
std::size_t verifyDepartureWindow(Cache& cache, const View& view, const Oracle& oracle,
                                  const Enrich& enrich, double radius, std::size_t common, bool negative) {
    for(std::size_t i=0;i<=maximum;++i) {
        // Permutation visits block boundaries without sorted-request assumptions.
        const auto [p,q]=shiftedDepartures((i*67)%(maximum+1),common,negative);
        verifyDeparturePair(cache,view,oracle,enrich,radius,p,q);
    }
    return 2*(maximum+1);
}
template <class Band = ReservationContactBand>
std::pair<std::size_t, std::size_t> compare(
    const Points& a, const Points& b, double radius, std::size_t capacity, bool anticipate = true) {
    auto* memory = std::pmr::get_default_resource();
    const std::array indices{Index(a, memory, [] {}, 0), Index(b, memory, [] {}, 1)};
    ReservationRelativeConflictStorage<> cache(capacity, std::size_t{4} * 1024 * 1024, memory);
    const auto view = [&](std::size_t agent, Option option) {
        return Index::View{&indices[agent], static_cast<double>(option.tick) * quantum, 32, true};
    };
    std::size_t queries{}, oracleCalls{}, certified{};
    const auto oracle = [&](std::size_t x, Option p, std::size_t y, Option q) {
        ++oracleCalls;
        return Index::witness(view(x, p), view(y, q), radius, [] {});
    };
    const auto enrich = [&](std::size_t x,
                            Option p,
                            std::size_t y,
                            Option q,
                            const auto& hit,
                            std::uint64_t known,
                            std::uint64_t hits) {
        if (!anticipate)
            return std::uint64_t{};
        const auto moving = q.tick ? view(y, q) : view(x, p);
        const auto fixed = q.tick ? view(x, p) : view(y, q);
        const auto mask = Band::certify(moving,
                                                          fixed,
                                                          radius,
                                                          *hit,
                                                          quantum,
                                                          std::max(p.tick, q.tick),
                                                          maximum,
                                                          known,
                                                          hits,
                                                          [] {});
        certified += static_cast<std::size_t>(std::popcount(mask));
        return mask;
    };
    for (const std::size_t common : {0U, 137U})
        for (bool negative : {false, true})
            queries += verifyDepartureWindow(cache, view, oracle, enrich, radius, common, negative);
    std::cout << "queries=" << queries << " oracle=" << oracleCalls << " certified=" << certified
              << '\n';
    return {oracleCalls, certified};
}
template <class Band = ReservationContactBand>
void varied() {
    std::uint32_t seed = 199;
    const auto sample = [&] {
        seed = seed * 1664525U + 1013904223U;
        return static_cast<float>((seed >> 16U) % 65U) * .125F - 4.F;
    };
    for (float scale : {.001F, 1.F, 10000.F})
        for (std::size_t trial = 0; trial < 24; ++trial) {
            Points a{{{-8 * scale, 0, 0}, 0}}, b{{{8 * scale, 0, 0}, 0}};
            for (std::size_t i = 1; i < 12; ++i) {
                const auto point = [&] {
                    return Vec3{sample() * scale, sample() * scale, sample() * scale};
                };
                a.push_back({point(), static_cast<double>(i) * .125});
                b.push_back({point(), static_cast<double>(i) * .125});
            }
            a.back().position = a[a.size() - 2].position;
            b.back().position = b[b.size() - 2].position;
            compare<Band>(a, b, .75 * static_cast<double>(scale), trial % 2 ? 1 : 4096);
            compare<Band>(a, b, .75 * static_cast<double>(scale), trial % 2 ? 1 : 4096, false);
        }
}
void reduction() {
    Points a, b;
    for (std::size_t i = 0; i <= 512; ++i) {
        const auto value = -4.F + static_cast<float>(i) / 64.F;
        const auto time = static_cast<double>(i) / 64.;
        a.push_back({{value, 0, 0}, time});
        b.push_back({{0, value, 0}, time});
    }
    a.push_back({a.back().position, 9});
    b.push_back({b.back().position, 9});
    const auto [calls, certified] = compare(a, b, 1., 4096);
    if (certified < 32 || calls >= 200)
        throw std::runtime_error(
            "adjacent certified departures repeated complete trajectory searches");
    compare(a, b, 1., 0);
    const auto [ordinaryCalls, empty] = compare(a, b, 1., 4096, false);
    if (empty || ordinaryCalls <= calls)
        throw std::runtime_error("optional empty enrichment must retain the full exact oracle");
}
// Independent bit-graph reachability: only known positive ticks connect the
// admitted witness to an unknown tick. Known clear ticks stop the component.
bool reachableProbe(std::uint64_t known, std::uint64_t hits, std::size_t origin) {
    std::uint64_t frontier = std::uint64_t{1} << origin, visited{};
    while (frontier) {
        visited |= frontier;
        const auto neighbors = ((frontier << 1) | (frontier >> 1)) & 255U & ~visited;
        if (neighbors & ~known)
            return true;
        frontier = neighbors & hits;
    }
    return false;
}
struct ProbeAdmission {};
std::pair<std::uint64_t, std::uint64_t> probeMask(std::size_t origin, unsigned encoded) {
    std::uint64_t known=std::uint64_t{1}<<origin,hits=known;
    for(std::size_t tick=0;tick<8;++tick) {
        if(tick==origin) continue;
        const auto value=encoded%3;encoded/=3;
        const auto bit=std::uint64_t{1}<<tick;
        if(value!=0)known|=bit;
        if(value==1)hits|=bit;
    }
    return {known,hits};
}
template <class Band>
bool probeAdmission(const std::array<Index,2>& indices,float scale,std::size_t origin,
                     std::uint64_t known,std::uint64_t hits) {
    try {
        const auto result=Band::certify(
            {&indices[0],static_cast<double>(origin)*quantum,8,false},
            {&indices[1],0,8,false},static_cast<double>(scale),4,quantum,origin,7,known,hits,
            []{throw ProbeAdmission{};});
        if(result)throw std::runtime_error("blocked component published an unqueried bit");
    } catch(const ProbeAdmission&) {return true;}
    return false;
}
template <class Band>
std::pair<std::size_t,std::size_t> probeStates(const std::array<Index,2>& indices,float scale) {
    std::size_t checked{},blocked{};
    for(const std::size_t origin:{0U,3U,7U})
        for(unsigned state=0;state<2187;++state) {
            const auto [known,hits]=probeMask(origin,state);
            const bool admitted=probeAdmission<Band>(indices,scale,origin,known,hits);
            if(admitted!=reachableProbe(known,hits,origin))
                throw std::runtime_error("cached component started unnecessary geometry");
            blocked+=!admitted;++checked;
        }
    return {checked,blocked};
}
template <class Band = ReservationContactBand>
void cachedProbeAdmission() {
    auto* memory=std::pmr::get_default_resource();
    std::size_t checked{},blocked{};
    for(float scale:{.001F,1.F,10000.F}) {
        const Points a{{{-4*scale,0,0},0},{{4*scale,0,0},8}};
        const Points b{{{0,-4*scale,0},0},{{0,4*scale,0},8}};
        const std::array indices{Index(a,memory,[]{},0),Index(b,memory,[]{},1)};
        const auto [cases,stopped]=probeStates<Band>(indices,scale);
        checked+=cases;blocked+=stopped;
    }
    std::cout<<"cached_probe_states="<<checked<<" blocked="<<blocked
             <<" reachability=passed admission=passed\n";
}
} // namespace
int main() {
    try {
        cbs_test::entry_prediction::verify();
        cbs_test::timestamp_lookup::verify();
        cbs_following_contact_fixture::run();
        cbs_contact_probe_limits_fixture::run();
        cbs_distinct_contact_fixture::run();
        cachedProbeAdmission();
        varied();
        using FixedBand = ReservationPositiveContactBand<ReservationFixedContactProbeFactory>;
        cachedProbeAdmission<FixedBand>();
        varied<FixedBand>();
        reduction();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

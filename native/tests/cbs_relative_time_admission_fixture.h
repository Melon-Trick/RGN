#pragma once
#include <rgn/motion/control/cbs/arrival_objective.h>
#include <rgn/motion/control/cbs/lattice_relative_time_admission.h>
#include <rgn/motion/control/cbs/pairs/pair_matching.h>
#include <rgn/motion/control/navigation_reservation_catalog.h>
#include <rgn/motion/control/navigation_reservation_recovery.h>
#include <rgn/motion/control/cbs/pair_matching/integral_clique_disjoint.h>
#include <rgn/motion/control/reservation/candidate_view.h>
#include <rgn/motion/control/cbs/domains/time_admission_contract.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_failure.h>

#include <cmath>
#include <cstddef>
#include <iostream>
#include <stdexcept>
#include <type_traits>
#include <vector>

namespace cbs_test::relative_time_admission {
using namespace rgn;
using namespace rgn::coordination_detail;
struct ForwardedAdmission {
    template <class Expand>
    auto operator()(CbsRelativeTimeQuery query, const Expand& expand) const {
        return CbsLatticeRelativeTimeAdmission{}(query, expand);
    }
};
struct Outcome {
    bool admitted{}, exact{};
    std::size_t work{};
    PathStatus status{PathStatus::success};
    bool operator==(const Outcome&) const = default;
};
template <class Strategy>
Outcome
run(const Strategy& strategy, CbsRelativeTimeQuery query, std::size_t limit, PathStatus refusal) {
    Outcome out;
    const auto expand = [&] {
        if (++out.work > limit)
            throw query_detail::QueryFailure(refusal);
    };
    static_assert(CbsRelativeTimeAdmission<Strategy, decltype(expand)>);
    try {
        const auto admitted = strategy(query, expand);
        out.admitted = admitted.has_value();
        out.exact = admitted && admitted->exactObjective.has_value();
    } catch (const query_detail::QueryFailure& error) {
        out.status = error.status;
    }
    return out;
}
inline std::vector<NavigationPreparedReservation>
routes(std::size_t count, double quantum, double clock, std::size_t mode) {
    std::vector<NavigationPreparedReservation> result(mode == 3 ? 65 : count);
    for (auto& route : result) {
        route.schedule.points = {
            {{0, 0, 0}, clock}, {{1, 0, 0}, clock + quantum}, {{1, 0, 0}, clock + 2 * quantum}};
        if (mode == 1)
            route.schedule.points.front().seconds -= quantum;
        if (mode == 2)
            route.schedule.points.back().position = {2, 0, 0};
    }
    return result;
}
inline void actualObjective(CbsRelativeTimeQuery query) {
    const CbsArrivalCost cost(query.agents, query.quantum, query.seconds);
    for (std::size_t tick : {0U, 1U, 8U}) {
        double sum{};
        for (std::size_t agent = 0; agent < query.agents.size(); ++agent) {
            for (std::size_t route = 0; route < query.agents.routes(agent).size(); ++route)
                if (cost(agent, {route, tick}) != double(1 + tick) * query.quantum)
                    throw std::runtime_error("certified physical arrival lost dyadic exactness");
            sum += cost(agent, {0, tick});
        }
        if (sum != double(query.agents.size() * (1 + tick)) * query.quantum)
            throw std::runtime_error("certified canonical physical sum lost exactness");
    }
}
inline std::size_t verifyQuery(CbsRelativeTimeQuery query, std::size_t mode) {
    const CbsLatticeRelativeTimeAdmission first;
    const ForwardedAdmission second;
    const auto complete = run(first, query, 100000, PathStatus::budgetExceeded);
    if (complete != run(second, query, 100000, PathStatus::budgetExceeded)
        || complete.admitted != (mode == 0) || complete.exact != (mode == 0))
        throw std::runtime_error("relative-time admission lost capability or substitution");
    if (complete.exact)
        actualObjective(query);
    std::size_t prefixes{};
    for (std::size_t limit = 0; limit <= complete.work; ++limit)
        for (auto status : {PathStatus::budgetExceeded, PathStatus::cancelled}) {
            const auto value = run(first, query, limit, status);
            if (value != run(second, query, limit, status)
                || (limit < complete.work && (value.status != status || value.work != limit + 1))
                || (limit >= complete.work && value != complete))
                throw std::runtime_error("relative-time admission violated paid refusal prefix");
            ++prefixes;
        }
    return prefixes;
}
inline void composition() {
    const auto selected = []<class Strategy>(const Strategy&) {
        return std::is_same_v<Strategy, CbsIntegralCliqueDisjointMatching>;
    };
    const auto proof = framework_detail::ExactDyadicSumCertificate::admit(3, 8, .5, 16, -1);
    if (!proof || !withCbsPairMatching(CbsRelativeTimeCertificate{proof}, selected)
        || withCbsPairMatching(CbsRelativeTimeCertificate{}, selected))
        throw std::runtime_error("numeric composition selected exact arithmetic without proof");
}
inline std::size_t
verifyCase(std::size_t count, std::size_t width, int exponent, int offset, std::size_t mode) {
    const auto quantum = std::ldexp(1., exponent);
    const auto clock = mode == 4 ? -std::ldexp(quantum, -60) : double(offset) * quantum;
    auto alternatives = routes(width, quantum, clock, mode);
    std::vector<NavigationPreparedReservationCatalog> agents(count);
    for (auto& agent : agents)
        agent.routes = alternatives;
    return verifyQuery({motion_detail::ReservationCandidateView(agents),
                        8,
                        100,
                        quantum,
                        clock + 10 * quantum,
                        clock},
                       mode);
}
inline void verify() {
    std::size_t cases{}, prefixes{};
    for (std::size_t count : {1U, 3U, 8U})
        for (std::size_t width : {1U, 2U, 4U})
            for (int exponent : {-20, 0, 500})
                for (int offset : {-8, 0, 8})
                    for (std::size_t mode : {0U, 1U, 2U, 3U, 4U}) {
                        prefixes += verifyCase(count, width, exponent, offset, mode);
                        ++cases;
                    }
    composition();
    std::cout << "relative_time_admission_cases=" << cases << " paid_prefixes=" << prefixes
              << " numeric_compositions=2\n";
}
} // namespace cbs_test::relative_time_admission

#include <rgn/motion/control/cbs/arrival_objective.h>
#include <rgn/motion/control/cbs/domain_composition.h>
#include <rgn/motion/control/cbs/domains/options.h>
#include <rgn/motion/control/cbs/search/contract.h>
#include <rgn/motion/control/cbs/search/kernel.h>
#include <rgn/motion/control/navigation_reservation_catalog.h>
#include <rgn/motion/control/navigation_reservation_recovery.h>
#include <rgn/motion/control/reservation/candidate_view.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_failure.h>
#include <rgn/test/cbs_matrix_update.h>

#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <new>
#include <optional>
#include <span>
#include <stdexcept>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

#include "cbs_scratch_resource.h"

namespace {
using namespace rgn;
using namespace rgn::coordination_detail;
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
using Memory = cbs_test::CbsScratchResource;
enum class Outcome {
    success,
    restart,
    exhausted,
    cancelled,
    budget,
    hostFailure,
    allocation
};
struct WrongSearch {
    template <class Context, class Domain>
    int operator()(Context&, Domain&) const {
        return 0;
    }
};

struct Catalog {
    std::vector<std::vector<NavigationPreparedReservation>> storage{2};
    std::vector<NavigationPreparedReservationCatalog> agents{storage.size()};
    Catalog(bool supported, std::size_t routes, double clock) {
        for (std::size_t index = 0; index < storage.size(); ++index) {
            const auto start = static_cast<float>(index * 4);
            storage[index].resize(routes);
            for (auto& route : storage[index])
                route.schedule.points = {{{start, 0, 0}, clock},
                                         {{start + 1, 0, 0}, clock + .5},
                                         {{start + (supported ? 1.F : 2.F), 0, 0}, clock + 1}};
            agents[index].routes = storage[index];
        }
    }
};
struct Probe {
    Memory& memory;
    Outcome outcome;
    std::size_t steps, routes, agents;
    std::size_t admitted{11}, work{}, relativeCalls{}, generalCalls{};

    template <class Domain>
    void representation() const {
        using Bounds = typename Domain::State::Bounds::value_type;
        using Masks = typename decltype(std::declval<typename Domain::State>().routes)::value_type;
        require(sizeof(Bounds)
                        == (steps <= 127     ? 1U
                            : steps <= 32767 ? 2U
                                             : 8U)
                    && sizeof(Masks) == (routes <= 8 ? 1U : 8U),
                "composition changed admitted representation selection");
    }
    void refuse() const {
        if (outcome == Outcome::cancelled || outcome == Outcome::budget)
            throw query_detail::QueryFailure(
                outcome == Outcome::cancelled ? PathStatus::cancelled : PathStatus::budgetExceeded);
        if (outcome == Outcome::hostFailure)
            throw std::runtime_error("host refusal");
    }
    template <class Context, class Domain>
    CbsSearchResult search(Context& active, Domain&) {
        require(active.memory == &memory && &active.admitted == &admitted,
                "composition replaced the accounting owner");
        active.expand();
        ++active.admitted;
        constexpr bool general = std::is_same_v<Domain, ReservationCbsOptionDomain>;
        if constexpr (general) {
            ++generalCalls;
            require(memory.liveBytes == 0, "relative scratch remained live during fallback");
        } else {
            ++relativeCalls;
            require(memory.liveBytes != 0, "relative storage does not belong to the supplied PMR");
            representation<Domain>();
        }
        refuse();
        CbsSearchResult result(active.memory);
        result.status = !general && outcome == Outcome::restart ? CbsSearchStatus::restartGeneral
                        : outcome == Outcome::exhausted         ? CbsSearchStatus::exhausted
                                                                : CbsSearchStatus::success;
        if (result.status == CbsSearchStatus::success) {
            result.options.assign(agents, CbsOption{0, 0});
            result.cost = 1.;
        }
        return result;
    }
    void result(const CbsSearchResult& result, bool supported) const {
        require(result.status
                    == (outcome == Outcome::exhausted ? CbsSearchStatus::exhausted
                                                      : CbsSearchStatus::success),
                "composition changed the domain result");
        require(relativeCalls == (supported ? 1U : 0U)
                    && generalCalls == (!supported || outcome == Outcome::restart ? 1U : 0U),
                "composition invoked fallback without an explicit restart");
        require(result.status != CbsSearchStatus::success
                    || (result.options.size() == agents && result.cost == 1.),
                "returned owned options were lost after domain destruction");
    }
    void accounting(bool refused) const {
        const bool expectedRefusal = outcome == Outcome::cancelled || outcome == Outcome::budget
                                     || outcome == Outcome::hostFailure
                                     || outcome == Outcome::allocation;
        require(refused == expectedRefusal && memory.liveBytes == 0,
                "composition swallowed refusal or leaked query-local storage");
        if (refused)
            require(generalCalls == 0
                        && relativeCalls == (outcome == Outcome::allocation ? 0U : 1U),
                    "refusal ran another domain");
        require(admitted == 11 + relativeCalls + generalCalls && work != 0,
                "restart reset shared admissions or discarded paid work");
    }
};
template <class Run>
bool refusal(Outcome outcome, const Run& run) {
    try {
        run();
    } catch (const query_detail::QueryFailure& error) {
        if ((outcome == Outcome::cancelled && error.status == PathStatus::cancelled)
            || (outcome == Outcome::budget && error.status == PathStatus::budgetExceeded))
            return true;
        throw;
    } catch (const std::bad_alloc&) {
        if (outcome == Outcome::allocation)
            return true;
        throw;
    } catch (const std::runtime_error& error) {
        if (outcome != Outcome::hostFailure || std::string_view(error.what()) != "host refusal")
            throw;
        return true;
    }
    return false;
}
void transitions(
    Outcome outcome, bool supported, std::size_t steps, std::size_t routes, double clock) {
    Memory memory;
    const Catalog catalog(supported, routes, clock);
    const auto& agents = catalog.agents;
    const motion_detail::ReservationCandidateView view(agents);
    const auto settings = NavigationReservationCbsSettings{}.nodes(16).bytes(65536);
    const CbsDomainCompositionInput input{
        view, settings, steps, routes, .5, clock + 1 + double(steps) * .5, clock};
    Probe probe{memory, outcome, steps, routes, view.size()};
    const auto expand = [&] { ++probe.work; };
    const auto earliest = [](std::size_t,
                             std::optional<CbsOption>,
                             std::span<const CbsFixedOccupancy>,
                             std::optional<CbsOption>) -> std::optional<CbsOption> {
        return CbsOption{0, 0};
    };
    const auto conflict = [](std::size_t, CbsOption, std::size_t, CbsOption) { return false; };
    CbsSearchContext context{view.size(),
                             settings.maximumNodes,
                             probe.admitted,
                             &memory,
                             earliest,
                             conflict,
                             CbsArrivalCost(view, .5, clock),
                             expand,
                             [](std::span<const CbsOption>) {}};
    const auto witness =
        [](std::size_t, CbsOption, std::size_t, CbsOption) -> std::optional<double> { return {}; };
    const auto enrich = [](std::size_t,
                           CbsOption,
                           std::size_t,
                           CbsOption,
                           const std::optional<double>&,
                           std::uint64_t,
                           std::uint64_t) { return std::uint64_t{}; };
    const auto search = [&](auto& active, auto& domain) { return probe.search(active, domain); };
    static_assert(
        CbsDomainSearchOperation<decltype(search), decltype(context), ReservationCbsOptionDomain>);
    static_assert(
        !CbsDomainSearchOperation<WrongSearch, decltype(context), ReservationCbsOptionDomain>);
    static_assert(CbsDomainComposition<CbsPhysicalDomainComposition,
                                       decltype(input),
                                       decltype(context),
                                       decltype(witness),
                                       decltype(expand),
                                       decltype(enrich),
                                       decltype(search)>);
    memory.failAt = outcome == Outcome::allocation ? 1 : 0;
    const bool refused = refusal(outcome, [&] {
        const auto result =
            CbsPhysicalDomainComposition{}.run(input, context, witness, expand, enrich, search);
        probe.result(result, supported);
    });
    probe.accounting(refused);
}
} // namespace

int main() {
    try {
        rgn::test::cbsMatrixUpdateContracts();
        std::size_t cases{};
        for (auto outcome : {Outcome::success,
                             Outcome::restart,
                             Outcome::exhausted,
                             Outcome::cancelled,
                             Outcome::budget,
                             Outcome::hostFailure,
                             Outcome::allocation})
            for (auto steps : {8U, 127U, 128U, 32767U, 32768U})
                for (auto routes : {1U, 9U})
                    for (auto clock : {-4., 8.}) {
                        transitions(outcome, true, steps, routes, clock);
                        ++cases;
                    }
        transitions(Outcome::success, false, 8, 1, 0);
        std::cout << "domain_composition_cases=" << cases + 1
                  << " ownership=passed restart=passed refusal=passed representations=passed\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

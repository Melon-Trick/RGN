#pragma once
#include <rgn/motion/control/cbs/first_conflict.h>
#include <rgn/motion/control/cbs/node_retention.h>
#include <rgn/motion/control/reservation_cbs_option_domain.h>
#include <rgn/motion/control/reservation_cbs_search.h>
#include <rgn/planning/coordination/frontier/binary_heap_factory.h>
#include <rgn/planning/core/query_failure.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <memory_resource>
#include <optional>
#include <span>
#include <stdexcept>
namespace cbs_test::departure_graph {
using namespace rgn;
using namespace rgn::coordination_detail;
// Independent finite input and oracle: no CBS service computes the optimum.
struct Graph {
    unsigned bits;
    std::size_t maximum;
    double quantum;
    double scale;
    explicit Graph(unsigned graph, double units = 1.)
        : bits(graph), maximum(graph % 3 ? 3 : 1), quantum((graph % 2 ? .5 : 2.) * units),
          scale(units) {}
    bool unary(std::size_t actor, std::size_t tick) const {
        return tick <= maximum && (tick != 1 || (bits + actor) % 5 != 0);
    }
    bool collision(std::size_t first, CbsOption a, std::size_t second, CbsOption b) const {
        const auto bit = first * (7 - first) / 2 + second - first - 1;
        return ((bits >> bit) & 1U) && a.tick == b.tick;
    }
    double objective(CbsOption option) const {
        return scale + double(option.tick) * quantum;
    }
    bool combination(unsigned encoded, double& cost) const {
        std::array<CbsOption, 4> options;
        bool valid = true;
        for (std::size_t actor = 0; actor < options.size(); ++actor) {
            options[actor].tick = (encoded >> (2 * actor)) & 3U;
            valid = valid && unary(actor, options[actor].tick);
            cost += objective(options[actor]);
            for (std::size_t previous = 0; previous < actor; ++previous)
                valid = valid && !collision(previous, options[previous], actor, options[actor]);
        }
        return valid;
    }
    double optimum() const {
        double best = std::numeric_limits<double>::infinity();
        for (unsigned encoded = 0; encoded < 256; ++encoded) {
            double cost{};
            if (combination(encoded, cost))
                best = std::min(best, cost);
        }
        return best;
    }
};
// Query-local callbacks retain the original bounded accounting and collision order.
struct Callbacks {
    const Graph& graph;
    std::size_t work{};
    void expand() {
        if (++work > 100000)
            throw std::runtime_error("conflict selection exceeded the bounded test work");
    }
    std::optional<double>
    conflict(std::size_t a, CbsOption first, std::size_t b, CbsOption second) {
        expand();
        return graph.collision(a, first, b, second) ? std::optional<double>{0.} : std::nullopt;
    }
    bool occupied(std::size_t actor, std::size_t tick, std::span<const CbsFixedOccupancy> fixed) {
        return std::ranges::any_of(fixed, [&](const auto& other) {
            return other.agent != actor
                   && conflict(std::min(actor, other.agent),
                               actor < other.agent ? CbsOption{0, tick} : other.option,
                               std::max(actor, other.agent),
                               actor < other.agent ? other.option : CbsOption{0, tick});
        });
    }
    std::optional<CbsOption> earliest(std::size_t actor,
                                      std::optional<CbsOption> after,
                                      std::span<const CbsFixedOccupancy> fixed,
                                      std::optional<CbsOption> minimum) {
        const auto start = std::max(after ? after->tick + 1 : 0, minimum ? minimum->tick : 0);
        for (std::size_t tick = start; tick <= graph.maximum; ++tick) {
            expand();
            if (graph.unary(actor, tick) && !occupied(actor, tick, fixed))
                return CbsOption{0, tick};
        }
        return std::nullopt;
    }
};
template <class Context, class Selector, class Factory>
void verify(Context& context,
            const Selector& selector,
            const Factory& factory,
            double optimum,
            double factor = 1.) {
    context.admitted = 0;
    ReservationCbsOptionDomain domain;
    const auto result =
        searchReservationCbs(context, domain, selector, CbsDefaultNodeRetention{}, factory);
    if (!std::isfinite(optimum)) {
        if (result.status != CbsSearchStatus::exhausted)
            throw std::runtime_error("selector accepted an infeasible departure window");
        return;
    }
    if (result.status != CbsSearchStatus::success || result.cost < optimum
        || result.cost > factor * optimum)
        throw std::runtime_error("selector substitution lost feasibility or exact optimum");
    if (selector.select(context, result.options))
        throw std::runtime_error("selector accepted a conflicted solution");
}
template <class Factory, class AlternateSelector>
bool run(const Factory& factory,
         unsigned bits,
         const AlternateSelector& alternate,
         double scale = 1.,
         double factor = 1.) {
    const Graph graph(bits, scale);
    const double optimum = graph.optimum();
    Callbacks callbacks{graph};
    std::size_t admitted{};
    CbsSearchContext context{std::size_t{4},
                             std::size_t{4096},
                             admitted,
                             std::pmr::get_default_resource(),
                             [&](std::size_t actor,
                                 std::optional<CbsOption> after,
                                 std::span<const CbsFixedOccupancy> fixed,
                                 std::optional<CbsOption> minimum) {
                                 return callbacks.earliest(actor, after, fixed, minimum);
                             },
                             [&](std::size_t a, CbsOption first, std::size_t b, CbsOption second) {
                                 return callbacks.conflict(a, first, b, second);
                             },
                             [&](std::size_t, CbsOption option) { return graph.objective(option); },
                             [&] { callbacks.expand(); },
                             [](std::span<const CbsOption>) {}};
    static_assert(ReservationCbsConflictSelector<FirstReservationConflict, decltype(context)>);
    static_assert(ReservationCbsConflictSelector<AlternateSelector, decltype(context)>);
    verify(context, FirstReservationConflict{}, factory, optimum, factor);
    verify(context, alternate, factory, optimum, factor);
    if (callbacks.work == 0)
        throw std::runtime_error("selector lost common work accounting");
    return std::isfinite(optimum);
}
} // namespace cbs_test::departure_graph

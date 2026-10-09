// Deliberately import no algorithm: domain/strategy adapters must be able to
// implement the shared boundary without depending on the search kernel.
#include <rgn/motion/control/cbs/search/contract.h>
#include <rgn/motion/control/reservation_cbs_option_domain.h>
#include <rgn/motion/control/reservation_cbs_relative_domain.h>

#include <cstddef>
#include <memory_resource>
#include <optional>
#include <span>

namespace {
using namespace rgn::coordination_detail;
struct Context {};
struct State {
    explicit State(std::pmr::memory_resource*);
};
struct Domain {
    using State = ::State;
    void initialize(Context&, CbsSearchNode<State>&);
    std::optional<double> prepare(Context&, CbsSearchNode<State>&);
    CbsBranches<CbsSearchNode<State>>
    split(Context&, CbsSearchNode<State>&, std::size_t, std::size_t);
};
struct Selector {
    std::optional<CbsConflict> select(Context&, std::span<const CbsOption>) const;
};
struct Strategy {
    static CbsSearchResult run(Context&, Domain&, const Selector&, const int&, double);
};
struct InvalidStrategy {
    static void run(Context&, Domain&, const Selector&, const int&, double);
};
static_assert(ReservationCbsDomain<Domain, Context>);
static_assert(ReservationCbsDomain<ReservationCbsOptionDomain, Context>);
static_assert(ReservationCbsDomain<ReservationCbsRelativeDomain, Context>);
static_assert(ReservationCbsConflictSelector<Selector, Context>);
static_assert(CbsSearchStrategy<Strategy, Context, Domain, Selector, int>);
static_assert(!CbsSearchStrategy<InvalidStrategy, Context, Domain, Selector, int>);
} // namespace

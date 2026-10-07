#pragma once
#include <rgn/motion/control/reservation_cbs_search.h>

#include <concepts>

namespace rgn::coordination_detail {
// Behavior contract over the shared domain/context/selector/retention services.
// Inputs and factor are validated by common composition. The strategy owns
// queue ordering and its objective guarantee, never preparation or publication.
template <class Strategy, class Context, class Domain, class Selector, class Retention>
concept CbsSearchStrategy = requires(Context& context,
                                     Domain& domain,
                                     const Selector& selector,
                                     const Retention& retention,
                                     double factor) {
    {
        Strategy::run(context, domain, selector, retention, factor)
    } -> std::same_as<CbsSearchResult>;
};
} // namespace rgn::coordination_detail

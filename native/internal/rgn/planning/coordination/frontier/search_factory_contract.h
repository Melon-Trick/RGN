#pragma once
#include <rgn/planning/coordination/frontier/open_contract.h>

#include <concepts>
#include <memory_resource>
#include <utility>
namespace rgn::coordination_detail {
// Search-family composition, borrowed synchronously: bind creates a query-local
// construction value. Its make returns an Open owner by guaranteed copy elision.
// The family's ordering/guarantee is explicit; admission, domains and budgets
// remain in the common kernel. A queue port alone does not certify optimality.
template <class Factory, class Node, class Greater>
using CbsBoundOpenFactory = decltype(std::declval<const Factory&>().template bind<Node, Greater>());
template <class Factory, class Node, class Greater>
concept CbsSearchOpenFactory =
    requires(const Factory& factory) { factory.template bind<Node, Greater>(); }
    && requires { typename CbsBoundOpenFactory<Factory, Node, Greater>::Open; }
    && (CbsOpenQueue<typename CbsBoundOpenFactory<Factory, Node, Greater>::Open, Node>
        || CbsObservedOpenQueue<typename CbsBoundOpenFactory<Factory, Node, Greater>::Open, Node>)
    && CbsOpenFactory<CbsBoundOpenFactory<Factory, Node, Greater>,
                      typename CbsBoundOpenFactory<Factory, Node, Greater>::Open>;
} // namespace rgn::coordination_detail

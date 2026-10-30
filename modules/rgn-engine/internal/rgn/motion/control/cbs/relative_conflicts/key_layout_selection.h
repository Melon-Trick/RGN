#pragma once
#include <rgn/motion/control/cbs/relative_conflicts/keys/full_width.h>
#include <rgn/motion/control/cbs/relative_conflicts/keys/packed_actor16_routes6.h>

#include <cstddef>
#include <type_traits>
namespace rgn::coordination_detail {
// Dense actor indices and admitted route counts select one layout once.
// Opaque host identities and public departure words are never narrowed.
template <class Action>
decltype(auto) withCbsRelativeConflictKeyLayout(std::size_t count,
                                                std::size_t maximumRoutes,
                                                const Action& action) {
    using Packed = CbsPackedActor16Route6RelativeConflictKey;
    if (count <= Packed::maximumActor + 1 && maximumRoutes <= Packed::maximumRoute + 1)
        return action(std::type_identity<Packed>{});
    return action(std::type_identity<CbsFullRelativeConflictKey>{});
}
} // namespace rgn::coordination_detail

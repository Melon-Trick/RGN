#pragma once
#include <rgn/motion/control/cbs/pairs/pair_cost_support_contract.h>

namespace rgn::coordination_detail {
struct CbsDisjointPairSupportCompatibility {
    template <CbsPairCostSupportServices Context>
    std::optional<bool> operator()(Context& context,
                                   const CbsPairCostSupport& first,
                                   const CbsPairCostSupport& second) const {
        context.expand();
        const std::array a{first.query.a, first.query.b}, b{second.query.a, second.query.b};
        if (a[0] == b[0] || a[0] == b[1] || a[1] == b[0] || a[1] == b[1])
            return std::nullopt;
        for (const auto& x : first.options)
            for (const auto& y : second.options)
                if (clear(context, a, b, x, y))
                    return true;
        return false;
    }

private:
    template <class Context>
    static bool clear(Context& context,
                      std::array<std::size_t, 2> a,
                      std::array<std::size_t, 2> b,
                      const CbsPairCostOption& first,
                      const CbsPairCostOption& second) {
        for (std::size_t i = 0; i < 2; ++i)
            for (std::size_t j = 0; j < 2; ++j) {
                context.expand();
                if (context.conflict(a[i], first[i], b[j], second[j]))
                    return false;
            }
        return true;
    }
};
} // namespace rgn::coordination_detail

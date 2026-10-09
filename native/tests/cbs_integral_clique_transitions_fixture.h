#pragma once
#include <rgn/framework/math/exact_dyadic_sum.h>
#include <rgn/motion/control/cbs/coupling_bounds/first_improving_integral_clique_group.h>
#include <rgn/motion/control/cbs/coupling_bounds/disjoint_group_contract.h>
#include <rgn/motion/control/cbs/pair_matching/matching_contract.h>
#include <rgn/motion/control/cbs/pair_matching/retained_matching_pair_contract.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_failure.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <vector>

#include "cbs_difference_bounds_fixture.h"
#include "cbs_integral_clique_matching_fixture.h"
#include "cbs_integral_clique_oracle_fixture.h"
#include "cbs_pair_matching_fixture.h"
namespace cbs_test::integral_clique_transitions {
using namespace rgn::coordination_detail;
using cbs_test::integral_clique::require;
using cbs_test::integral_clique_matching::Context;
inline std::optional<CbsMatchingPairCertificate> outcome(std::size_t mode, double current) {
    switch (mode) {
        case 0:
            return std::nullopt;
        case 1:
            return CbsMatchingPairCertificate{current, false};
        case 2:
            return CbsMatchingPairCertificate{std::nullopt, false};
        case 3:
            return CbsMatchingPairCertificate{std::nullopt, true};
        case 4:
            return CbsMatchingPairCertificate{current + 1, true};
        case 5:
            throw std::runtime_error("four member host failure");
        case 6:
            throw rgn::query_detail::QueryFailure(rgn::PathStatus::cancelled);
        default:
            return CbsMatchingPairCertificate{std::numeric_limits<double>::quiet_NaN(), false};
    }
}
inline void expected(CbsGroupSelection selected, std::size_t mode) {
    if (mode == 2 || mode == 3) {
        require(selected.state == CbsGroupSelectionState::infeasible
                    && selected.normalized == (mode == 3),
                "infeasibility flag lost");
    } else if (mode == 4) {
        require(selected.state == CbsGroupSelectionState::normalized && selected.normalized,
                "normalization did not stop");
    } else {
        require(selected.state == CbsGroupSelectionState::ready && selected.group.gain == 2
                    && selected.group.additional[0] == 2 && !selected.group.additional[1],
                "decline lost certified triangle fallback");
    }
}
inline void check(std::size_t target, std::size_t mode) {
    const auto proof = rgn::framework_detail::ExactDyadicSumCertificate::admit(4, 0, 1, 16, 0);
    require(bool(proof), "transition proof declined");
    cbs_test::difference_bounds::BoundedMemory memory(4096);
    const std::vector<std::uint64_t> edges(6, 1);
    Context context{4, &memory, {{0, 1, 2, 3}}, edges};
    cbs_test::pair_matching::Node node;
    node.options.resize(4);
    node.cost = 6;
    std::array<std::size_t, 6> visits{};
    const auto paid = [](std::size_t, std::size_t, double current) {
        return CbsMatchingPairCertificate{current + 1, false};
    };
    const auto saved = [&](std::size_t a,
                           std::size_t b,
                           double current) -> std::optional<CbsMatchingPairCertificate> {
        const auto index = Context::index(a, b);
        ++visits[index];
        const auto ordinal = (target == 1 || target == 3) ? 2U : 1U;
        if (index == target && visits[index] == ordinal)
            return outcome(mode, current);
        return CbsMatchingPairCertificate{current + 1, false};
    };
    const auto hint = [](std::size_t, std::size_t) -> std::uint64_t { return 15; };
    const CbsRetainedMatchingPairAdapter adapter(paid, saved, hint);
    bool threw{};
    try {
        const auto selected = CbsFirstImprovingIntegralCliqueGroup(*proof)(
            context, node, adapter, {0, 1, 1, 2}, [](std::size_t) { return false; });
        require(mode != 5 && mode != 6, "four-member callback exception swallowed");
        expected(selected, mode);
    } catch (const rgn::query_detail::QueryFailure& failure) {
        threw = true;
        require(mode == 6 && failure.status == rgn::PathStatus::cancelled, "cancellation lost");
    } catch (const std::runtime_error& error) {
        threw = true;
        require(mode == 5 && std::string_view(error.what()) == "four member host failure",
                "host exception lost");
    }
    require(threw == (mode == 5 || mode == 6) && !memory.liveBytes(),
            "transition retained scratch");
}
inline void verify() {
    std::size_t cases{};
    for (std::size_t edge : {1U, 2U, 3U, 4U, 5U})
        for (std::size_t mode = 0; mode < 8; ++mode) {
            check(edge, mode);
            ++cases;
        }
    std::cout << "four_member_transitions=" << cases << " edges=5 outcomes=8 extra_scratch=0\n";
}
} // namespace cbs_test::integral_clique_transitions

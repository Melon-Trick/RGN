#pragma once
#include <rgn/planning/core/query_failure.h>

#include <algorithm>
#include <array>
#include <iostream>

#include "cbs_nonuniform_index_fixture.h"

namespace cbs_test::witness_limits {
using nonuniform_index::Index;

inline void verifyPrefix(Index::View first,
                         Index::View second,
                         double radius,
                         std::size_t full,
                         const std::optional<double>& expected,
                         std::size_t cap,
                         rgn::PathStatus status) {
    std::size_t attempted{};
    bool refused{};
    std::optional<double> actual;
    try {
        actual = Index::witness(first, second, radius, [&] {
            if (++attempted > cap)
                throw rgn::query_detail::QueryFailure(status);
        });
    } catch (const rgn::query_detail::QueryFailure& failure) {
        if (failure.status != status)
            throw std::runtime_error("witness changed the execution refusal status");
        refused = true;
    }
    if (refused != (full > cap) || attempted != std::min(full, cap + 1)
        || (!refused && actual != expected))
        throw std::runtime_error("witness swallowed refusal or changed its admitted prefix");
}

inline std::size_t verifyCatalog(float scale, double origin, bool reverse) {
    std::uint32_t state = 17;
    const auto first = nonuniform_index::forecast(21, state, scale, origin, true);
    const auto second = nonuniform_index::forecast(21, state, scale, origin, false);
    auto* memory = std::pmr::new_delete_resource();
    const Index ai(first, memory, [] {}, 0), bi(second, memory, [] {}, 1);
    const Index::View av{&ai, .25, origin + 32., true}, bv{&bi, .375, origin + 32., true};
    std::size_t full{};
    const auto expected =
        Index::witness(reverse ? bv : av, reverse ? av : bv, .4 * double(scale), [&] { ++full; });
    if (!full)
        throw std::runtime_error("witness must charge its initial admission");
    std::size_t cases{};
    for (std::size_t cap : std::array<std::size_t, 6>{0, 1, 3, 7, full - 1, full})
        for (auto status : {rgn::PathStatus::budgetExceeded, rgn::PathStatus::cancelled}) {
            verifyPrefix(reverse ? bv : av,
                         reverse ? av : bv,
                         .4 * double(scale),
                         full,
                         expected,
                         cap,
                         status);
            ++cases;
        }
    return cases;
}

inline void verify() {
    std::size_t cases{};
    for (float scale : {.001F, 1.F, 10000.F})
        for (double origin : {0., 1024.})
            for (bool reverse : {false, true})
                cases += verifyCatalog(scale, origin, reverse);
    if (cases != 144)
        throw std::runtime_error("witness execution prefix matrix incomplete");
    std::cout << "witness execution prefixes=" << cases << '\n';
}
} // namespace cbs_test::witness_limits

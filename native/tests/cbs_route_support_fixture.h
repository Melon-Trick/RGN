#pragma once
#include <rgn/motion/control/cbs/routes/complete_route_support.h>

#include <array>
#include <cstdint>
#include <iostream>
#include <stdexcept>
namespace cbs_test::route_support {
using namespace rgn::coordination_detail;
inline void masks() {
    std::size_t checked{}, removed{}, preserved{};
    for (bool high : {false, true})
        for (bool reverse : {false, true})
            for (unsigned states = 0; states < 15625; ++states) {
                CbsCompleteRouteSupport support;
                std::array<std::array<bool, 3>, 2> proof{};
                unsigned pattern = states;
                for (unsigned step = 0; step < 6; ++step) {
                    unsigned cell = reverse ? 5 - step : step, a = cell / 3, b = cell % 3,
                             state = pattern % 5;
                    pattern /= 5;
                    auto x = high ? (a ? 63U : 31U) : a,
                         y = high ? std::array<unsigned, 3>{0, 32, 63}[b] : b;
                    CbsPairEstimate value;
                    if (state == 0) {
                        value = {std::nullopt, true};
                        proof[a][b] = true;
                    } else if (state == 1)
                        value = {std::nullopt, false};
                    else if (state == 2)
                        value = {1, true};
                    else if (state == 3)
                        value = {1, false};
                    else
                        continue;
                    // Duplicate cache certificates and nonzero floors cannot strengthen evidence.
                    support.record({x, 0}, {y, 0}, value);
                    support.record({x, 0}, {y, 0}, value);
                    support.record({x, 64}, {y, 0}, {std::nullopt, true});
                    support.record({x, 0}, {y, 64}, {std::nullopt, true});
                }
                for (unsigned ma = 1; ma < 4; ++ma)
                    for (unsigned mb = 1; mb < 8; ++mb) {
                        std::uint64_t first{}, second{}, expectedA{}, expectedB{};
                        for (unsigned a = 0; a < 2; ++a)
                            if (ma & (1U << a))
                                first |= std::uint64_t{1} << (high ? (a ? 63U : 31U) : a);
                        for (unsigned b = 0; b < 3; ++b)
                            if (mb & (1U << b))
                                second |= std::uint64_t{1}
                                          << (high ? std::array<unsigned, 3>{0, 32, 63}[b] : b);
                        for (unsigned a = 0; a < 2; ++a)
                            for (unsigned b = 0; b < 3; ++b)
                                if ((ma & (1U << a)) && (mb & (1U << b)) && !proof[a][b]) {
                                    expectedA |= std::uint64_t{1} << (high ? (a ? 63U : 31U) : a);
                                    expectedB |=
                                        std::uint64_t{1}
                                        << (high ? std::array<unsigned, 3>{0, 32, 63}[b] : b);
                                    ++preserved;
                                }
                        auto result = support.reduce(first, second);
                        ++checked;
                        if (result.first != expectedA || result.second != expectedB)
                            throw std::runtime_error(
                                "complete support lost unknown/feasible assignment");
                        removed +=
                            static_cast<std::size_t>(std::popcount(first & ~result.first)
                                                     + std::popcount(second & ~result.second));
                    }
            }
    {
        CbsCompleteRouteSupport support;
        constexpr auto full = ~std::uint64_t{};
        for (unsigned a = 0; a < 64; ++a)
            for (unsigned b = 0; b < 64; ++b)
                if (a != 63)
                    support.record({a, 0}, {b, 0}, {std::nullopt, true});
        auto result = support.reduce(full, full);
        if (result.first != (std::uint64_t{1} << 63) || result.second != full)
            throw std::runtime_error("full mask/high bit lost");
        for (unsigned b = 0; b < 64; ++b)
            support.record({63, 0}, {b, 0}, {std::nullopt, false});
        if (support.reduce(full, full).first != result.first)
            throw std::runtime_error("partial noPath became complete");
        for (unsigned b = 0; b < 64; ++b)
            support.record({63, 0}, {b, 0}, {std::nullopt, true});
        auto empty = support.reduce(full, full);
        if (empty.first || empty.second)
            throw std::runtime_error("empty certified domain retained");
    }
    std::cout << "queries=" << checked << " removed_values=" << removed
              << " preserved_possible_pairs=" << preserved
              << " stack_bytes=" << sizeof(CbsCompleteRouteSupport)
              << "; exact support masks passed\n";
}

} // namespace cbs_test::route_support

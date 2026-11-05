// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../src/support/binary_cost.h"
#include "../src/support/quota_resource.h"
#include "support/cost_oracle.h"
#include "support/tracking_resource.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cfenv>
#include <random>
#include <stdexcept>
#include <string_view>

namespace {
using Cost = rgn::detail::BinaryCost;
using Oracle = rgn_tests::CostOracle;
using Memory = rgn_tests::TrackingResource;
void require(bool value, const char* text) {
    if (!value)
        throw std::runtime_error(text);
}
Cost add(const Cost& a, const Cost& b, std::pmr::memory_resource& memory) {
    auto sum = Cost::sum(a, b, memory);
    require(bool(sum), "finite exact sum expected");
    return *sum;
}
void arithmetic() {
    Memory memory;
    std::mt19937_64 random(20261106);
    const std::array<double, 10> special{0,
                                         .1,
                                         .2,
                                         std::numeric_limits<double>::denorm_min(),
                                         std::numeric_limits<double>::min(),
                                         std::ldexp(1., -500),
                                         std::ldexp(1., 500),
                                         std::nextafter(1., 2.),
                                         1.,
                                         std::ldexp(1., -53)};
    for (unsigned trial = 0; trial < 256; ++trial) {
        std::array<double, 16> terms;
        for (auto& x : terms)
            x = trial % 2
                    ? special[random() % special.size()]
                    : std::ldexp(1. + double(random() % 1024) / 1024, int(random() % 2075) - 1074);
        Cost total(0);
        Oracle oracle(0);
        for (auto x : terms) {
            const auto previous = total;
            total = add(total, x, memory);
            oracle = oracle + x;
            require(total.rounded() == oracle.rounded() && Cost::sumEquals(previous, x, total),
                    "prefix/streaming link agrees with independent bitset sum/round");
        }
        auto reversed = Cost(0);
        for (auto it = terms.rbegin(); it != terms.rend(); ++it)
            reversed = add(reversed, *it, memory);
        std::shuffle(terms.begin(), terms.end(), random);
        auto shuffled = Cost(0);
        for (auto x : terms)
            shuffled = add(shuffled, x, memory);
        require(total == reversed && total == shuffled,
                "forward/backward/shuffled sums have identical exact values");
    }
    require(memory.live == 0, "all arithmetic wide values release");
}
void order() {
    Memory memory;
    const auto half = std::ldexp(1., -53);
    auto tiny = Cost(half), prefix = Cost(1), oneUlp = add(tiny, tiny, memory);
    auto four = add(oneUlp, oneUlp, memory);
    require(oneUlp < four && add(prefix, oneUlp, memory) < add(prefix, four, memory),
            "suffix ranking is independent of its prefix");
    require(add(prefix, tiny, memory) > prefix
                && add(prefix, tiny, memory).rounded() == prefix.rounded(),
            "display equality is not exact equality");
    std::mt19937 random(20261106);
    const std::array<double, 8> values{
        0, .1, .2, 1, half, 1e-100, 1e100, std::numeric_limits<double>::denorm_min()};
    for (unsigned n = 0; n < 512; ++n) {
        const auto x = values[random() % values.size()], y = values[random() % values.size()],
                   z = values[random() % values.size()];
        auto a = add(x, y, memory), b = add(y, z, memory);
        const auto oa = Oracle(x) + Oracle(y), ob = Oracle(y) + Oracle(z);
        require((a < b) == (oa < ob) && (a == b) == (oa == ob),
                "ordering agrees with independent integer lattice oracle");
        require(Cost::sumEquals(x, y, b) == (oa == ob),
                "streaming equality checks actual sum, not rounded display");
        require(add(a, z, memory) == add(x, b, memory),
                "associativity across compact/wide boundaries");
        if (a < b)
            require(add(a, z, memory) < add(b, z, memory),
                    "strict translation of exact finite costs");
    }
}
void range() {
    Memory memory;
    const auto maximum = std::numeric_limits<double>::max(),
               tiny = std::numeric_limits<double>::denorm_min();
    require(Cost(-0.) == Cost(0) && Cost(-0.).rounded() == 0,
            "signed zero is one additive identity");
    require(!Cost::sum(maximum, maximum, memory) && !Cost::sum(maximum, tiny, memory),
            "exact sum beyond finite domain refuses, even if its rounded value would be max");
    require(add(maximum, 0, memory).rounded() == maximum,
            "max finite is not the unreachable sentinel");
    require(add(tiny, tiny, memory).rounded() == tiny * 2, "subnormal inputs are retained exactly");
    const auto normal = std::numeric_limits<double>::min(), sub = std::nextafter(normal, 0.);
    require(add(sub, tiny, memory).rounded() == normal, "subnormal to normal carry");
    Cost all(0);
    for (int bit = 0; bit < 64; ++bit)
        all = add(all, std::ldexp(1., bit), memory);
    require(add(all, all, memory).rounded() == std::ldexp(1., 65),
            "64-bit coefficient carry normalizes back to compact form");
    const auto infinity = Cost{};
    require(infinity > Cost(maximum) && !add(infinity, 0, memory).finite(),
            "unreachable is distinct and absorbing");
    const auto low = add(1, std::ldexp(1., -53), memory),
               high = add(low, std::ldexp(1., -54), memory);
    require(low.rounded() == 1 && high.rounded() == std::nextafter(1., 2.),
            "nearest/even tie and sticky bit");
    struct Restore {
        int mode = std::fegetround();
        ~Restore() {
            std::fesetround(mode);
        }
    } restore;
    const auto next = std::nextafter(1., 2.);
    for (auto mode : {FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO, FE_TONEAREST}) {
        require(std::fesetround(mode) == 0, "supported IEEE rounding mode");
        require(low.rounded() == 1 && high.rounded() == next && Cost(tiny).rounded() == tiny,
                "published nearest/even encoding is independent of active FP rounding");
    }
}
void resources() {
    Memory memory;
    memory.refuse = true;
    {
        Cost sum(0);
        for (unsigned n = 0; n < 4096; ++n)
            sum = add(sum, .05, memory);
        require(sum.rounded() == std::ldexp(.05, 12) && memory.allocations == 0,
                "usual fractional route stays exact in place without allocation");
    }
    memory.refuse = false;
    std::size_t allocations{}, bytes{};
    {
        auto wide = Cost::sum(1, std::numeric_limits<double>::denorm_min(), memory);
        require(wide.has_value(), "wide alignment");
        allocations = memory.allocations;
        bytes = memory.live;
        auto retained = *wide;
        wide.reset();
        memory.refuse = true;
        require(retained > Cost(1) && retained.rounded() == 1
                    && Cost::sumEquals(1, std::numeric_limits<double>::denorm_min(), retained)
                    && !Cost::sumEquals(1, 0, retained) && memory.allocations == allocations,
                "wide copy/compare/round/path verification needs no new allocation");
    }
    require(memory.live == 0, "shared wide root fully released");
    for (std::size_t n = 0; n < allocations; ++n) {
        Memory failing;
        failing.successfulLimit = n;
        bool refused = false;
        try {
            static_cast<void>(Cost::sum(1, std::numeric_limits<double>::denorm_min(), failing));
        } catch (const std::bad_alloc&) {
            refused = true;
        }
        require(refused && failing.live == 0,
                "each wide payload/control allocation failure is exception safe");
    }
    Memory upstream;
    rgn::detail::QuotaResource quota(bytes - 1, upstream);
    bool refused = false;
    try {
        static_cast<void>(Cost::sum(1, std::numeric_limits<double>::denorm_min(), quota));
    } catch (const std::bad_alloc&) {
        refused = true;
    }
    require(refused && quota.exhausted() && upstream.live == 0,
            "wide control and digits are both inside the owner's quota");
    std::printf(
        "binary cost control=%zu wide_allocations=%zu wide_bytes=%zu structural_stack=%zu\n",
        sizeof(Cost),
        allocations,
        bytes,
        Cost::wordCapacity * sizeof(std::uint64_t));
}
}
int main(int argc, char** argv) {
    try {
        require(argc == 2, "one arithmetic category");
        const std::string_view category = argv[1];
        if (category == "arithmetic")
            arithmetic();
        else if (category == "order")
            order();
        else if (category == "range")
            range();
        else if (category == "resources")
            resources();
        else
            throw std::runtime_error("unknown category");
        std::printf("binary cost %s: passed\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "binary cost: %s\n", error.what());
        return 1;
    }
}

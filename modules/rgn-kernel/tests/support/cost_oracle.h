// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <algorithm>
#include <bitset>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <limits>

namespace rgn_tests {
// Independent test oracle: ONE bitset on the global 2^-1074 lattice, not the
// production normalized small/wide coefficients. frexp decomposes inputs;
// XOR/AND carry iteration adds whole bitsets. No production arithmetic included.
// 2200 bits covers every simple path in these <=512-state test graphs even at
// max binary64 edge cost. Test-only reference, not a performance implementation.
class CostOracle {
    std::bitset<2200> bits_;
    bool infinite_{true};
    int high_{-1};

public:
    CostOracle() = default;
    CostOracle(double value) : infinite_(!std::isfinite(value)) {
        if (infinite_)
            return;
        assert(value >= 0);
        if (value == 0)
            return;
        int exponent{};
        const auto fraction = std::frexp(value, &exponent);
        const auto coefficient = static_cast<std::uint64_t>(std::ldexp(fraction, 53));
        for (int i = 0; i < 53; ++i)
            if ((coefficient >> i) & 1) {
                const auto position = exponent - 53 + 1074 + i;
                assert(position >= 0 && position < int(bits_.size()));
                bits_.set(position);
                high_ = std::max(high_, position);
            }
    }
    bool finite() const noexcept {
        return !infinite_;
    }
    friend CostOracle operator+(CostOracle a, CostOracle b) {
        if (a.infinite_ || b.infinite_)
            return {};
        const auto highest = std::max(a.high_, b.high_) + 1;
        while (b.bits_.any()) {
            const auto carry = (a.bits_ & b.bits_) << 1;
            a.bits_ ^= b.bits_;
            b.bits_ = carry;
        }
        a.high_ = highest;
        while (a.high_ >= 0 && !a.bits_.test(a.high_))
            --a.high_;
        return a;
    }
    friend bool operator==(const CostOracle& a, const CostOracle& b) {
        return a.infinite_ == b.infinite_ && (a.infinite_ || a.bits_ == b.bits_);
    }
    friend bool operator<(const CostOracle& a, const CostOracle& b) {
        if (a.infinite_ || b.infinite_)
            return !a.infinite_ && b.infinite_;
        if (a.high_ != b.high_)
            return a.high_ < b.high_;
        if (a.bits_ == b.bits_)
            return false;
        for (int i = a.high_; i >= 0; --i)
            if (a.bits_[i] != b.bits_[i])
                return !a.bits_[i];
        return false;
    }
    double rounded() const {
        if (infinite_)
            return std::numeric_limits<double>::infinity();
        if (high_ < 0)
            return 0;
        const auto first = std::max(0, high_ - 52);
        std::uint64_t top{};
        for (int i = high_; i >= first; --i)
            top = (top << 1) | std::uint64_t(bits_[i]);
        bool sticky = false;
        for (int i = 0; i < first - 1; ++i)
            sticky = sticky || bits_[i];
        if (first > 0 && bits_[first - 1] && (sticky || (top & 1)))
            ++top;
        return std::ldexp(double(top), first - 1074);
    }
};
} // namespace rgn_tests

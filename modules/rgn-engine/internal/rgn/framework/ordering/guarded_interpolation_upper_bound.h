#pragma once
#include <rgn/framework/ordering/upper_bound_contract.h>

#include <cmath>
#include <cstddef>
#include <optional>

namespace rgn::framework_detail {
// Prediction never supplies an index without validating its exact neighboring
// comparisons. The remaining bracket is searched by the shared binary kernel.
struct GuardedInterpolationUpperBound {
private:
    static std::optional<std::size_t>
    prediction(std::size_t count, double target, double first, double last) noexcept {
        const double width = last - first;
        if (static_cast<double>(count) > 0x1p52 || !(width > 0) || !std::isfinite(width))
            return {};
        const double value = (target - first) / width * static_cast<double>(count - 1);
        if (!std::isfinite(value) || value < 0 || value >= static_cast<double>(count - 1))
            return {};
        return static_cast<std::size_t>(value) + 1;
    }
    template <class At>
    static std::size_t
    binary(std::size_t first, std::size_t last, double target, const At& at, bool firstExcluded) {
        while (first < last) {
            const auto middle = first + (last - first - (firstExcluded ? 1U : 0U)) / 2;
            if (target < at(middle))
                last = middle;
            else
                first = middle + 1;
        }
        return first;
    }

public:
    template <OrderedBinary64Read Read, class Admit>
    std::size_t operator()(std::size_t count,
                           double target,
                           const Read& read,
                           const Admit& admit,
                           bool firstExcluded) const {
        if (!count)
            return 0;
        const auto at = [&](std::size_t index) {
            admit();
            return read(index);
        };
        // Four speculative reads cannot improve a binary search of at most
        // seven values. An excluded first value preserves the lower midpoint
        // convention of its original bracket, without reading it again.
        if (count <= 7)
            return binary(firstExcluded ? 1U : 0U, count, target, at, firstExcluded);
        const auto first = at(0);
        if (target < first)
            return 0;
        const auto last = at(count - 1);
        if (!(target < last))
            return count;
        if (const auto candidate = prediction(count, target, first, last)) {
            const double low = *candidate == 1 ? first : at(*candidate - 1);
            const double high = *candidate + 1 == count ? last : at(*candidate);
            if (!(target < low) && target < high)
                return *candidate;
        }
        return binary(1, count - 1, target, at, firstExcluded);
    }
};
} // namespace rgn::framework_detail

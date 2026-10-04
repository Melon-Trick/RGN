#pragma once
#include <rgn/planning/coordination/contact_ranges/full_range.h>
#include <rgn/planning/coordination/contact_ranges/overlap_window.h>

#include <algorithm>
#include <compare>
#include <cstddef>
#include <iostream>
#include <stdexcept>
namespace cbs_test::contact_range {
using namespace rgn::coordination_detail;
struct Range {
    std::size_t first{}, last{};
    bool waiting{};
    bool leaf() const {
        return waiting || last - first == 1;
    }
    Range left() const {
        return {first, first + (last - first) / 2, false};
    }
    Range right() const {
        return {first + (last - first) / 2, last, false};
    }
    auto operator<=>(const Range&) const = default;
};
template <class Reduction>
void verifyPolicy(std::size_t& cases, std::size_t& refusals) {
    for (std::size_t size : {1U, 2U, 3U, 7U, 16U, 31U, 64U})
        for (double scale : {.001, 1., 1000.})
            for (double origin : {0., 1024.})
                for (bool held : {false, true})
                    for (std::size_t i = 0; i < size; ++i)
                        for (std::size_t j = i + 1; j <= size; ++j) {
                            const auto seconds = [&](std::size_t point) {
                                return origin + scale * double(point) * double(point)
                                       + (held && point == size ? 100. * scale : 0.);
                            };
                            const double begin =
                                             origin + scale * (double(i) + .25) * (double(i) + .25),
                                         end =
                                             origin + scale * (double(j) - .25) * (double(j) - .25);
                            const Range initial{0, size, false};
                            std::size_t work{};
                            const auto endpoint = [&](Range range, bool finish) {
                                return seconds(finish ? range.last : range.first);
                            };
                            const auto expand = [&] { ++work; };
                            const Reduction reduction;
                            static_assert(ReservationContactRangeReduction<Reduction,
                                                                           Range,
                                                                           decltype(endpoint),
                                                                           decltype(expand)>);
                            const auto result = reduction(initial, begin, end, endpoint, expand);
                            if (initial != Range{0, size, false} || result.first > result.last
                                || result.first >= size || result.last > size || work > 6)
                                throw std::runtime_error("range reduction corrupted input, range "
                                                         "identity or logarithmic budget");
                            for (std::size_t leaf = 0; leaf < size; ++leaf)
                                if (seconds(leaf + 1) > begin && seconds(leaf) < end
                                    && (leaf < result.first || leaf >= result.last))
                                    throw std::runtime_error(
                                        "range reduction removed a temporally overlapping segment");
                            for (std::size_t limit : {0U, 1U, 3U}) {
                                std::size_t paid{};
                                bool refused = false;
                                const auto bounded = [&] {
                                    if (paid == limit)
                                        throw std::runtime_error("quota");
                                    ++paid;
                                };
                                try {
                                    if (reduction(initial, begin, end, endpoint, bounded) != result)
                                        throw std::logic_error("bounded reduction changed result");
                                } catch (const std::runtime_error&) {
                                    refused = true;
                                }
                                if (refused != (work > limit) || paid != std::min(work, limit)
                                    || initial != Range{0, size, false})
                                    throw std::logic_error("range descent crossed admission or "
                                                           "mutated borrowed state");
                                if (refused)
                                    ++refusals;
                            }
                            ++cases;
                        }
    const Range waiting{0, 0, true};
    const auto forbiddenEndpoint = [](Range, bool) -> double {
        throw std::logic_error("wait range queried children");
    };
    const auto forbiddenCharge = [] { throw std::logic_error("wait range charged a descent"); };
    if (Reduction{}(waiting, 0., 1., forbiddenEndpoint, forbiddenCharge) != waiting)
        throw std::runtime_error("waiting range changed");
}

inline void verify() {
    std::size_t cases{}, refusals{};
    verifyPolicy<ReservationFullContactRange>(cases, refusals);
    verifyPolicy<ReservationOverlapContactRange>(cases, refusals);
    if (cases != 66000)
        throw std::runtime_error("range port matrix incomplete");
    std::cout << "range_port_cases=" << cases << " refused_descents=" << refusals << '\n';
}
} // namespace cbs_test::contact_range

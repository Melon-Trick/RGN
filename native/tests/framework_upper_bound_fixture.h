#pragma once
#include <rgn/framework/ordering/upper_bound.h>

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <vector>

namespace rgn_test::ordered_upper_bound {
struct Interrupted {};
struct ReaderFailed {};
inline std::size_t reference(const std::vector<double>& values, double target) {
    std::size_t i{};
    while (i < values.size() && !(target < values[i]))
        ++i;
    return i;
}
inline void one(const std::vector<double>& values, double target) {
    std::size_t work{}, reads{};
    const auto read = [&](std::size_t i) {
        if (i >= values.size())
            throw std::runtime_error("lookup read outside admitted range");
        ++reads;
        return values[i];
    };
    const auto result =
        rgn::framework_detail::orderedUpperBound(values.size(), target, read, [&] { ++work; });
    if (result != reference(values, target) || reads != work
        || work > std::size_t{4} + static_cast<std::size_t>(std::bit_width(values.size())))
        throw std::runtime_error("exact upper bound or charged-read complexity changed");
    if (!values.empty() && !(target < values.front())) {
        work = reads = 0;
        const auto excluded = rgn::framework_detail::orderedUpperBound(
            values.size(), target, read, [&] { ++work; }, true);
        if (excluded != result || work != reads)
            throw std::runtime_error("excluded prefix changed the exact upper bound");
    }
}
struct Models {
    std::uint32_t seed = 791723;
    std::uint32_t next() {
        seed = seed * 1664525U + 1013904223U;
        return seed;
    }
};
inline void model(Models& random, unsigned trial) {
    const auto count = std::size_t(random.next() % 1025);
    std::vector<double> values(count);
    const double origin = trial % 7 == 0 ? 0x1p45 : -32.;
    double current = origin;
    for (std::size_t i = 0; i < count; ++i) {
        current += trial % 3 == 0 ? 1. / 64. : double(random.next() % 17) / 256.;
        values[i] = current;
    }
    if (count && trial % 13 == 0) {
        values.front() = -std::numeric_limits<double>::infinity();
        values.back() = std::numeric_limits<double>::infinity();
    }
    const double target = origin + double(random.next() % 8193) / 256.;
    one(values, target);
    if (count) {
        one(values, values[random.next() % count]);
        one(values, values.front() - 1.);
    }
}
inline void corpus() {
    Models random;
    for (unsigned n = 0; n < 32768; ++n)
        model(random, n);
    const auto maximum = std::numeric_limits<double>::max();
    const std::vector<double> extremes{-maximum, -1., 0., 1., maximum};
    for (double target : {-maximum, -1., 0., 1., maximum, std::numeric_limits<double>::quiet_NaN()})
        one(extremes, target);
    one({}, 0.);
    one({1.}, 1.);
    one({1., 1., 1.}, 1.);
    one({1., 1., 1.}, 0.);
    std::cout << "upper_bound_models=32768 linear_oracle=passed extremes=10\n";
}
inline void cancellation() {
    const std::vector<double> values{0., 0., .01, .7, 1., 3., 100.};
    const auto read = [&](std::size_t i) { return values.at(i); };
    std::size_t total{};
    static_cast<void>(
        rgn::framework_detail::orderedUpperBound(values.size(), .9, read, [&] { ++total; }));
    for (std::size_t limit = 0; limit < total; ++limit) {
        std::size_t work{};
        bool stopped{};
        try {
            static_cast<void>(
                rgn::framework_detail::orderedUpperBound(values.size(), .9, read, [&] {
                    if (work == limit)
                        throw Interrupted{};
                    ++work;
                }));
        } catch (const Interrupted&) {
            stopped = true;
        }
        if (!stopped || work != limit)
            throw std::runtime_error("lookup ignored control admission");
    }
    bool escaped{};
    try {
        static_cast<void>(rgn::framework_detail::orderedUpperBound(
            values.size(), .9, [](std::size_t) -> double { throw ReaderFailed{}; }, [] {}));
    } catch (const ReaderFailed&) {
        escaped = true;
    }
    if (!escaped)
        throw std::runtime_error("lookup swallowed borrowed-reader exception");
    std::cout << "upper_bound_control_prefixes=" << total << " reader_exception=propagated\n";
}
inline void uniform() {
    const std::vector<double> values = [] {
        std::vector<double> result(1024);
        for (std::size_t i = 0; i < result.size(); ++i)
            result[i] = double(i) / 64.;
        return result;
    }();
    std::size_t oldWork{}, newWork{};
    const double target = 7.001;
    const auto before =
        std::upper_bound(values.begin(), values.end(), target, [&](double query, double value) {
            ++oldWork;
            return query < value;
        });
    const auto after = rgn::framework_detail::orderedUpperBound(
        values.size(), target, [&](std::size_t i) { return values[i]; }, [&] { ++newWork; });
    if (after != std::size_t(before - values.begin()) || newWork >= oldWork)
        throw std::runtime_error(
            "regular-clock lookup did not avoid repeated timestamp inspections");
    std::cout << "uniform_read_before=" << oldWork << " after=" << newWork << '\n';
}
inline void largeVirtualRange() {
    if constexpr (sizeof(std::size_t) >= 8) {
        const auto count = std::numeric_limits<std::size_t>::max();
        std::size_t work{}, reads{};
        const auto read = [&](std::size_t index) {
            if (index >= count)
                throw std::runtime_error("virtual lookup outside range");
            ++reads;
            const auto bucket = index / 2;
            return double(bucket);
        };
        const auto result =
            rgn::framework_detail::orderedUpperBound(count, 1., read, [&] { ++work; });
        if (result != 4 || work != reads || work > 66)
            throw std::runtime_error("virtual lookup overflow or work bound");
    }
}
struct ObservedLookup {
    std::size_t* calls;
    template <class Read, class Admit>
    std::size_t operator()(std::size_t count,
                           double target,
                           const Read& read,
                           const Admit& admit,
                           bool firstExcluded) const {
        ++*calls;
        return rgn::framework_detail::GuardedInterpolationUpperBound{}(
            count, target, read, admit, firstExcluded);
    }
};
inline void composition() {
    std::size_t calls{};
    const auto read = [](std::size_t index) { return double(index); };
    const auto admit = [] {};
    const ObservedLookup lookup{&calls};
    static_assert(rgn::framework_detail::
                      OrderedBinary64UpperBound<ObservedLookup, decltype(read), decltype(admit)>);
    if (rgn::framework_detail::orderedUpperBound(100, 17., read, admit, false, lookup) != 18
        || calls != 1)
        throw std::runtime_error("lookup bypassed borrowed strategy composition");
}
// Historical compact tree timestamp comparisons for an excluded first value.
inline std::size_t packedWork(const std::vector<double>& values, double target) {
    std::size_t first{}, last = values.size(), work{};
    while (last - first > 1) {
        const auto middle = first + (last - first) / 2;
        ++work;
        if (target < values[middle])
            last = middle;
        else
            first = middle;
    }
    return work;
}
inline std::size_t small(const std::vector<double>& values, double target) {
    const auto read = [&](std::size_t index) { return values.at(index); };
    std::size_t before{}, after{};
    const auto old =
        std::upper_bound(values.begin(), values.end(), target, [&](double query, double value) {
            ++before;
            return query < value;
        });
    const auto current =
        rgn::framework_detail::orderedUpperBound(values.size(), target, read, [&] { ++after; });
    if (current != std::size_t(old - values.begin()) || before != after)
        throw std::runtime_error("small lookup changed its historical cursor charge");
    if (target < values.front())
        return 1;
    after = 0;
    const auto excluded = rgn::framework_detail::orderedUpperBound(
        values.size(), target, read, [&] { ++after; }, true);
    if (excluded != current || after != packedWork(values, target))
        throw std::runtime_error("small lookup changed its historical packed bracket charge");
    return 2;
}
inline void smallBounds() {
    std::size_t queries{};
    for (std::size_t count = 1; count <= 7; ++count) {
        std::vector<double> values(count);
        for (std::size_t i = 0; i < count; ++i)
            values[i] = double(i >> 1U);
        for (double target : {-1., 0., .125, .5, 1., 2.5, 3., 6., 10.})
            queries += small(values, target);
    }
    if (queries != 119)
        throw std::runtime_error("small lookup charge corpus incomplete");
    std::cout << "small_bound_queries=119 historical_work=identical\n";
}
inline void verify() {
    corpus();
    cancellation();
    uniform();
    largeVirtualRange();
    composition();
    smallBounds();
    std::cout << "upper_bound_virtual_max=passed borrowed_composition=passed\n";
}
} // namespace rgn_test::ordered_upper_bound

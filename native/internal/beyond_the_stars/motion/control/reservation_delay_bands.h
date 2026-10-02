#pragma once

#include <beyond_the_stars/motion/control/reservation_candidate_view.h>
#include <beyond_the_stars/planning/core/query_failure.h>

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory_resource>
#include <optional>
#include <span>
#include <vector>

namespace beyond_the_stars::coordination_detail {
// A fixed-route domain is a finite set of integer departure ticks. A certified band
// excludes relative departures, without fixing either member's absolute departure.
class ReservationDelayBands {
public:
    using Bound = std::int64_t;
    struct Band {
        std::size_t first{}, second{};
        Bound lower{}, upper{};
        std::size_t firstRoute{}, secondRoute{};
    };
    ReservationDelayBands(std::size_t count, std::size_t maximum, std::pmr::memory_resource* memory)
        : count_(count), maximum_(maximum <= maximumBound ? static_cast<Bound>(maximum) : 0),
          bands_(memory) {}

    // Receives schedules already validated by the common candidate boundary: at least
    // two finite, strictly ordered points and finite positive departure quantum.
    template <class Expand>
    static bool supported(motion_detail::ReservationCandidateView agents,
                          std::size_t maximum,
                          double quantum,
                          double horizon,
                          double seconds,
                          const Expand& expand) {
        if (maximum > maximumBound)
            return false;
        int gridExponent = 1024;
        double magnitude = std::max(std::abs(horizon), std::abs(seconds));
        const auto inspect = [&](double value) {
            if (value == 0)
                return;
            const auto bits = std::bit_cast<std::uint64_t>(std::abs(value));
            const auto exponent = (bits >> 52U) & 2047U;
            const auto fraction = bits & ((std::uint64_t{1} << 52U) - 1);
            const auto mantissa = fraction | (exponent ? std::uint64_t{1} << 52U : 0);
            const int power = (exponent ? static_cast<int>(exponent) - 1023 - 52 : -1074)
                              + std::countr_zero(mantissa);
            gridExponent = std::min(gridExponent, power);
            magnitude = std::max(magnitude, std::abs(value));
        };
        inspect(quantum);
        inspect(horizon);
        inspect(seconds);
        for (std::size_t agent = 0; agent < agents.size(); ++agent) {
            expand();
            const auto routes = agents.routes(agent);
            if (routes.empty() || routes.size() > 64)
                return false;
            for (const auto& route : routes) {
                const auto& points = route.schedule.points;
                if (points.front().seconds != seconds
                    || points.back().position != points[points.size() - 2].position)
                    return false;
                for (const auto& point : points) {
                    expand();
                    inspect(point.seconds);
                }
            }
        }
        // The dyadic lattice makes shifted timestamps and their differences exact.
        // Normalization removes only a common initial hold at separated starts.
        // The unchanged horizon only extends an already stationary final hold.
        // This proves conflict existence, not a bitwise translated contact time.
        const int countExponent =
            agents.size() > 1 ? static_cast<int>(std::bit_width(agents.size() - 1)) : 0;
        const double scaled = std::ldexp(magnitude, 2 - gridExponent + countExponent);
        return std::isfinite(scaled) && scaled <= 0x1p52;
    }

    void initialize(std::pmr::vector<Bound>& bounds) const {
        if (count_ == 0 || count_ > std::numeric_limits<std::size_t>::max() / count_
            || count_ * count_ > std::numeric_limits<std::size_t>::max() / sizeof(Bound))
            throw query_detail::QueryFailure(PathStatus::budgetExceeded);
        bounds.assign(count_ * count_, -maximum_);
        for (std::size_t agent = 0; agent < count_; ++agent)
            bounds[agent * count_ + agent] = 0;
    }

    template <class Conflict, class Expand>
    std::optional<Band> certify(std::size_t first,
                                std::size_t second,
                                Bound relative,
                                const Conflict& conflict,
                                const Expand& expand,
                                std::size_t firstRoute = 0,
                                std::size_t secondRoute = 0) {
        for (const auto& band : bands_) {
            expand();
            if (band.first == first && band.second == second && band.firstRoute == firstRoute
                && band.secondRoute == secondRoute && band.lower <= relative
                && relative <= band.upper)
                return band;
        }
        // Every examined tick uses the unchanged, charged continuous collision oracle.
        // A violated invariant asks the orchestrator to restart the complete general domain.
        if (!conflict(first, second, relative))
            return {};
        Band result{first, second, relative, relative, firstRoute, secondRoute};
        while (result.lower > -maximum_ && conflict(first, second, result.lower - 1))
            --result.lower;
        while (result.upper < maximum_ && conflict(first, second, result.upper + 1))
            ++result.upper;
        bands_.push_back(result);
        return result;
    }

    template <class Expand>
    bool
    constrain(std::span<Bound> bounds, const Band& band, bool lower, const Expand& expand) const {
        expand();
        const auto from = lower ? band.first : band.second;
        const auto to = lower ? band.second : band.first;
        const auto gap = lower ? 1 - band.lower : band.upper + 1;
        if (gap <= bounds[from * count_ + to])
            return true;
        if (gap > maximum_ || gap + bounds[to * count_ + from] > 0)
            return false;
        // The parent is already closed. Every new longest path uses the new edge
        // at most once, since its only possible new cycle has non-positive weight.
        // Distances into `from` and out of `to` therefore remain unchanged in place.
        for (std::size_t first = 0; first < count_; ++first)
            for (std::size_t last = 0; last < count_; ++last) {
                expand();
                const auto bound = bounds[first * count_ + from] + gap + bounds[to * count_ + last];
                if (bound > maximum_)
                    return false;
                auto& value = bounds[first * count_ + last];
                value = std::max(value, bound);
            }
        return true;
    }

    template <class Tick, class Raise, class Expand>
    bool propagate(std::span<Bound> bounds,
                   const Tick& tick,
                   const Raise& raise,
                   const Expand& expand) const {
        for (const auto bound : bounds)
            if (bound > maximum_)
                return false;
        bool changed = true;
        while (changed) {
            changed = false;
            for (std::size_t to = 0; to < count_; ++to) {
                auto minimum = static_cast<Bound>(tick(to));
                for (std::size_t from = 0; from < count_; ++from) {
                    expand();
                    minimum = std::max(minimum,
                                       static_cast<Bound>(tick(from)) + bounds[from * count_ + to]);
                }
                if (minimum > maximum_)
                    return false;
                if (minimum > static_cast<Bound>(tick(to))) {
                    if (!raise(to, static_cast<std::size_t>(minimum)))
                        return false;
                    changed = true;
                }
            }
        }
        return true;
    }

private:
    static constexpr auto maximumBound =
        static_cast<std::size_t>(std::numeric_limits<Bound>::max() / 4);
    std::size_t count_;
    Bound maximum_;
    std::pmr::vector<Band> bands_;
};
} // namespace beyond_the_stars::coordination_detail

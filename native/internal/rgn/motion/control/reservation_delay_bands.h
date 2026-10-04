#pragma once
#include <rgn/motion/control/cbs/difference_constraint_admission.h>
#include <rgn/motion/control/difference_bounds/dense.h>
#include <rgn/motion/control/reservation_candidate_view.h>
#include <rgn/motion/control/reservation_difference_constraint_contract.h>
#include <rgn/planning/core/query_failure.h>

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

namespace rgn::coordination_detail {
// A fixed-route domain is a finite set of integer departure ticks. A certified band
// excludes relative departures, without fixing either member's absolute departure.
class ReservationDelayBands {
public:
    using Bound = ReservationDifferenceBound;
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
        initialize(bounds, ReservationDenseDifferenceBoundsLayout{});
    }
    template <ReservationDifferenceBoundsLayout Layout>
    void initialize(std::pmr::vector<typename Layout::Storage>& bounds,
                    const Layout& layout) const {
        const auto extent = layout.extent(count_);
        if (count_ == 0 || !layout.supports(static_cast<std::size_t>(maximum_)) || !extent
            || *extent > std::numeric_limits<std::size_t>::max() / sizeof(typename Layout::Storage))
            throw query_detail::QueryFailure(PathStatus::budgetExceeded);
        bounds.assign(*extent, static_cast<typename Layout::Storage>(-maximum_));
        const auto view = layout.view(bounds, count_);
        for (std::size_t agent = 0; agent < count_; ++agent)
            view.set(agent, agent, 0);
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
        return constrain(ReservationDenseDifferenceBoundsView(bounds, count_), band, lower, expand);
    }
    template <ReservationDifferenceBoundsView View, class Expand>
    bool constrain(View bounds, const Band& band, bool lower, const Expand& expand) const {
        return constrainAdmitted(bounds, admitConstraint(bounds, band, lower, expand), expand);
    }
    template <ReservationDifferenceBoundsReadView View,
              class Expand,
              class Admission = CbsDefaultDifferenceConstraintAdmission>
    ReservationPreparedDifferenceConstraint admitConstraint(View bounds,
                                                            const Band& band,
                                                            bool lower,
                                                            const Expand& expand,
                                                            const Admission& admission = {}) const {
        static_assert(ReservationDifferenceConstraintAdmission<Admission, View>);
        expand();
        const ReservationDifferenceEdge edge{lower ? band.first : band.second,
                                             lower ? band.second : band.first,
                                             lower ? 1 - band.lower : band.upper + 1};
        return admission(bounds, edge, maximum_);
    }
    template <ReservationDifferenceBoundsView View, class Expand>
    bool constrainAdmitted(View bounds,
                           const ReservationPreparedDifferenceConstraint& prepared,
                           const Expand& expand) const {
        using Status = ReservationDifferenceConstraintStatus;
        if (prepared.status == Status::redundant)
            return true;
        if (prepared.status == Status::contradiction)
            return false;
        const auto [from, to, gap] = prepared.edge;
        // The parent is already closed. Every new longest path uses the new edge
        // at most once, since its only possible new cycle has non-positive weight.
        // Distances into `from` and out of `to` therefore remain unchanged in place.
        for (std::size_t first = 0; first < count_; ++first)
            for (std::size_t last = 0; last < count_; ++last) {
                expand();
                const auto bound = bounds.get(first, from) + gap + bounds.get(to, last);
                if (bound > maximum_)
                    return false;
                bounds.set(first, last, std::max(bounds.get(first, last), bound));
            }
        return true;
    }

    template <class Tick, class Raise, class Expand>
    bool propagate(std::span<Bound> bounds,
                   const Tick& tick,
                   const Raise& raise,
                   const Expand& expand) const {
        return propagate(ReservationDenseDifferenceBoundsView(bounds, count_), tick, raise, expand);
    }
    template <ReservationDifferenceBoundsView View, class Tick, class Raise, class Expand>
    bool propagate(View bounds, const Tick& tick, const Raise& raise, const Expand& expand) const {
        for (const auto bound : bounds.values())
            if (bound > maximum_)
                return false;
        bool changed = true;
        while (changed) {
            changed = false;
            for (std::size_t to = 0; to < count_; ++to) {
                auto minimum = static_cast<Bound>(tick(to));
                for (std::size_t from = 0; from < count_; ++from) {
                    expand();
                    minimum =
                        std::max(minimum, static_cast<Bound>(tick(from)) + bounds.get(from, to));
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
} // namespace rgn::coordination_detail

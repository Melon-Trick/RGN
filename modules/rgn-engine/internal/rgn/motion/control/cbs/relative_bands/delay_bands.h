#pragma once
#include <rgn/motion/control/cbs/band_certification.h>
#include <rgn/motion/control/cbs/difference_bounds/closed_departure_propagation.h>
#include <rgn/motion/control/cbs/difference_bounds/constraint_contract.h>
#include <rgn/motion/control/cbs/difference_bounds/dense.h>
#include <rgn/motion/control/cbs/difference_bounds/dense_edge_closure.h>
#include <rgn/motion/control/cbs/difference_bounds/seeded_propagation.h>
#include <rgn/motion/control/cbs/difference_constraint_admission.h>
#include <rgn/motion/control/cbs/lattice_relative_time_admission.h>
#include <rgn/motion/control/cbs/relative_bands/contract.h>
#include <rgn/motion/control/reservation/candidate_view.h>
#include <rgn/planning/core/query_failure.h>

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
    using Band = ReservationRelativeDelayBand;
    ReservationDelayBands(std::size_t count, std::size_t maximum, std::pmr::memory_resource* memory)
        : count_(count), maximum_(maximum <= maximumBound ? static_cast<Bound>(maximum) : 0),
          bands_(memory) {}

    template <class Expand>
    static bool supported(motion_detail::ReservationCandidateView agents,
                          std::size_t maximum,
                          double quantum,
                          double horizon,
                          double seconds,
                          const Expand& expand) {
        return admit(agents, maximum, quantum, horizon, seconds, expand).has_value();
    }
    template <class Expand, class Admission = CbsLatticeRelativeTimeAdmission>
    static std::optional<CbsRelativeTimeCertificate>
    admit(motion_detail::ReservationCandidateView agents,
          std::size_t maximum,
          double quantum,
          double horizon,
          double seconds,
          const Expand& expand,
          const Admission& admission = {}) {
        static_assert(CbsRelativeTimeAdmission<Admission, Expand>);
        return admission({agents, maximum, maximumBound, quantum, horizon, seconds}, expand);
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

    template <class Conflict,
              class Expand,
              class Certification = CbsDefaultRelativeBandCertification>
    std::optional<Band> certify(std::size_t first,
                                std::size_t second,
                                Bound relative,
                                const Conflict& conflict,
                                const Expand& expand,
                                std::size_t firstRoute = 0,
                                std::size_t secondRoute = 0,
                                const Certification& certification = {}) {
        static_assert(ReservationRelativeBandCertification<Certification, Conflict, Expand>);
        const auto result = certification(
            std::span<const Band>(bands_),
            ReservationRelativeBandQuery{first, second, relative, firstRoute, secondRoute},
            maximum_,
            conflict,
            expand);
        if (!result)
            return {};
        if (!result->cached)
            bands_.push_back(result->band);
        return result->band;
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
    template <ReservationDifferenceBoundsView View,
              class Expand,
              class Closure = ReservationDenseEdgeClosure>
    bool constrainAdmitted(View bounds,
                           const ReservationPreparedDifferenceConstraint& prepared,
                           const Expand& expand,
                           const Closure& closure = {}) const {
        static_assert(ReservationDifferenceEdgeClosure<Closure, View, Expand>);
        return closure(bounds, count_, maximum_, prepared, expand);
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
        const ReservationClosedDeparturePropagation propagation;
        static_assert(ReservationDifferenceDeparturePropagation<decltype(propagation),
                                                                View,
                                                                Tick,
                                                                Raise,
                                                                Expand>);
        return propagation(bounds, count_, maximum_, tick, raise, expand);
    }

    template <ReservationDifferenceBoundsReadView View,
              class Tick,
              class Raise,
              class Expand,
              class Propagation = ReservationSeededClosedPropagation>
    bool propagateAfterConstraint(View bounds,
                                  ReservationPreparedDifferenceConstraint prepared,
                                  const Tick& tick,
                                  const Raise& raise,
                                  const Expand& expand,
                                  const Propagation& propagation = {}) const {
        static_assert(
            ReservationSeededDeparturePropagation<Propagation, View, Tick, Raise, Expand>);
        return propagation(bounds, count_, maximum_, prepared, tick, raise, expand);
    }

private:
    static constexpr auto maximumBound =
        static_cast<std::size_t>(std::numeric_limits<Bound>::max() / 4);
    std::size_t count_;
    Bound maximum_;
    std::pmr::vector<Band> bands_;
};
} // namespace rgn::coordination_detail

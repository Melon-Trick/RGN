#pragma once
#include <rgn/motion/control/cbs/difference_constraint_admission.h>
#include <rgn/motion/control/cbs/difference_bounds/bounded_int16.h>
#include <rgn/motion/control/cbs/difference_bounds/dense.h>
#include <rgn/motion/control/cbs/difference_bounds/zero_diagonal.h>
#include <rgn/motion/control/cbs/relative_bands/delay_bands.h>
#include <rgn/motion/control/cbs/difference_bounds/bounds_contract.h>
#include <rgn/motion/control/cbs/difference_bounds/constraint_contract.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_failure.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <iostream>
#include <limits>
#include <memory_resource>
#include <stdexcept>
#include <vector>
namespace cbs_test::constraint_admission {
using Bound = rgn::coordination_detail::ReservationDifferenceBound;
using Bands = rgn::coordination_detail::ReservationDelayBands;
using Status = rgn::coordination_detail::ReservationDifferenceConstraintStatus;
struct ForwardAdmission {
    template <rgn::coordination_detail::ReservationDifferenceBoundsReadView View>
    rgn::coordination_detail::ReservationPreparedDifferenceConstraint operator()(
        View view, rgn::coordination_detail::ReservationDifferenceEdge edge, Bound maximum) const {
        return rgn::coordination_detail::CbsDefaultDifferenceConstraintAdmission{}(
            view, edge, maximum);
    }
};
struct Trace {
    std::size_t work{};
    bool accepted{}, refused{};
};
template <class Function>
Trace trace(const Function& function, std::size_t quota, rgn::PathStatus status) {
    Trace result;
    try {
        result.accepted = function([&] {
            if (result.work == quota)
                throw rgn::query_detail::QueryFailure(status);
            ++result.work;
        });
    } catch (const rgn::query_detail::QueryFailure& e) {
        if (e.status != status)
            throw;
        result.refused = true;
    }
    return result;
}
template <class Layout>
void parentMatrix(std::pmr::vector<typename Layout::Storage>& parent,
                  const Layout& layout,
                  std::size_t count,
                  std::size_t cap,
                  std::size_t pattern) {
    Bands bands(count, cap, std::pmr::get_default_resource());
    bands.initialize(parent, layout);
    const auto view = layout.view(parent, count);
    if (pattern == 0)
        return;
    for (std::size_t from = 0; from < count; ++from)
        for (std::size_t to = 0; to < count; ++to)
            view.set(from,
                     to,
                     pattern == 1 ? 0
                                  : static_cast<Bound>(to % cap) - static_cast<Bound>(from % cap));
}
template <class View>
void sameMatrix(View first, View second, std::size_t count) {
    for (std::size_t a = 0; a < count; ++a)
        for (std::size_t b = 0; b < count; ++b)
            if (first.get(a, b) != second.get(a, b))
                throw std::runtime_error(
                    "prepared constraint changed partial/final logical matrix");
}
template <class Kernel, class Layout, class Policy>
void compare(const Layout& layout,
             const Policy& policy,
             std::size_t count,
             std::size_t cap,
             std::size_t pattern,
             Bound gap,
             bool lower,
             std::size_t quota,
             rgn::PathStatus status) {
    std::pmr::vector<typename Layout::Storage> parent;
    parentMatrix(parent, layout, count, cap, pattern);
    const auto saved = parent;
    const auto read = layout.readView(parent, count);
    static_assert(rgn::coordination_detail::ReservationDifferenceBoundsReadView<decltype(read)>);
    static_assert(!rgn::coordination_detail::ReservationDifferenceBoundsView<decltype(read)>);
    static_assert(
        rgn::coordination_detail::ReservationDifferenceConstraintAdmission<Policy, decltype(read)>);
    if (read.values().data() != parent.data())
        throw std::runtime_error("immutable read view copied or changed physical storage");
    const Bands::Band band = lower ? Bands::Band{0, count - 1, 1 - gap, 1 - gap}
                                   : Bands::Band{count - 1, 0, gap - 1, gap - 1};
    auto legacyValues = parent, phasedValues = parent;
    const auto legacyView = layout.view(legacyValues, count),
               phasedView = layout.view(phasedValues, count);
    Kernel legacy(count, cap, std::pmr::get_default_resource());
    Bands phased(count, cap, std::pmr::get_default_resource());
    const auto old =
        trace([&](const auto& expand) { return legacy.constrain(legacyView, band, lower, expand); },
              quota,
              status);
    const auto current = trace(
        [&](const auto& expand) {
            const auto admitted = phased.admitConstraint(read, band, lower, expand, policy);
            return phased.constrainAdmitted(phasedView, admitted, expand);
        },
        quota,
        status);
    if (old.work != current.work || old.accepted != current.accepted
        || old.refused != current.refused || parent != saved)
        throw std::runtime_error(
            "prepared admission changed paid prefix/result or mutated the parent");
    sameMatrix(legacyView, phasedView, count);
}
struct Campaign {
    std::size_t cases{}, prefixes{};
};
template <class Kernel, class Layout, class Policy>
void sample(const Layout& layout,
            const Policy& policy,
            std::size_t count,
            std::size_t cap,
            Campaign& campaign) {
    if (!layout.supports(cap))
        return;
    const auto maximum = static_cast<Bound>(cap);
    for (std::size_t pattern : {0U, 1U, 2U})
        for (Bound gap :
             {-maximum, -maximum + 1, Bound{0}, Bound{1}, maximum - 1, maximum, maximum + 1})
            for (bool lower : {false, true}) {
                compare<Kernel>(layout,
                                policy,
                                count,
                                cap,
                                pattern,
                                gap,
                                lower,
                                std::numeric_limits<std::size_t>::max(),
                                rgn::PathStatus::budgetExceeded);
                ++campaign.cases;
                for (std::size_t quota : {0U, 1U, 3U, 7U})
                    for (auto status :
                         {rgn::PathStatus::budgetExceeded, rgn::PathStatus::cancelled}) {
                        compare<Kernel>(
                            layout, policy, count, cap, pattern, gap, lower, quota, status);
                        ++campaign.prefixes;
                    }
            }
}
template <class Kernel, class Policy>
void suite(const Policy& policy) {
    Campaign campaign;
    for (std::size_t count : {1U, 2U, 3U, 8U, 24U, 64U})
        for (std::size_t cap : {std::size_t{7},
                                std::size_t{32767},
                                std::size_t{32768},
                                static_cast<std::size_t>(std::numeric_limits<Bound>::max() / 4)}) {
            sample<Kernel>(rgn::coordination_detail::ReservationDenseDifferenceBoundsLayout{},
                           policy,
                           count,
                           cap,
                           campaign);
            sample<Kernel>(
                rgn::coordination_detail::ReservationZeroDiagonalDifferenceBoundsLayout{},
                policy,
                count,
                cap,
                campaign);
            sample<Kernel>(
                rgn::coordination_detail::ReservationBoundedInt16DifferenceBoundsLayout{},
                policy,
                count,
                cap,
                campaign);
        }
    if (campaign.cases != 2520 || campaign.prefixes != 20160)
        throw std::runtime_error("constraint admission finite/numeric/prefix coverage incomplete");
    std::cout << "constraint_admission_cases=" << campaign.cases
              << " paid_prefixes=" << campaign.prefixes << '\n';
}
inline void substitutions() {
    suite<Bands>(rgn::coordination_detail::CbsDefaultDifferenceConstraintAdmission{});
    suite<Bands>(ForwardAdmission{});
}
} // namespace cbs_test::constraint_admission

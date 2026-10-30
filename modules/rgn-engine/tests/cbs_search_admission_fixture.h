#pragma once

#include <rgn/motion/control/cbs/arrival_objective.h>
#include <rgn/motion/control/cbs/execution_admission.h>
#include <rgn/motion/control/cbs/point_admission.h>

#include <array>
#include <atomic>
#include <chrono>
#include <limits>
#include <memory>
#include <stdexcept>

namespace cbs_test {
static_assert(
    rgn::coordination_detail::CbsWorkAdmission<rgn::coordination_detail::CbsExecutionAdmission>);
static_assert(
    rgn::coordination_detail::CbsArrivalObjective<rgn::coordination_detail::CbsArrivalCost>);
static_assert(
    rgn::coordination_detail::CbsNodeAdmission<rgn::coordination_detail::CbsPointAdmission>);
static_assert(!rgn::coordination_detail::CbsWorkAdmission<decltype([] { return true; })>);
static_assert(
    !rgn::coordination_detail::CbsArrivalObjective<
        decltype([](std::size_t, rgn::motion_detail::ReservationDepartureOption) { return 1; })>);
static_assert(rgn::coordination_detail::CbsPairConflictOracle<
              decltype([](std::size_t,
                          rgn::motion_detail::ReservationDepartureOption,
                          std::size_t,
                          rgn::motion_detail::ReservationDepartureOption) { return false; })>);
static_assert(!rgn::coordination_detail::CbsPairConflictOracle<
              decltype([](std::size_t,
                          rgn::motion_detail::ReservationDepartureOption,
                          std::size_t,
                          rgn::motion_detail::ReservationDepartureOption) { return 1; })>);

template <class Operation>
inline void searchAdmissionRefuses(const Operation& operation, rgn::PathStatus expected) {
    try {
        operation();
    } catch (const rgn::query_detail::QueryFailure& failure) {
        if (failure.status == expected)
            return;
        throw std::runtime_error("search admission changed refusal precedence");
    }
    throw std::runtime_error("search admission accepted a refused operation");
}

inline void searchWorkAdmission() {
    using namespace rgn;
    QueryControl control;
    NavigationReservationCbsSettings settings;
    settings.maximumExpansions = 2;
    std::size_t work{}, polls{};
    PathStatus hostStatus = PathStatus::success;
    const std::function<PathStatus()> host = [&] {
        ++polls;
        return hostStatus;
    };
    const coordination_detail::CbsExecutionAdmission admission(control, settings, host, work);
    const auto cancellation = std::make_shared<std::atomic_bool>(true);
    settings.execution.cancellationFlag = cancellation;
    control.deadline = std::chrono::steady_clock::time_point::min();
    hostStatus = PathStatus::budgetExceeded;
    searchAdmissionRefuses(admission, PathStatus::cancelled);
    cancellation->store(false);
    searchAdmissionRefuses(admission, PathStatus::timedOut);
    if (work != 0 || polls != 0)
        throw std::runtime_error("interruption charged work or polled the host");
    control.deadline = std::chrono::steady_clock::time_point::max();
    searchAdmissionRefuses(admission, PathStatus::budgetExceeded);
    hostStatus = PathStatus::success;
    admission();
    admission();
    searchAdmissionRefuses(admission, PathStatus::budgetExceeded);
    if (work != 2 || polls != 4)
        throw std::runtime_error("work quota lost its host polling or charge order");
    hostStatus = PathStatus::cancelled;
    searchAdmissionRefuses(admission, PathStatus::cancelled);
    settings.maximumExpansions = std::numeric_limits<std::size_t>::max();
    work = settings.maximumExpansions;
    hostStatus = PathStatus::success;
    searchAdmissionRefuses(admission, PathStatus::budgetExceeded);
    if (work != settings.maximumExpansions)
        throw std::runtime_error("maximum work counter wrapped");
}

inline void searchWorkOwnership() {
    using namespace rgn;
    QueryControl control;
    NavigationReservationCbsSettings settings;
    settings.maximumExpansions = 4;
    std::size_t work = 2;
    const std::function<PathStatus()> empty;
    coordination_detail::CbsExecutionAdmission(control, settings, empty, work)();
    coordination_detail::CbsExecutionAdmission(control, settings, empty, work)();
    searchAdmissionRefuses(
        coordination_detail::CbsExecutionAdmission(control, settings, empty, work),
        PathStatus::budgetExceeded);
    const std::function<PathStatus()> throwing = []() -> PathStatus { throw std::bad_alloc(); };
    try {
        coordination_detail::CbsExecutionAdmission(control, settings, throwing, work)();
        throw std::runtime_error("host exception was swallowed");
    } catch (const std::bad_alloc&) {
        if (work != 4)
            throw std::runtime_error("host exception changed retained work");
    }
    const auto cancellation = std::make_shared<std::atomic_bool>(false);
    control.runtimeCancellationFlags.push_back(cancellation);
    const coordination_detail::CbsExecutionAdmission borrowed(control, settings, empty, work);
    cancellation->store(true);
    searchAdmissionRefuses(borrowed, PathStatus::cancelled);
}

inline void searchArrivalObjective() {
    using namespace rgn;
    for (const double scale : {.25, 1., 8.}) {
        for (const double origin : {0., 32.}) {
            std::array<NavigationPreparedReservationCatalog, 2> catalogs;
            std::array<std::array<NavigationPreparedReservation, 2>, 2> routes;
            for (std::size_t agent = 0; agent < catalogs.size(); ++agent) {
                catalogs[agent].routes = routes[agent];
                routes[agent][0].schedule.points = {{{0, 0, 0}, origin},
                                                    {{1, 0, 0}, origin + 2 * scale},
                                                    {{1, 0, 0}, origin + 100 * scale}};
                routes[agent][1].schedule.points = {{{0, 0, 0}, origin},
                                                    {{2, 0, 0}, origin + 3 * scale},
                                                    {{2, 0, 0}, origin + 200 * scale}};
            }
            const motion_detail::ReservationCandidateView view(catalogs);
            const coordination_detail::CbsArrivalCost cost(view, scale, origin);
            // Equal physical arrivals despite different route holds and delays.
            if (cost(0, {0, 1}) != 3 * scale || cost(1, {1, 0}) != 3 * scale)
                throw std::runtime_error("objective used occupancy horizon instead of arrival");
            routes[0][0].schedule.points[1].seconds = origin;
            if (cost(0, {0, 0}) != 0)
                throw std::runtime_error("borrowed zero-duration objective was rejected");
            routes[0][0].schedule.points[1].seconds = origin - scale;
            searchAdmissionRefuses([&] { (void)cost(0, {0, 0}); }, PathStatus::budgetExceeded);
        }
    }
    std::array<NavigationPreparedReservation, 1> fixed;
    fixed[0].schedule.points.resize(3);
    const motion_detail::ReservationCandidateView view(fixed);
    const coordination_detail::CbsArrivalCost cost(view, std::numeric_limits<double>::max(), 0);
    searchAdmissionRefuses([&] { (void)cost(0, {0, 2}); }, PathStatus::budgetExceeded);
    fixed[0].schedule.points[1].seconds = std::numeric_limits<double>::quiet_NaN();
    searchAdmissionRefuses([&] { (void)cost(0, {0, 0}); }, PathStatus::budgetExceeded);
}

inline void searchPointCapacity() {
    using namespace rgn;
    using Option = motion_detail::ReservationDepartureOption;
    std::array<NavigationPreparedReservationCatalog, 2> catalogs;
    std::array<std::array<NavigationPreparedReservation, 2>, 2> routes;
    for (std::size_t agent = 0; agent < catalogs.size(); ++agent) {
        catalogs[agent].routes = routes[agent];
        routes[agent][0].schedule.points.resize(3);
        routes[agent][1].schedule.points.resize(5);
    }
    const motion_detail::ReservationCandidateView view(catalogs);
    for (const std::array<Option, 2> options :
         {std::array<Option, 2>{{{0, 0}, {1, 1}}}, std::array<Option, 2>{{{1, 1}, {0, 0}}}}) {
        coordination_detail::CbsPointAdmission(view, 9)(options);
        searchAdmissionRefuses([&] { coordination_detail::CbsPointAdmission(view, 8)(options); },
                               PathStatus::budgetExceeded);
        coordination_detail::CbsPointAdmission(view,
                                               std::numeric_limits<std::size_t>::max())(options);
    }
    std::array<NavigationPreparedReservation, 2> fixed;
    fixed[0].schedule.points.resize(3);
    fixed[1].schedule.points.resize(4);
    const motion_detail::ReservationCandidateView fixedView(fixed);
    const std::array<Option, 2> options{{{0, 1}, {0, 1}}};
    coordination_detail::CbsPointAdmission(fixedView, 9)(options);
    searchAdmissionRefuses([&] { coordination_detail::CbsPointAdmission(fixedView, 7)(options); },
                           PathStatus::budgetExceeded);
    if (fixed[0].schedule.points.size() != 3 || fixed[1].schedule.points.size() != 4)
        throw std::runtime_error("node admission mutated captured trajectories");
}
} // namespace cbs_test

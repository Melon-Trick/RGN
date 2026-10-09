#pragma once

#include <rgn/motion/control/cbs/output_admission.h>
#include <rgn/motion/control/reservation/candidate_view.h>
#include <rgn/motion/control/reservation/departure/options.h>

#include <cassert>
#include <memory_resource>
#include <span>
#include <utility>
#include <vector>

namespace rgn::coordination_detail {
// Owned synchronous scratch; its allocator is borrowed from the scheduler and
// must outlive this value. Neither candidates nor table/callbacks are retained.
struct CbsOutputTrajectories {
    explicit CbsOutputTrajectories(std::pmr::memory_resource* memory) : paths(memory) {}
    std::pmr::vector<std::pmr::vector<NavigationTimedPoint>> paths;
    std::size_t pointCount{};
};

// Borrow a validated nonempty forecast. Prepend its initial hold only for a
// positive departure delay, translate timestamps, then extend the certified
// final rest to the shared horizon. Preserve knot positions and allocation order.
inline void shiftCbsTrajectory(std::span<const NavigationTimedPoint> source,
                               double delay,
                               double horizon,
                               std::pmr::vector<NavigationTimedPoint>& points) {
    points.clear();
    points.reserve(source.size() + (delay > 0 ? 1 : 0));
    if (delay > 0)
        points.push_back(source.front());
    for (const auto& point : source)
        points.push_back({point.position, point.seconds + delay});
    points.back().seconds = horizon;
}

// Exactly one certified route/tick per participant, including the admitted
// point quota and finite time domain. Allocate only through the supplied PMR;
// no execution/work callback is added to this output conversion.
[[nodiscard]] inline CbsOutputTrajectories
makeCbsOutputTrajectories(motion_detail::ReservationCandidateView agents,
                          std::span<const motion_detail::ReservationDepartureOption> options,
                          double quantum,
                          double horizon,
                          std::pmr::memory_resource* memory) {
    assert(options.size() == agents.size());
    CbsOutputTrajectories result(memory);
    result.paths.resize(agents.size());
    for (std::size_t a = 0; a < agents.size(); ++a) {
        shiftCbsTrajectory(agents.routes(a)[options[a].route].schedule.points,
                           static_cast<double>(options[a].tick) * quantum,
                           horizon,
                           result.paths[a]);
        result.pointCount += result.paths[a].size();
    }
    return result;
}

// Materialize into empty caller-owned standard vectors while the matching lease
// and scratch stay live. Copy metadata from the selected forecasts, not their
// unshifted knots. May throw allocation exceptions; the caller owns rollback,
// final execution certification and atomic table publication. No input mutation.
inline void writeCbsOutput(motion_detail::ReservationCandidateView agents,
                           std::span<const motion_detail::ReservationDepartureOption> options,
                           const CbsOutputTrajectories& trajectories,
                           const CbsOutputAdmission& admission,
                           std::vector<NavigationMotionSchedule>& schedules,
                           std::vector<std::size_t>* selectedRoutes) {
    assert(options.size() == agents.size() && trajectories.paths.size() == agents.size());
    assert(schedules.empty() && (!selectedRoutes || selectedRoutes->empty()));
    assert(cbsOutputBytes(agents.size(), trajectories.pointCount, selectedRoutes != nullptr)
           == admission.local.bytes());
    static_cast<void>(admission); // The admission witness is also borrowed in release builds.
    schedules.reserve(agents.size());
    if (selectedRoutes)
        selectedRoutes->reserve(agents.size());
    for (std::size_t a = 0; a < agents.size(); ++a) {
        NavigationMotionSchedule schedule;
        schedule.status = PathStatus::success;
        schedule.steps = agents.routes(a)[options[a].route].schedule.steps;
        schedule.terminal = agents.routes(a)[options[a].route].schedule.terminal;
        schedule.points.assign(trajectories.paths[a].begin(), trajectories.paths[a].end());
        schedules.push_back(std::move(schedule));
        if (selectedRoutes)
            selectedRoutes->push_back(options[a].route);
    }
}
} // namespace rgn::coordination_detail

#pragma once

#include <rgn/motion/control/cbs/output_payload.h>

#include <array>
#include <new>
#include <stdexcept>

namespace cbs_test {
class OutputScratch final : public std::pmr::memory_resource {
public:
    std::size_t failAt{}, allocations{}, liveBytes{};

private:
    void* do_allocate(std::size_t bytes, std::size_t alignment) override {
        if (++allocations == failAt)
            throw std::bad_alloc();
        auto* result = std::pmr::get_default_resource()->allocate(bytes, alignment);
        liveBytes += bytes;
        return result;
    }
    void do_deallocate(void* pointer, std::size_t bytes, std::size_t alignment) override {
        liveBytes -= bytes;
        std::pmr::get_default_resource()->deallocate(pointer, bytes, alignment);
    }
    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        return this == &other;
    }
};

inline std::array<rgn::NavigationPreparedReservation, 2> outputForecasts() {
    using namespace rgn;
    std::array<NavigationPreparedReservation, 2> routes;
    for (std::size_t i = 0; i < routes.size(); ++i) {
        routes[i].schedule.points = {
            {{1, 2, 3}, 0}, {{4, 5, 6}, double(i + 1)}, {{4, 5, 6}, double(i + 3)}};
        routes[i].schedule.steps = 51 + i;
        routes[i].schedule.terminal.position = {4, 5, 6};
        routes[i].schedule.terminal.forward = {0, 1, 0};
    }
    return routes;
}

inline void outputPayloadOwnership() {
    using namespace rgn;
    using namespace rgn::coordination_detail;
    auto first = outputForecasts();
    auto second = outputForecasts();
    for (auto& route : second) {
        route.schedule.steps += 10;
        for (auto& knot : route.schedule.points)
            knot.position.x += 20;
        route.schedule.terminal.position.x += 20;
    }
    const std::array<NavigationPreparedReservationCatalog, 2> catalogs{{{first}, {second}}};
    const motion_detail::ReservationCandidateView agents(catalogs);
    const std::array<motion_detail::ReservationDepartureOption, 2> options{{{1, 3}, {0, 0}}};
    OutputScratch memory;
    RetainedMemoryBudget budget(4096);
    std::size_t peak{};
    std::vector<NavigationMotionSchedule> schedules;
    std::vector<std::size_t> selected;
    {
        const auto trajectories = makeCbsOutputTrajectories(agents, options, .5, 8, &memory);
        if (trajectories.pointCount != 7 || memory.allocations != 3 || memory.liveBytes == 0)
            throw std::runtime_error("CBS trajectory scratch changed allocation order or extent");
        const auto admission = admitCbsOutput(2, 7, true, budget, nullptr, peak);
        writeCbsOutput(agents, options, trajectories, admission, schedules, &selected);
    }
    if (memory.liveBytes != 0 || budget.used() != 0 || selected != std::vector<std::size_t>{1, 0}
        || schedules.size() != 2 || schedules[0].status != PathStatus::success
        || schedules[0].steps != 52 || schedules[1].steps != 61
        || schedules[0].terminal.forward != Vec3{0, 1, 0})
        throw std::runtime_error("CBS output lost metadata, ownership or lease release");
    const auto& delayed = schedules[0].points;
    if (delayed.size() != 4 || delayed[0].seconds != 0 || delayed[1].seconds != 1.5
        || delayed[2].seconds != 3.5 || delayed[3].seconds != 8
        || delayed[0].position != delayed[1].position || schedules[1].points.size() != 3
        || schedules[1].points[1].seconds != 1 || schedules[1].points.back().seconds != 8
        || first[1].schedule.points.back().seconds != 4)
        throw std::runtime_error(
            "CBS output changed delayed holds, shared horizon or borrowed knots");
    first[1].schedule.points[1].position = {};
    if (delayed[2].position != Vec3{4, 5, 6})
        throw std::runtime_error("CBS escaping output still aliases borrowed forecast storage");
}

inline void outputScratchRefusal() {
    using namespace rgn;
    using namespace rgn::coordination_detail;
    const auto agents = outputForecasts();
    const motion_detail::ReservationCandidateView view(agents);
    const std::array<motion_detail::ReservationDepartureOption, 2> options{{{0, 0}, {0, 2}}};
    for (std::size_t failAt = 1; failAt <= 3; ++failAt) {
        OutputScratch memory;
        memory.failAt = failAt;
        bool refused = false;
        try {
            static_cast<void>(makeCbsOutputTrajectories(view, options, .25, 7, &memory));
        } catch (const std::bad_alloc&) {
            refused = true;
        }
        if (!refused || memory.liveBytes != 0 || memory.allocations != failAt)
            throw std::runtime_error(
                "CBS scratch allocation failure leaked partially built trajectories");
    }
    OutputScratch memory;
    const auto trajectories = makeCbsOutputTrajectories(view, options, .25, 7, &memory);
    RetainedMemoryBudget budget(4096);
    std::size_t peak{};
    const auto admission = admitCbsOutput(2, trajectories.pointCount, false, budget, nullptr, peak);
    std::vector<NavigationMotionSchedule> schedules;
    writeCbsOutput(view, options, trajectories, admission, schedules, nullptr);
    if (schedules[1].points[1].seconds != .5 || schedules[1].points.back().seconds != 7)
        throw std::runtime_error("CBS fixed-route output diverged from catalog conversion");
}
} // namespace cbs_test

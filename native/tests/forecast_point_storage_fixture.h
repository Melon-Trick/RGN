#pragma once

#include <rgn/framework/memory/admission_peak_memory_resource.h>
#include <rgn/framework/memory/budget_memory_resource.h>
#include <rgn/motion/control/reservation/forecast.h>
#include <rgn/motion/control/schedule/motion_rollout.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/planning/coordination/reservation_trajectory_index.h>
#include <rgn/planning/core/navigation_path.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

#include "cbs_scratch_resource.h"

namespace forecast_test {
using namespace rgn;
inline void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
inline bool same(NavigationTimedPoint a, NavigationTimedPoint b) {
    return std::bit_cast<std::uint32_t>(a.position.x) == std::bit_cast<std::uint32_t>(b.position.x)
           && std::bit_cast<std::uint32_t>(a.position.y)
                  == std::bit_cast<std::uint32_t>(b.position.y)
           && std::bit_cast<std::uint32_t>(a.position.z)
                  == std::bit_cast<std::uint32_t>(b.position.z)
           && std::bit_cast<std::uint64_t>(a.seconds) == std::bit_cast<std::uint64_t>(b.seconds);
}
inline void primitiveStorage() {
    motion_detail::ForecastPointStorage points(std::pmr::get_default_resource());
    std::vector<NavigationTimedPoint> raw;
    std::uint64_t state = 0x6503faec786c9d41ULL;
    const auto word = [&] {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;
        return state;
    };
    for (std::uint64_t bits : {0ULL,
                               0x8000000000000000ULL,
                               1ULL,
                               0x7ff0000000000000ULL,
                               0x7ff8000000000001ULL,
                               0x7ff0000000000001ULL}) {
        raw.push_back({{std::bit_cast<float>(static_cast<std::uint32_t>(bits)),
                        std::bit_cast<float>(static_cast<std::uint32_t>(bits >> 32)),
                        -0.F},
                       std::bit_cast<double>(bits)});
    }
    for (std::size_t i = 0; i < 2048; ++i)
        raw.push_back({{std::bit_cast<float>(static_cast<std::uint32_t>(word())),
                        std::bit_cast<float>(static_cast<std::uint32_t>(word())),
                        std::bit_cast<float>(static_cast<std::uint32_t>(word()))},
                       std::bit_cast<double>(word())});
    for (const auto point : raw)
        points.push_back(point);
    const auto source = points.view().borrowedStorage();
    const auto moved = std::move(points);
    require(moved.view().borrowedStorage() == source && moved.size() == raw.size(),
            "forecast move copied or lost logical storage");
    std::size_t i{};
    for (const auto point : moved.view())
        require(same(point, raw[i++]), "forecast primitive bits changed");
    require(same(moved.back(), raw.back()), "forecast back changed primitive bits");
}
inline void growthAdmission() {
    for (std::size_t limit : {39U, 59U, 60U, 119U, 120U}) {
        RetainedMemoryBudget budget(limit);
        cbs_test::CbsScratchResource upstream;
        std::size_t peak{};
        foundation_detail::BudgetMemoryResource admission(
            budget, foundation_detail::BudgetMemoryResource::Reclamation::forbidden, &upstream);
        foundation_detail::AdmissionPeakMemoryResource memory(budget, &admission, peak);
        {
            motion_detail::ForecastPointStorage points(&memory);
            points.push_back({{1, 2, 3}, 0});
            bool failed{};
            try {
                points.push_back({{2, 3, 4}, 1});
                points.push_back({{3, 4, 5}, 2});
            } catch (const foundation_detail::MemoryBudgetExceeded&) {
                failed = true;
            }
            const auto count = limit < 60 ? 1U : limit < 120 ? 2U : 3U;
            require(points.size() == count && failed == (limit < 120),
                    "forecast growth did not admit old/new overlap");
            require(budget.used() == upstream.liveBytes
                        && peak
                               == (limit < 60    ? 20U
                                   : limit < 120 ? 60U
                                                 : 120U),
                    "forecast ledger or peak differs from actual allocation");
            require(upstream.allocations == count,
                    "forecast refused growth reached upstream allocation");
        }
        require(budget.used() == 0 && upstream.liveBytes == 0,
                "forecast destruction leaked an admission");
    }
    RetainedMemoryBudget budget(1024);
    cbs_test::CbsScratchResource upstream;
    upstream.failAt = 2;
    std::size_t peak{};
    foundation_detail::BudgetMemoryResource admission(
        budget, foundation_detail::BudgetMemoryResource::Reclamation::forbidden, &upstream);
    foundation_detail::AdmissionPeakMemoryResource memory(budget, &admission, peak);
    {
        motion_detail::ForecastPointStorage points(&memory);
        points.push_back({{1, 2, 3}, 0});
        try {
            points.push_back({{2, 3, 4}, 1});
            throw std::runtime_error("forecast upstream failure not injected");
        } catch (const std::bad_alloc&) {
            require(points.size() == 1 && budget.used() == 20 && upstream.liveBytes == 20
                        && peak == 20,
                    "forecast failed allocation changed live storage or charge");
        }
    }
    require(budget.used() == 0, "forecast failed-allocation cleanup leaked");
}
class OpenConstraint final : public TrajectoryConstraint {
public:
    TrajectoryConstraintStamp stamp() const override {
        return {navigation_domains::volume, 723, 1};
    }
    bool contains(Vec3 point) const override {
        return point.finite();
    }
    bool permitsSegment(Vec3 from, Vec3 to, float) const override {
        return from.finite() && to.finite();
    }
};
inline void physicalForecast() {
    for (float scale : {.5F, 1.F, 3.F})
        for (bool braking : {false, true}) {
            Path path;
            path.points = {{{0, 0, 0}}, {{4 * scale, 2 * scale, scale}}};
            MovementController controller;
            require(controller.setMotionPlan(MotionPlan::buildConstrained(
                        path, std::make_shared<OpenConstraint>(), .1F)),
                    "forecast physical fixture plan refused");
            MovementState initial;
            initial.velocity = braking ? Vec3{.1F, .1F, 0} : Vec3{};
            const auto settings =
                NavigationMotionScheduleSettings{}.step(.05F).steps(4096).hold(2).brake(braking);
            const auto raw = buildMotionSchedule(controller, initial, settings);
            RetainedMemoryBudget budget(std::size_t{1024} * 1024);
            foundation_detail::BudgetMemoryResource memory(budget);
            const auto packed =
                motion_detail::buildMotionForecast(controller, initial, settings, &memory, {});
            require(raw.status == PathStatus::success && packed.metadata.status == raw.status
                        && packed.metadata.steps == raw.steps && packed.metadata.points.empty()
                        && packed.points().size() == raw.points.size(),
                    "forecast changed physical outcome or produced a raw copy");
            for (std::size_t i = 0; i < raw.points.size(); ++i)
                require(same(packed.points()[i], raw.points[i]),
                        "forecast changed rounded physical samples");
        }
}
inline void delayedContacts() {
    using Index = coordination_detail::ReservationTrajectoryIndex;
    for (double delay : {0., .15, .375}) {
        const std::array<NavigationTimedPoint, 4> raw{
            {{{0, 0, 0}, 0}, {{1, 0, 0}, 1.5}, {{2, 0, 0}, 3}, {{2, 0, 0}, 4}}};
        motion_detail::ForecastPointStorage packed(std::pmr::get_default_resource());
        for (const auto point : raw)
            packed.push_back(point);
        const Index first(raw, std::pmr::get_default_resource(), [] {}, 0);
        const Index second(packed.view(), std::pmr::get_default_resource(), [] {}, 1);
        const Index::View a{&first, delay, 8, true}, b{&second, delay, 8, true};
        for (std::size_t i = 0; i < raw.size(); ++i)
            require(same(Index::point(a, i), Index::point(b, i)),
                    "forecast packing changed delayed/held point construction");
        require(Index::conflict(a, b, .2, [] {}).has_value(),
                "forecast packed index lost a continuous contact");
    }
}
inline void verify() {
    primitiveStorage();
    growthAdmission();
    physicalForecast();
    delayedContacts();
}
} // namespace forecast_test

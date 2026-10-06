#pragma once
#include <rgn/motion/control/difference_bounds/bounded_int16.h>
#include <rgn/motion/control/difference_bounds/dense.h>
#include <rgn/motion/control/difference_bounds/zero_diagonal.h>
#include <rgn/motion/control/navigation_reservation_recovery.h>
#include <rgn/motion/control/reservation_candidate_view.h>
#include <rgn/motion/control/reservation_cbs_occupancy.h>
#include <rgn/motion/control/reservation_cbs_relative_domain.h>
#include <rgn/motion/control/reservation_cbs_search.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_failure.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <limits>
#include <memory>
#include <memory_resource>
#include <new>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>
namespace cbs_test::constraint_no_clone {
using namespace rgn;
using namespace rgn::coordination_detail;
inline void require(bool ok, const char* message) {
    if (!ok)
        throw std::runtime_error(message);
}
class Memory final : public std::pmr::memory_resource {
public:
    bool refuseNext{};
    std::size_t denied{}, live{}, peak{};

private:
    void* do_allocate(std::size_t bytes, std::size_t alignment) override {
        if (refuseNext) {
            ++denied;
            throw std::bad_alloc();
        }
        auto* p = std::pmr::new_delete_resource()->allocate(bytes, alignment);
        live += bytes;
        peak = std::max(peak, live);
        return p;
    }
    void do_deallocate(void* p, std::size_t bytes, std::size_t alignment) override {
        live -= bytes;
        std::pmr::new_delete_resource()->deallocate(p, bytes, alignment);
    }
    bool do_is_equal(const memory_resource& other) const noexcept override {
        return this == &other;
    }
};
template <class Base>
struct CloneGate : Base {
    Memory& storage;
    std::size_t clones{};
    CloneGate(Base base, Memory& resource) : Base(std::move(base)), storage(resource) {}
    template <class Node>
    auto clone(const Node& node) {
        ++clones;
        storage.refuseNext = true;
        return Base::clone(node);
    }
};
template <class Layout>
void sample(std::size_t count, std::size_t cap, bool reverse, std::optional<PathStatus> refusal) {
    Memory memory;
    {
        std::size_t work = 0, admitted = 0, quota = std::numeric_limits<std::size_t>::max();
        const auto earliest = [](std::size_t,
                                 std::optional<CbsOption>,
                                 std::span<const CbsFixedOccupancy>,
                                 std::optional<CbsOption> minimum,
                                 std::optional<std::size_t> route = std::nullopt) {
            return std::optional<CbsOption>{minimum.value_or(CbsOption{route.value_or(0), 0})};
        };
        const auto conflict = [](std::size_t, CbsOption first, std::size_t, CbsOption second) {
            const auto d =
                static_cast<std::int64_t>(first.tick) - static_cast<std::int64_t>(second.tick);
            return d >= -1 && d <= 1;
        };
        const auto cost = [](std::size_t, CbsOption option) {
            return 2.0 + static_cast<double>(option.tick);
        };
        const auto expand = [&] {
            if (work == quota)
                throw query_detail::QueryFailure(*refusal);
            ++work;
        };
        auto base = CbsSearchContext{count,
                                     std::size_t{2048},
                                     admitted,
                                     &memory,
                                     earliest,
                                     conflict,
                                     cost,
                                     expand,
                                     [](std::span<const CbsOption>) {}};
        CloneGate context(base, memory);
        std::vector<NavigationPreparedReservation> routes(count);
        for (std::size_t j = 0; j < count; ++j) {
            const float x = static_cast<float>(j) * 4.0f;
            routes[j].canWait = true;
            routes[j].observed.position = {x, 0, 0};
            routes[j].schedule.status = PathStatus::success;
            routes[j].schedule.points = {
                {{x, 0, 0}, 0}, {{x + 1.0f, 0, 0}, 2}, {{x + 1.0f, 0, 0}, 3}};
            routes[j].schedule.terminal.position = {x + 1.0f, 0, 0};
        }
        ReservationCbsRelativeStorageDomain<Layout> domain(
            motion_detail::ReservationCandidateView(routes), cap, &memory);
        typename decltype(domain)::Node node(&memory);
        for (std::size_t j = 0; j < count; ++j)
            node.options.push_back({0, 0});
        context.assignCost(node);
        domain.initialize(context, node);
        using Bounds = typename decltype(domain)::State::Bounds;
        auto fixed = std::allocate_shared<Bounds>(std::pmr::polymorphic_allocator<Bounds>(&memory),
                                                  *node.constraints.bounds);
        // A zero closed matrix fixes all departures equal. The scalar pair relaxation
        // remains finite, but both exits from [-1,1] contradict the parent equality.
        const auto view = Layout{}.view(*fixed, count);
        for (std::size_t a = 0; a < count; ++a)
            for (std::size_t b = 0; b < count; ++b)
                view.set(a, b, 0);
        node.constraints.bounds = fixed;
        const auto prepared = domain.prepare(context, node);
        require(prepared && *prepared >= node.cost,
                "parent is admissible to the shared scalar relaxation");
        const auto before = node.constraints.bounds;
        const auto options = node.options;
        work = 0;
        if (refusal)
            quota = 0;
        bool refused = false;
        try {
            const auto branches =
                domain.split(context, node, reverse ? count - 1 : 0, reverse ? 0 : count - 1);
            require(!refusal && branches.status == CbsBranchStatus::deadEnd && !branches.children[0]
                        && !branches.children[1],
                    "closed contradictory exits publish no children");
            require(work == 2, "both existing admission charges are paid exactly once");
        } catch (const query_detail::QueryFailure& e) {
            require(refusal && e.status == *refusal && work == 0,
                    "control refusal occurs before any clone and preserves admitted work");
            refused = true;
        }
        require(refused == refusal.has_value() && context.clones == 0 && memory.denied == 0,
                "certified contradiction/control must precede PMR cloning");
        require(node.constraints.bounds == before && node.options == options,
                "parent keys and options remain immutable");
    }
    require(memory.live == 0, "all node/band/cache leases are released after return/refusal");
}
template <class Layout>
void matrix() {
    std::size_t cases = 0;
    for (std::size_t count : {2U, 3U, 8U, 24U})
        for (std::size_t cap : {2U, 8U})
            for (bool reverse : {false, true})
                for (auto status : {std::optional<PathStatus>{},
                                    std::optional<PathStatus>{PathStatus::budgetExceeded},
                                    std::optional<PathStatus>{PathStatus::cancelled}}) {
                    sample<Layout>(count, cap, reverse, status);
                    ++cases;
                }
    std::cout << "no_clone_contradiction_control_cases=" << cases << '\n';
}
inline void verify() {
    matrix<rgn::coordination_detail::ReservationDenseDifferenceBoundsLayout>();
    matrix<rgn::coordination_detail::ReservationZeroDiagonalDifferenceBoundsLayout>();
    matrix<rgn::coordination_detail::ReservationBoundedInt16DifferenceBoundsLayout>();
}
} // namespace cbs_test::constraint_no_clone

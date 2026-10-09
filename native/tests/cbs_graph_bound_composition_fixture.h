#pragma once
#include <rgn/framework/assignment/primal_dual_assignment.h>
#include <rgn/motion/control/cbs/pairs/pair_estimate_slots.h>
#include <rgn/motion/control/cbs/pairs/pair_metadata_source.h>
#include <rgn/motion/control/cbs/coupling_bounds/exact_unary_arrival_units.h>
#include <rgn/motion/control/cbs/coupling_bounds/retained_assignment_bound.h>

#include <cstddef>
#include <cstdint>
#include <iostream>
#include <memory>
#include <memory_resource>
#include <optional>
#include <span>
#include <type_traits>
#include <utility>

#include "assignment_bound_protocol_fixture.h"
namespace cbs_test::graph_bound_composition {
using namespace rgn::coordination_detail;
using integral_clique::require;
class NoncopyGraph {
    std::unique_ptr<unsigned> owned_;
    std::size_t& calls_;

public:
    explicit NoncopyGraph(std::size_t& calls)
        : owned_(std::make_unique<unsigned>(42)), calls_(calls) {}
    NoncopyGraph(const NoncopyGraph&) = delete;
    NoncopyGraph& operator=(const NoncopyGraph&) = delete;
    NoncopyGraph(NoncopyGraph&&) noexcept = default;
    NoncopyGraph& operator=(NoncopyGraph&&) = delete;
    ~NoncopyGraph() = default;
    template <class Context>
    std::optional<CbsPairMatchingResult>
    operator()(Context&, double base, std::span<const std::uint64_t> weights) const {
        require(owned_ && *owned_ == 42 && weights.size() == 16 && weights[11] == 10,
                "injected graph lost ownership or collected demands");
        ++calls_;
        return CbsPairMatchingResult{base, false};
    }
};
struct DecliningUnary {
    template <class Context, class Node>
    std::optional<std::pmr::vector<std::uint64_t>> operator()(Context&, const Node&) const {
        return std::nullopt;
    }
};
inline void verify() {
    difference_bounds::BoundedMemory memory(150000);
    std::size_t calls{};
    {
        CbsPairEstimateSlots slots(&memory);
        assignment_bound_protocol::seed(slots);
        const CbsPairMetadataSource source(slots);
        assignment_bound_protocol::Context context{4, &memory};
        pair_matching::Node node;
        node.options.resize(4);
        node.cost = 6.;
        const auto reader = assignment_bound_protocol::observed(slots, context, 0);
        const auto proof = assignment_bound_protocol::proof();
        using Assignment = rgn::framework_detail::PrimalDualAssignment;
        static_assert(!std::is_copy_constructible_v<NoncopyGraph>);
        const CbsRetainedAssignmentBound<Assignment, CbsExactUnaryArrivalUnits, NoncopyGraph> bound(
            proof, CbsExactUnaryArrivalUnits(proof), NoncopyGraph(calls));
        const auto result =
            bound(context, node, source, assignment_bound_refinement::query, reader);
        require(result && result->lowerBound == 6. && calls == 1 && context.unaryReads == 4,
                "retained collector bypassed its injected const graph");
        const CbsRetainedAssignmentBound<Assignment, DecliningUnary, NoncopyGraph> decline(
            proof, DecliningUnary{}, NoncopyGraph(calls));
        const auto work = context.work;
        require(!decline(context, node, source, assignment_bound_refinement::query, reader)
                    && calls == 1 && context.work == work,
                "unsupported unary bypassed its contract or called graph");
        require(memory.liveBytes() == 2048 * CbsPairEstimateSlots::entryBytes,
                "injected collector retained scratch");
    }
    require(memory.liveBytes() == 0, "graph composition extended cache lifetime");
    std::cout << "graph_bound_compositions=2 move_only_const=passed decline=passed\n";
}
} // namespace cbs_test::graph_bound_composition

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/steering_field.h>

namespace rgn_java::destination {
struct ReadLimits {
    std::uint64_t work;
    std::size_t scratchBytes;
};

struct PhysicalStateRead {
    rgn::MovementNodeResult result;
    std::uint64_t work;
    std::size_t scratchPeakBytes;
};

struct PhysicalFollowRead {
    rgn::SteeringFieldResult result;
    std::uint64_t work;
};

// A fixed physical source for both table construction and guidance. The caller
// retains any geometry and sampler borrowed by the movement source. The graph
// owns the captured world. No transport records or additional grant at build.
class PhysicalSource final {
public:
    PhysicalSource(std::shared_ptr<rgn::MovementSource>,
                   std::shared_ptr<rgn::MovementWorld>,
                   rgn::MovementChecks,
                   rgn::SourceRevision graphRevision) noexcept;

    [[nodiscard]] rgn::DestinationFieldBuild build(rgn::SearchState destination,
                                                   rgn::SearchLimits,
                                                   rgn::WorkBudget&,
                                                   std::pmr::memory_resource&) const;
    [[nodiscard]] PhysicalStateRead state(rgn::SearchState, ReadLimits) const noexcept;
    [[nodiscard]] PhysicalFollowRead follow(const rgn::DestinationField&,
                                            const rgn::SteeringFlowLocation&,
                                            const rgn::SteeringFieldObservation&,
                                            double speed,
                                            ReadLimits) const noexcept;

private:
    const std::shared_ptr<rgn::MovementSource> source_;
    rgn::MovementSearchGraph graph_;
};
} // namespace rgn_java::destination

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "physical_source.h"
#include <rgn/support/quota_resource.h>

namespace rgn_java::destination {
PhysicalSource::PhysicalSource(std::shared_ptr<rgn::MovementSource> source,
                               std::shared_ptr<rgn::MovementWorld> world,
                               rgn::MovementChecks checks,
                               rgn::SourceRevision graphRevision) noexcept
    : source_(std::move(source)), graph_(source_, std::move(world), checks, graphRevision) {}

rgn::DestinationFieldBuild PhysicalSource::build(rgn::SearchState destination,
                                                 rgn::SearchLimits limits,
                                                 rgn::WorkBudget& work,
                                                 std::pmr::memory_resource& upstream) const {
    return rgn::buildDestinationField(graph_, destination, limits, work, upstream);
}

PhysicalStateRead PhysicalSource::state(rgn::SearchState from, ReadLimits limits) const noexcept {
    using Status = rgn::SearchSourceStatus;
    rgn::WorkBudget work(limits.work);
    rgn::QuotaResource scratch(limits.scratchBytes, *std::pmr::new_delete_resource());
    rgn::WorkContext context{work, scratch};
    rgn::MovementNodeResult result{Status::invalid, {}};
    try {
        if (source_)
            result = source_->state(from, context);
        if (scratch.exhausted())
            result = {Status::memoryLimit, {}};
        else if (scratch.allocationFailed())
            result = {Status::allocationFailure, {}};
    } catch (const std::bad_alloc&) {
        result = {scratch.exhausted() ? Status::memoryLimit : Status::allocationFailure, {}};
    } catch (...) {
        result = {Status::callbackFailure, {}};
    }
    return {result, work.used(), scratch.peak()};
}

PhysicalFollowRead PhysicalSource::follow(const rgn::DestinationField& field,
                                          const rgn::SteeringFlowLocation& location,
                                          const rgn::SteeringFieldObservation& current,
                                          double speed,
                                          ReadLimits limits) const noexcept {
    using Status = rgn::SteeringStatus;
    rgn::WorkBudget work(limits.work);
    rgn::QuotaResource scratch(limits.scratchBytes, *std::pmr::new_delete_resource());
    rgn::WorkContext context{work, scratch};
    rgn::SteeringFieldResult result{Status::invalidInput, {}};
    try {
        result = rgn::followFlowField(field, graph_, location, current, speed, context);
        if (scratch.exhausted())
            result = {Status::memoryLimit, {}};
        else if (scratch.allocationFailed())
            result = {Status::allocationFailure, {}};
    } catch (const std::bad_alloc&) {
        result = {scratch.exhausted() ? Status::memoryLimit : Status::allocationFailure, {}};
    } catch (...) {
        result = {Status::callbackFailure, {}};
    }
    return {result, work.used()};
}
} // namespace rgn_java::destination

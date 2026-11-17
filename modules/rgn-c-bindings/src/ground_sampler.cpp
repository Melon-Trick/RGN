// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "ground_sampler.h"
#include "execution_codec.h"
#include "search_codec.h"
#include <new>
#include <utility>

namespace {
namespace exec = rgn_c::execution;
namespace search = rgn_c::search;
using Status = rgn::SearchSourceStatus;

struct Sampling {
    rgn::GroundStateSink& sink;
    rgn::WorkBudget& work;
    Status failure{Status::ready};
};
}

namespace rgn_c {
GroundSampler::GroundSampler(HostState state, const RgnSessionGroundSampler& input) noexcept
    : state_(std::move(state)), revision_(input.revision), sample_(input.sample) {}

rgn::SourceRevision GroundSampler::revision() const noexcept {
    const CallbackScope scope;
    return exec::decodeExecutionSourceRevision(revision_(state_.get()));
}

Status GroundSampler::sample(const rgn::GroundMesh& mesh,
                             std::uint32_t polygon,
                             rgn::Vec3 local,
                             rgn::GroundStateSink& sink,
                             rgn::WorkContext& work) {
    const auto world = mesh.frame().toWorld(local);
    if (!world)
        return Status::numericRange;
    Sampling sampling{sink, work.work};
    const CallbackScope scope(sampling);
    if (!scope.token())
        return Status::callbackFailure;
    const RgnSessionGroundPoint point{
        polygon, exec::encode(local), exec::encode(*world), exec::encode(mesh.revision())};
    const auto status = search::decode(sample_(state_.get(), scope.token(), &point));
    return sampling.failure == Status::ready ? status : sampling.failure;
}
} // namespace rgn_c

bool rgnSessionGroundOffer(RgnSessionGroundScope token, const RgnExecutionMovementState* state) {
    auto* sampling = rgn_c::CallbackScope::find<Sampling>(token);
    if (!sampling || sampling->failure != Status::ready)
        return false;
    if (!state) {
        sampling->failure = Status::invalid;
        return false;
    }
    try {
        return sampling->sink.offer(exec::decodeExecutionMovementState(*state));
    } catch (const std::bad_alloc&) {
        sampling->failure = Status::allocationFailure;
    } catch (...) {
        sampling->failure = Status::callbackFailure;
    }
    return false;
}

bool rgnSessionGroundConsume(RgnSessionGroundScope token, std::uint64_t work) {
    auto* sampling = rgn_c::CallbackScope::find<Sampling>(token);
    return sampling && sampling->failure == Status::ready && sampling->work.consume(work);
}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "session_composition.h"
#include "ground_handle.h"
#include "session_codec.h"
#include "volume_handle.h"
#include <algorithm>
#include <iterator>
#include <utility>

namespace {
namespace exec = rgn_c::execution;
namespace wire = rgn_c::session;

class BoundSampler final : public rgn::GroundSamplerProvider {
public:
    explicit BoundSampler(std::shared_ptr<rgn::GroundStateSampler> sampler) noexcept
        : sampler_(std::move(sampler)) {}

    rgn::GroundSamplerAcquisition acquire(rgn::MovementBody, rgn::WorkContext&) override {
        return {rgn::SearchSourceStatus::ready, sampler_};
    }

private:
    const std::shared_ptr<rgn::GroundStateSampler> sampler_;
};

rgn::NavigationSourceDomain domain(RgnSessionSourceDomain value) {
    const auto decoded = wire::decodeSourceDomain(value);
    if (wire::encode(decoded) != value)
        throw std::invalid_argument("Invalid source domain");
    return decoded;
}

rgn::CardinalAxis axis(RgnSessionCardinalAxis value) {
    const auto decoded = wire::decodeCardinalAxis(value);
    if (wire::encode(decoded) != value)
        throw std::invalid_argument("Invalid cardinal axis");
    return decoded;
}

rgn::RigidRotation rotation(const RgnSessionCompositionVolume& volume) {
    if (volume.useQuaternion) {
        const auto value = rgn::RigidRotation::fromQuaternion(
            volume.rotationScalar, exec::decodeExecutionVec3(volume.rotationVector));
        if (value)
            return *value;
    } else {
        const auto value =
            rgn::CardinalRotation::fromAxes(axis(volume.x), axis(volume.y), axis(volume.z));
        if (value)
            return *value;
    }
    throw std::invalid_argument("Invalid Volume rotation");
}

template <class Out, class In, class Decode>
void project(std::pmr::vector<Out>& destination,
             const In* input,
             std::size_t count,
             Decode decode) {
    destination.reserve(count);
    std::ranges::transform(std::span(input, count), std::back_inserter(destination), decode);
}
} // namespace

namespace rgn_c {
bool CompositionInput::readable(const RgnSessionCompositionSetup& setup) noexcept {
    return setup.ground.mesh && setup.volume.volume && rgn_c::readable(setup.ports, setup.portCount)
           && rgn_c::readable(setup.transfers, setup.transferCount)
           && rgn_c::readable(setup.ground.movements, setup.ground.movementCount)
           && rgn_c::readable(setup.volume.movements, setup.volume.movementCount)
           && rgn_c::readable(setup.volume.variants, setup.volume.variantCount);
}

bool CompositionInput::charge(const RgnSessionCompositionSetup& setup,
                              rgn::WorkBudget& work) noexcept {
    return work.consume(setup.portCount) && work.consume(setup.transferCount)
           && work.consume(setup.ground.movementCount) && work.consume(setup.volume.movementCount)
           && work.consume(setup.volume.variantCount);
}

CompositionInput::CompositionInput(const RgnSessionCompositionSetup& setup,
                                   std::shared_ptr<rgn::GroundStateSampler> sampler,
                                   std::pmr::memory_resource& memory)
    : ports_(&memory), transfers_(&memory), variants_(&memory), groundKeys_(&memory),
      volumeKeys_(&memory) {
    const auto initial = domain(setup.initialDomain);
    const auto terminal = domain(setup.terminalDomain);
    const auto& ground = setup.ground;
    const auto& volume = setup.volume;
    const auto volumeRotation = rotation(volume);
    // N declarations across the five wire arrays: O(N) conversion time and
    // temporary records in session memory. Strings are borrowed as views. This
    // excludes native graph preparation, the fixed sampler control, and geometry.
    project(ports_, setup.ports, setup.portCount, [](const auto& input) {
        const auto decoded = wire::decode(input);
        if (wire::encode(decoded.domain) != input.domain)
            throw std::invalid_argument("Invalid port domain");
        return decoded;
    });
    project(transfers_, setup.transfers, setup.transferCount, [](const auto& input) {
        return wire::decode(input);
    });
    project(variants_, volume.variants, volume.variantCount, [](const auto& input) {
        return wire::decode(input);
    });
    project(groundKeys_, ground.movements, ground.movementCount, keyView);
    project(volumeKeys_, volume.movements, volume.movementCount, keyView);
    view_ = {rgn::NavigationGroundDomain{ground.mesh->value,
                                         std::make_shared<BoundSampler>(std::move(sampler)),
                                         wire::decode(ground.settings),
                                         wire::decode(ground.limits),
                                         groundKeys_},
             rgn::NavigationVolumeDomain{
                 volume.volume->value,
                 variants_,
                 wire::decode(volume.limits),
                 volumeKeys_,
                 exec::decodeExecutionVec3(volume.translation),
                 volumeRotation,
                 exec::decodeExecutionOptionalDouble(volume.maximumPositionRoundTripError),
                 exec::decodeExecutionOptionalDouble(volume.maximumVelocityRoundTripError)},
             ports_,
             transfers_,
             initial,
             terminal,
             wire::decode(setup.limits)};
}

const rgn::NavigationSourceComposition& CompositionInput::view() const noexcept {
    return view_;
}
} // namespace rgn_c

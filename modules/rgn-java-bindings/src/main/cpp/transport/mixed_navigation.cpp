// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "rotation.h"
#include "navigation_profile.h"
#include <rgn/support/quota_resource.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <charconv>
#include <numeric>
#include <tuple>

namespace {
using namespace rgn;
using namespace rgn_java;

// Structural sizes of the historical wire DTO: departure and arrival.
constexpr std::size_t mixedTransferCount = 2;
using RawKey = std::array<char, std::numeric_limits<uint64_t>::digits10 + 1>;
struct RawFailure {
    RgnStatus status;
};

struct VolumeFrame {
    RigidRotation rotation;
    double maximumPositionError, maximumVelocityError;
};

struct CompositionPort {
    RgnState ground, volume;
    RgnSteeringKey movement;
    double duration;
};

struct CompositionInput {
    const RgnGroundInput& ground;
    const RgnVolumeRegionInput& volume;
    const VolumeFrame& frame;
    std::array<CompositionPort, mixedTransferCount> ports;
    std::span<const RgnSteeringKey> groundRoles, volumeRoles;
};

bool validPortStates(RgnState ground, RgnState volume) noexcept {
    return valid(ground) && ground.hasSupport && valid(volume) && !volume.hasSupport;
}

bool validPort(const RgnMixedPort& port) noexcept {
    return validPortStates(port.ground, port.volume) && std::isfinite(port.transfer.duration)
           && port.transfer.duration > 0 && port.transfer.duration <= port.transfer.maximumDuration;
}

RgnStatus
readFrame(const RgnPlacementRotation* frame, WorkBudget& work, VolumeFrame& result) noexcept {
    if (!frame)
        return rgnReady;
    // Convert the fixed descriptor once in O(1) time and scratch.
    // The joined source reuses the rotation for every transported state.
    if (!work.consume(1))
        return rgnWorkLimit;
    const auto rotation = decodeRotation(frame->rotation);
    if (!rotation || !std::isfinite(frame->maximumPositionError)
        || !std::isfinite(frame->maximumVelocityError) || frame->maximumPositionError < 0
        || frame->maximumVelocityError < 0)
        return rgnInvalid;
    result = {*rotation, frame->maximumPositionError, frame->maximumVelocityError};
    return rgnReady;
}

bool reserveBytes(uint64_t& bytes, uint64_t count, std::size_t size) noexcept {
    if (count > bytes / size || count > PTRDIFF_MAX / size)
        return false;
    bytes -= count * size;
    return true;
}

bool withinLimits(RgnGroundInput input,
                  uint64_t triangles,
                  uint64_t groundMoves,
                  uint64_t variants,
                  uint64_t volumeMoves,
                  bool hasFrame) noexcept {
    constexpr auto ports = mixedTransferCount;
    if (input.movementChoices < ports || volumeMoves > input.movementChoices - ports
        || groundMoves > input.movementChoices - ports - volumeMoves)
        return false;
    const auto moves = groundMoves + volumeMoves + ports;
    auto wireBytes = input.inputBytes;
    if ((hasFrame && !reserveBytes(wireBytes, 1, sizeof(RgnPlacementRotation)))
        || !reserveBytes(wireBytes, ports, sizeof(RgnMixedPort))
        || !reserveBytes(wireBytes, triangles, sizeof(RgnTriangle))
        || !reserveBytes(wireBytes, groundMoves, sizeof(RgnMove))
        || !reserveBytes(wireBytes, variants, sizeof(RgnVolumeVariant))
        || !reserveBytes(wireBytes, volumeMoves, sizeof(RgnVolumeMove)))
        return false;
    // N received references, V variants and T triangles. Preflight O(1)
    // count arithmetic before spans/allocation. Conversion payloads are O(N+V+T),
    // including ordinal keys, catalogue rows, sort indices and selection/role
    // views. Native catalogue/resolution/source/geometry have separate caps;
    // model and standard allocator/control storage is separately bounded.
    auto converted = input.inputBytes;
    constexpr auto referenceBytes = sizeof(MovementCatalogueInput) + sizeof(RawKey)
                                    + sizeof(RgnSteeringKey) + 2 * sizeof(std::string_view)
                                    + sizeof(std::size_t);
    return reserveBytes(converted, moves, referenceBytes)
           && reserveBytes(converted, triangles, sizeof(Triangle))
           && reserveBytes(converted, variants, sizeof(VolumeMovementVariant))
           && reserveBytes(converted, ports * 2, sizeof(NavigationSourcePort))
           && reserveBytes(converted, ports, sizeof(NavigationSourceTransfer));
}

class ProfileSamplers final : public GroundSamplerProvider {
public:
    ProfileSamplers(MovementBody body, std::shared_ptr<HostWorld> sampler)
        : body_(body), sampler_(std::move(sampler)) {}
    GroundSamplerAcquisition acquire(MovementBody body, WorkContext&) override {
        if (body.value != body_.value)
            return {SearchSourceStatus::unsupported, {}};
        return {SearchSourceStatus::ready, sampler_};
    }

private:
    MovementBody body_;
    std::shared_ptr<HostWorld> sampler_;
};

RgnStatus
keyView(RgnSteeringKey key, uint64_t& bytes, WorkBudget& work, std::string_view& output) noexcept {
    if (!key.data || !key.bytes)
        return rgnInvalid;
    if (!reserveBytes(bytes, key.bytes, sizeof(char)))
        return rgnMemoryLimit;
    if (!work.consume(1) || !work.consume(key.bytes))
        return rgnWorkLimit;
    output = {key.data, key.bytes};
    return rgnReady;
}

RgnStatus roleViews(std::span<const RgnSteeringKey> input,
                    uint64_t& bytes,
                    WorkBudget& work,
                    std::vector<std::string_view>& output) {
    // R wire keys, K bytes: O(R+K) charged decoding, O(R) temporary views.
    // Preflight bounds their payload. Native composition owns all model
    // selection/deduplication; no model or duration is resolved in this decoder.
    output.reserve(input.size());
    for (const auto key : input) {
        std::string_view value;
        if (const auto status = keyView(key, bytes, work, value); status != rgnReady)
            return status;
        output.push_back(value);
    }
    return rgnReady;
}

RgnStatus openComposition(RgnPlan& plan,
                          const NavigationConfiguration& profile,
                          const CompositionInput& input,
                          const RgnMixedHost& host,
                          std::span<const RgnTriangle> triangles,
                          std::span<const RgnVolumeVariant> variants,
                          uint64_t inputBytes) {
    const auto& ground = input.ground;
    const auto& volume = input.volume;
    const auto& frame = input.frame;
    // Aggregate only explicitly configured ceilings; reject addition overflow
    // before geometry callbacks. Children retain their own source caps too.
    auto retained = ground.sourceBytes;
    const auto add = [&](uint64_t value) {
        if (value > std::numeric_limits<uint64_t>::max() - retained)
            return false;
        retained += value;
        return true;
    };
    if (!add(volume.sourceBytes) || !add(ground.inputBytes))
        return rgnMemoryLimit;
    std::vector<std::string_view> groundKeys, volumeKeys;
    if (const auto status = roleViews(input.groundRoles, inputBytes, plan.work, groundKeys);
        status != rgnReady)
        return status;
    if (const auto status = roleViews(input.volumeRoles, inputBytes, plan.work, volumeKeys);
        status != rgnReady)
        return status;
    std::array<NavigationSourcePort, 4> ports;
    std::array<NavigationSourceTransfer, 2> transfers;
    const auto& inputs = input.ports;
    for (std::size_t index = 0; index < inputs.size(); ++index) {
        const auto& port = inputs[index];
        if (!validPortStates(port.ground, port.volume))
            return rgnInvalid;
        const auto offset = index * 2;
        ports[offset] = {index == 0 ? NavigationSourceDomain::ground
                                    : NavigationSourceDomain::volume,
                         state(index == 0 ? port.ground : port.volume)};
        ports[offset + 1] = {index == 0 ? NavigationSourceDomain::volume
                                        : NavigationSourceDomain::ground,
                             state(index == 0 ? port.volume : port.ground)};
        transfers[index] = {offset, offset + 1, {}, port.duration};
        if (const auto status =
                keyView(port.movement, inputBytes, plan.work, transfers[index].movement);
            status != rgnReady)
            return status;
    }
    const MovementBody body{ground.body};
    NavigationSourceComposition composition{
        NavigationGroundDomain{{},
                               {},
                               {ground.edgeSpacing, ground.projectionDistance},
                               {ground.sourceStates, ground.sourceBytes},
                               groundKeys},
        NavigationVolumeDomain{
            {},
            {},
            {volume.sourceBytes, volume.sourceScratchBytes, volume.proposalsPerState},
            volumeKeys,
            vector(volume.origin),
            frame.rotation,
            frame.maximumPositionError,
            frame.maximumVelocityError},
        ports,
        transfers,
        NavigationSourceDomain::ground,
        NavigationSourceDomain::ground,
        {ports.size(),
         transfers.size(),
         groundKeys.size() + volumeKeys.size() + transfers.size(),
         ground.inputBytes,
         retained,
         volume.sourceScratchBytes}};
    if (const auto problem = checkNavigationSourceSelection(
            profile, composition, plan.work, *std::pmr::new_delete_resource());
        problem.issue != NavigationIssue::none)
        return wire(problem);
    std::vector<MovementChoice> noChoices;
    if (const auto status = buildGroundInputs(plan, ground, triangles, {}, noChoices);
        status != rgnReady)
        return status;
    VolumeInputs volumeInputs;
    if (const auto status =
            buildVolumeInputs(plan, volume, host.classify, host.user, variants, {}, volumeInputs);
        status != rgnReady)
        return status;
    composition.volume->volume = std::shared_ptr<Volume>(std::move(plan.volume));
    composition.volume->variants = volumeInputs.variants;
    auto sampler = std::make_shared<HostWorld>(
        RgnGroundHost{host.sample, nullptr, host.user}, ground.world, ground.gravity);
    composition.ground->mesh = std::shared_ptr<GroundMesh>(std::move(plan.mesh));
    composition.ground->samplers = std::make_shared<ProfileSamplers>(body, std::move(sampler));
    NavigationBuilder builder;
    builder.body(body, plan.world()).composition(composition);
    return openResolvedPlan(
        plan, builder, profile, body, ground.request, ground.initial, ground.terminal);
}

RgnStatus buildRaw(RgnPlan& plan,
                   const RgnMixedInput& input,
                   const VolumeFrame& frame,
                   const RgnMixedHost& host,
                   std::span<const RgnTriangle> triangles,
                   std::span<const RgnMove> groundMoves,
                   std::span<const RgnVolumeVariant> variants,
                   std::span<const RgnVolumeMove> volumeMoves) {
    const auto& ground = input.ground;
    const auto strategy = strategyKey(ground.strategy);
    if (strategy.empty() || !validPort(input.departure) || !validPort(input.arrival)
        || !ground.initial.hasSupport || !ground.terminal.hasSupport || input.volume.reserved)
        return rgnInvalid;
    auto settings = groundSettings(plan, ground, strategy);
    auto& upstream = *std::pmr::new_delete_resource();
    QuotaResource conversion(ground.inputBytes, upstream);
    try {
        const auto count = groundMoves.size() + volumeMoves.size() + mixedTransferCount;
        std::pmr::vector<RawKey> keys(count, &conversion);
        std::pmr::vector<RgnSteeringKey> views(count, &conversion);
        std::pmr::vector<std::string_view> selection(count, &conversion);
        std::optional<MovementCatalogue> catalogue;
        {
            std::pmr::vector<MovementCatalogueInput> entries(&conversion);
            std::pmr::vector<std::size_t> order(count, &conversion);
            entries.reserve(count);
            // N references, D decimal key bytes: O(N log N + D) charged
            // representation normalization, O(N+D) temporary payload under
            // inputBytes. Never a graph/model cache or geometry copy. Native
            // model validation/catalogue/resolution and upstream costs separate.
            const auto append = [&](const RgnMove& move, std::optional<double> control) {
                const auto index = entries.size();
                auto& key = keys[index];
                const auto encoded = std::to_chars(key.data(), key.data() + key.size(), index);
                if (encoded.ec != std::errc{})
                    return rgnNumericRange;
                const auto size = static_cast<std::size_t>(encoded.ptr - key.data());
                if (!plan.work.consume(1) || !plan.work.consume(size))
                    return rgnWorkLimit;
                const auto description = movementBuilder(move, control).description();
                if (!description)
                    return rgnInvalid;
                views[index] = {key.data(), size};
                selection[index] = {key.data(), size};
                entries.push_back({selection[index],
                                   revision(move.model),
                                   *description,
                                   {move.generationDistance, {&move.duration, 1}}});
                return rgnReady;
            };
            for (const auto& move : groundMoves)
                if (const auto status = append(move, {}); status != rgnReady)
                    return status;
            for (const auto& move : volumeMoves)
                if (const auto status = append(move.movement, move.maximumControlAcceleration);
                    status != rgnReady)
                    return status;
            if (const auto status = append(input.departure.transfer, {}); status != rgnReady)
                return status;
            if (const auto status = append(input.arrival.transfer, {}); status != rgnReady)
                return status;
            std::iota(order.begin(), order.end(), 0);
            std::sort(order.begin(), order.end(), [&](auto a, auto b) {
                if (!plan.work.consume(1))
                    throw RawFailure{rgnWorkLimit};
                const auto left = entries[a].modelRevision, right = entries[b].modelRevision;
                return std::tuple{left.identity, left.revision, a}
                       < std::tuple{right.identity, right.revision, b};
            });
            std::optional<SourceRevision> previousRevision;
            std::optional<MovementDescription> previousDescription;
            std::shared_ptr<const MovementModel> previousModel;
            for (const auto index : order) {
                if (!plan.work.consume(1))
                    return rgnWorkLimit;
                auto& entry = entries[index];
                const auto description = std::get<MovementDescription>(entry.definition);
                if (previousRevision == entry.modelRevision) {
                    if (description != *previousDescription)
                        return rgnInvalid;
                } else {
                    const auto created = MovementBuilder(description).build(entry.modelRevision);
                    if (!created.model)
                        return wire(created.status);
                    previousRevision = entry.modelRevision;
                    previousDescription = description;
                    previousModel = created.model;
                }
                entry.definition = previousModel;
            }
            auto built = MovementCatalogueBuilder().entries(entries).build(
                revision(ground.request),
                {count, ground.inputBytes, count, ground.inputBytes},
                plan.work,
                upstream);
            if (!built.catalogue)
                return catalogueStatus(built.status);
            catalogue = std::move(built.catalogue);
        } // Retire converted rows/sort indices before geometry/source creation.
        const auto resolved =
            NavigationConfigurationBuilder()
                .common(settings, revision(ground.request))
                .requestPolicy({})
                .movements(*catalogue, selection, revision(ground.request))
                .movementRequestPolicy({})
                .resolve(revision(ground.request),
                         {ground.inputBytes, {count, ground.inputBytes, count, ground.inputBytes}},
                         plan.work,
                         upstream);
        if (!resolved.configuration)
            return resolved.status == ConfigurationStatus::movement
                       ? catalogueStatus(resolved.movementIssue)
                       : configurationStatus(resolved.status);
        const auto departure = groundMoves.size() + volumeMoves.size();
        const CompositionInput composed{ground,
                                        input.volume,
                                        frame,
                                        {{{input.departure.ground,
                                           input.departure.volume,
                                           views[departure],
                                           input.departure.transfer.duration},
                                          {input.arrival.ground,
                                           input.arrival.volume,
                                           views[departure + 1],
                                           input.arrival.transfer.duration}}},
                                        {views.data(), groundMoves.size()},
                                        {views.data() + groundMoves.size(), volumeMoves.size()}};
        return openComposition(
            plan, *resolved.configuration, composed, host, triangles, variants, ground.inputBytes);
    } catch (RawFailure failure) {
        return failure.status;
    } catch (const std::bad_alloc&) {
        return conversion.exhausted() ? rgnMemoryLimit : rgnAllocationFailure;
    }
}

} // namespace

RgnStatus rgnMixedPlan(const RgnMixedInput* input,
                       const RgnTriangle* triangles,
                       uint64_t triangleCount,
                       const RgnMove* groundMoves,
                       uint64_t groundMoveCount,
                       const RgnVolumeVariant* variants,
                       uint64_t variantCount,
                       const RgnVolumeMove* volumeMoves,
                       uint64_t volumeMoveCount,
                       const RgnMixedHost* host,
                       RgnPlan** handle,
                       RgnPlanReport* output) {
    return rgnMixedPlanInFrame(input,
                               nullptr,
                               triangles,
                               triangleCount,
                               groundMoves,
                               groundMoveCount,
                               variants,
                               variantCount,
                               volumeMoves,
                               volumeMoveCount,
                               host,
                               handle,
                               output);
}

RgnStatus rgnMixedPlanInFrame(const RgnMixedInput* input,
                              const RgnPlacementRotation* frame,
                              const RgnTriangle* triangles,
                              uint64_t triangleCount,
                              const RgnMove* groundMoves,
                              uint64_t groundMoveCount,
                              const RgnVolumeVariant* variants,
                              uint64_t variantCount,
                              const RgnVolumeMove* volumeMoves,
                              uint64_t volumeMoveCount,
                              const RgnMixedHost* host,
                              RgnPlan** handle,
                              RgnPlanReport* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!handle || !output)
        return rgnInvalid;
    *handle = nullptr;
    *output = {};
    if (!input || !triangles || !triangleCount || !groundMoves || !groundMoveCount || !variants
        || !variantCount || !volumeMoves || !volumeMoveCount || !host || !host->sample
        || !host->classify || !host->validate)
        return output->status = rgnInvalid;
    if (!withinLimits(input->ground,
                      triangleCount,
                      groundMoveCount,
                      variantCount,
                      volumeMoveCount,
                      frame != nullptr))
        return output->status = rgnMemoryLimit;

    const CallGuard call;
    try {
        auto plan = std::make_unique<RgnPlan>(
            RgnGroundHost{host->sample, host->validate, host->user}, input->ground);
        if (!plan->work.consume(triangleCount) || !plan->work.consume(groundMoveCount)
            || !plan->work.consume(variantCount) || !plan->work.consume(volumeMoveCount)
            || !plan->work.consume(mixedTransferCount))
            return planReport(*output, *plan, rgnWorkLimit);
        VolumeFrame volumeFrame{{}, input->ground.positionError, input->ground.velocityError};
        if (const auto status = readFrame(frame, plan->work, volumeFrame); status != rgnReady)
            return planReport(*output, *plan, status);
        const auto status = buildRaw(*plan,
                                     *input,
                                     volumeFrame,
                                     *host,
                                     {triangles, triangleCount},
                                     {groundMoves, groundMoveCount},
                                     {variants, variantCount},
                                     {volumeMoves, volumeMoveCount});
        planReport(*output, *plan, status);
        if (status == rgnReady || status == rgnPlanning)
            *handle = plan.release();
        return status;
    } catch (const std::bad_alloc&) {
        return output->status = rgnAllocationFailure;
    } catch (...) {
        return output->status = rgnNativeFailure;
    }
}

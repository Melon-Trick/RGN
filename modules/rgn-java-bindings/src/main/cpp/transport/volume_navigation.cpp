// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation_profile.h"
#include <array>
#include <vector>

using namespace rgn;
using namespace rgn_java;

RgnPlan::RgnPlan(RgnVolumeHost host,
                 const RgnVolumeInput& input,
                 const NavigationConfiguration* profile)
    : worldStorage(std::in_place_type<rgn_java::HostWorld>,
                   RgnGroundHost{nullptr, host.validate, host.user},
                   input.world,
                   input.gravity),
      work(input.work), executionSettings(profile ? profile->values().execution
                                                  : MovementExecutionSettings{input.positionError,
                                                                              input.velocityError,
                                                                              input.timeError,
                                                                              input.maximumStep,
                                                                              input.samplingBytes}),
      checks(profile ? profile->values().checks
                     : MovementChecks{input.checkBytes, input.positionError, input.velocityError}) {
}

namespace {
constexpr std::array regions{VolumeRegion::free,
                             VolumeRegion::blocked,
                             VolumeRegion::mixed,
                             VolumeRegion::unknown,
                             VolumeRegion::mixedUnknown};

VolumeStatus classifyStatus(RgnStatus status) noexcept {
    switch (status) {
        case rgnReady:
            return VolumeStatus::ready;
        case rgnStale:
            return VolumeStatus::stale;
        case rgnMissingData:
            return VolumeStatus::missingData;
        case rgnUnsupported:
            return VolumeStatus::unsupported;
        case rgnWorkLimit:
            return VolumeStatus::workLimit;
        default:
            return VolumeStatus::callbackFailure;
    }
}

} // namespace

RgnStatus rgn_java::wire(VolumeStatus status) noexcept {
    using enum VolumeStatus;
    switch (status) {
        case ready:
            return rgnReady;
        case invalidInput:
        case invalidSettings:
        case outside:
            return rgnInvalid;
        case numericRange:
            return rgnNumericRange;
        case workLimit:
            return rgnWorkLimit;
        case cellLimit:
        case temporaryMemoryLimit:
        case retainedMemoryLimit:
            return rgnMemoryLimit;
        case allocationFailure:
            return rgnAllocationFailure;
        case callbackFailure:
            return rgnCallbackFailure;
        case stale:
            return rgnStale;
        case missingData:
            return rgnMissingData;
        case unsupported:
            return rgnUnsupported;
        case resourceFailure:
        case stopped:
            return rgnNativeFailure;
    }
    return rgnNativeFailure;
}

namespace {
class HostVolumeGeometry final : public VolumeGeometry {
public:
    HostVolumeGeometry(RgnVolumeClassify classify, void* user, SourceRevision revision) noexcept
        : classify_(classify), user_(user), revision_(revision) {}

    SourceRevision revision() const noexcept override {
        return revision_;
    }

    VolumeCheck classify(const Aabb& box, WorkContext& context) override {
        const RgnBounds bounds{wire(box.minimum()), wire(box.maximum())};
        uint32_t region = static_cast<uint32_t>(regions.size());
        uint64_t work{};
        const auto available = context.work.limit() - context.work.used();
        const auto status = classifyStatus(classify_(user_, &bounds, &region, available, &work));
        if (!context.work.consume(work))
            return {VolumeStatus::workLimit, VolumeRegion::unknown};
        if (status != VolumeStatus::ready)
            return {status, VolumeRegion::unknown};
        if (region >= regions.size())
            return {VolumeStatus::callbackFailure, VolumeRegion::unknown};
        return {status, regions[region]};
    }

private:
    RgnVolumeClassify classify_;
    void* user_;
    SourceRevision revision_;
};

bool withinLimits(const RgnVolumeInput& input, uint64_t variants, uint64_t moves) noexcept {
    constexpr auto variantBytes = sizeof(VolumeMovementVariant);
    return moves <= input.movementChoices && variants <= input.inputBytes / variantBytes
           && moves <= (input.inputBytes - variants * variantBytes) / sizeof(MovementChoice);
}
} // namespace

VolumeBuildResult rgn_java::buildVolumeGeometry(const RgnVolumeRegionInput& input,
                                                SourceRevision source,
                                                RgnVolumeClassify classify,
                                                void* user,
                                                WorkBudget& work,
                                                std::pmr::memory_resource& memory) {
    const auto bounds =
        Aabb::fromCorners(vector(input.localBounds.minimum), vector(input.localBounds.maximum));
    if (!bounds || input.reserved || !classify)
        return {VolumeStatus::invalidInput, {}, {}};
    HostVolumeGeometry geometry(classify, user, source);
    return SparseVolumeBuilder().build(geometry,
                                       {*bounds, vector(input.origin), source},
                                       VolumeSettings(input.maximumDepth),
                                       {input.temporaryBytes, input.retainedBytes, input.cells},
                                       work,
                                       memory);
}

RgnStatus rgn_java::buildVolumeInputs(RgnPlan& plan,
                                      const RgnVolumeRegionInput& input,
                                      RgnVolumeClassify classify,
                                      void* user,
                                      std::span<const RgnVolumeVariant> variants,
                                      std::span<const RgnVolumeMove> moves,
                                      VolumeInputs& data,
                                      const std::shared_ptr<const MovementPoseSampler>& pose) {
    if (!plan.world().gravity().finite())
        return rgnInvalid;

    // O(V + M) time and temporary conversion payload for V variants and M
    // choices. Preflight bounds both arrays and charges each item once.
    // Model allocations are separately bounded by the choice count. Source
    // copies, tree allocations and host work have independent accounting.
    data.variants.reserve(variants.size());
    for (const auto& variant : variants)
        data.variants.push_back({vector(variant.velocity), variant.hostState});

    data.choices.reserve(moves.size());
    for (const auto& item : moves) {
        const auto& move = item.movement;
        const auto model = makeModel(move, item.maximumControlAcceleration, pose);
        if (!model.model)
            return wire(model.status);
        data.choices.push_back({model.model, move.generationDistance, {&move.duration, 1}});
    }

    auto volume = buildVolumeGeometry(input,
                                      plan.world().revision(),
                                      classify,
                                      user,
                                      plan.work,
                                      *std::pmr::new_delete_resource());
    if (!volume.volume)
        return wire(volume.status);
    plan.volume = std::move(volume.volume);
    return rgnReady;
}

namespace {
RgnStatus buildInputs(RgnPlan& plan,
                      const RgnVolumeInput& input,
                      const RgnVolumeHost& host,
                      std::span<const RgnVolumeVariant> variants,
                      std::span<const RgnVolumeMove> moves,
                      VolumeInputs& data,
                      const std::shared_ptr<const MovementPoseSampler>& pose) {
    if (!valid(input.initial) || !valid(input.terminal) || input.initial.hasSupport
        || input.terminal.hasSupport)
        return rgnInvalid;
    const RgnVolumeRegionInput region{input.origin,
                                      input.localBounds,
                                      input.maximumDepth,
                                      0,
                                      input.volumeTemporaryBytes,
                                      input.volumeRetainedBytes,
                                      input.volumeCells,
                                      input.sourceBytes,
                                      input.sourceScratchBytes,
                                      input.proposalsPerState};
    return buildVolumeInputs(plan, region, host.classify, host.user, variants, moves, data, pose);
}

NavigationSettings
settings(const RgnPlan& plan, const RgnVolumeInput& input, std::string_view strategy) {
    return {std::string(strategy),
            {input.searchStates, input.queueEntries, input.searchBytes},
            plan.checks,
            {input.sequencePhases, input.sequenceScratchBytes, input.sequenceBytes},
            plan.executionSettings,
            input.pathBytes};
}

RgnStatus build(RgnPlan& plan,
                const RgnVolumeInput& input,
                const RgnVolumeHost& host,
                std::span<const RgnVolumeVariant> variants,
                std::span<const RgnVolumeMove> moves,
                NavigationOpenOptions options,
                const NavigationConfiguration* profile) {
    if (profile
        && !allowsRoutingDomain(profile->values().routingDomains, NavigationSourceDomain::volume))
        return rgnUnsupported;
    std::optional<NavigationSettings> values;
    if (!profile) {
        const auto strategy = strategyKey(input.strategy);
        if (strategy.empty())
            return rgnInvalid;
        values = settings(plan, input, strategy);
        if (const auto status = configureOptions(*values, options, plan.work); status != rgnReady)
            return status;
        if (options.oriented)
            plan.world().configureFollowing(options.oriented->live);
    }
    VolumeInputs data;
    if (const auto status =
            buildInputs(plan, input, host, variants, moves, data, followingPoseSampler(options));
        status != rgnReady)
        return status;
    NavigationBuilder builder;
    builder.body({input.body}, plan.world())
        .volume(*plan.volume,
                data.variants,
                {input.sourceBytes, input.sourceScratchBytes, input.proposalsPerState});
    if (profile)
        return openResolvedPlan(
            plan, builder, *profile, {input.body}, input.request, input.initial, input.terminal);
    builder.movements(data.choices);
    return finishPlanning(plan,
                          builder,
                          *values,
                          {input.body},
                          input.request,
                          input.initial,
                          input.terminal,
                          options);
}
RgnStatus openVolumePlan(const RgnVolumeInput* input,
                         const RgnVolumeVariant* variants,
                         uint64_t variantCount,
                         const RgnVolumeMove* moves,
                         uint64_t moveCount,
                         const RgnVolumeHost* host,
                         NavigationOpenOptions options,
                         RgnPlan** handle,
                         RgnPlanReport* output,
                         const NavigationConfiguration* profile = nullptr,
                         const RgnOrientedFollowingHost* following = nullptr) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!handle || !output)
        return rgnInvalid;
    *handle = nullptr;
    *output = {};
    if (!input || !variants || !variantCount || (!profile && (!moves || !moveCount)) || !host
        || !host->classify || !host->validate)
        return output->status = rgnInvalid;

    if (!withinLimits(*input, variantCount, moveCount))
        return output->status = rgnMemoryLimit;

    const CallGuard call;
    try {
        auto plan = std::make_unique<RgnPlan>(*host, *input, profile);
        if (!plan->work.consume(variantCount) || !plan->work.consume(moveCount))
            return planReport(*output, *plan, rgnWorkLimit);
        if (following)
            plan->world().configureFollowing(*following);
        const auto status = build(
            *plan, *input, *host, {variants, variantCount}, {moves, moveCount}, options, profile);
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
} // namespace

namespace {
RgnVolumeInput profileVolumeInput(const RgnVolumeProfileRequest& request,
                                  const NavigationConfiguration& configuration) noexcept {
    RgnVolumeInput input{};
    applyProfilePhysics(input, configuration);
    input.world = request.world;
    input.request = request.request;
    input.origin = request.origin;
    input.gravity = request.gravity;
    input.localBounds = request.localBounds;
    input.initial = request.initial;
    input.terminal = request.terminal;
    input.body = request.body;
    input.maximumDepth = request.maximumDepth;
    input.work = request.work;
    input.inputBytes = request.inputBytes;
    input.volumeTemporaryBytes = request.volumeTemporaryBytes;
    input.volumeRetainedBytes = request.volumeRetainedBytes;
    input.volumeCells = request.volumeCells;
    input.sourceBytes = request.sourceBytes;
    input.sourceScratchBytes = request.sourceScratchBytes;
    input.proposalsPerState = request.proposalsPerState;
    return input;
}
} // namespace

RgnStatus rgnNavigationProfileOpenVolume(const RgnNavigationProfile* profile,
                                         const RgnVolumeProfileRequest* request,
                                         const RgnVolumeVariant* variants,
                                         uint64_t variantCount,
                                         const RgnVolumeHost* host,
                                         RgnPlan** handle,
                                         RgnPlanReport* report) {
    return rgnNavigationProfileOpenVolumeWithOrientation(
        profile, request, variants, variantCount, host, nullptr, handle, report);
}

RgnStatus rgnNavigationProfileOpenVolumeWithOrientation(const RgnNavigationProfile* profile,
                                                        const RgnVolumeProfileRequest* request,
                                                        const RgnVolumeVariant* variants,
                                                        uint64_t variantCount,
                                                        const RgnVolumeHost* host,
                                                        const RgnOrientedFollowingHost* following,
                                                        RgnPlan** handle,
                                                        RgnPlanReport* report) {
    const auto status = access(profile);
    if (status != rgnReady)
        return refuseProfileOpen(status, handle, report);
    if (const auto bound = profileFollowingStatus(*profile, following); bound != rgnReady)
        return refuseProfileOpen(bound, handle, report);
    if (!request || request->reserved)
        return refuseProfileOpen(rgnInvalid, handle, report);
    const auto input = profileVolumeInput(*request, profile->value.configuration);
    return openVolumePlan(&input,
                          variants,
                          variantCount,
                          nullptr,
                          0,
                          host,
                          nullptr,
                          handle,
                          report,
                          &profile->value.configuration,
                          following);
}

RgnStatus rgnVolumePlan(const RgnVolumeInput* input,
                        const RgnVolumeVariant* variants,
                        uint64_t variantCount,
                        const RgnVolumeMove* moves,
                        uint64_t moveCount,
                        const RgnVolumeHost* host,
                        RgnPlan** handle,
                        RgnPlanReport* output) {
    return openVolumePlan(
        input, variants, variantCount, moves, moveCount, host, nullptr, handle, output);
}

RgnStatus rgnVolumePlanWithSmoothing(const RgnVolumeInput* input,
                                     const RgnVolumeVariant* variants,
                                     uint64_t variantCount,
                                     const RgnVolumeMove* moves,
                                     uint64_t moveCount,
                                     const RgnVolumeHost* host,
                                     const RgnSmoothingSettings* smoothing,
                                     RgnPlan** handle,
                                     RgnPlanReport* output) {
    const RgnNavigationOptions options{smoothing, nullptr};
    return openVolumePlan(
        input, variants, variantCount, moves, moveCount, host, &options, handle, output);
}

RgnStatus rgnVolumePlanWithOptions(const RgnVolumeInput* input,
                                   const RgnVolumeVariant* variants,
                                   uint64_t variantCount,
                                   const RgnVolumeMove* moves,
                                   uint64_t moveCount,
                                   const RgnVolumeHost* host,
                                   const RgnNavigationOptions* options,
                                   RgnPlan** handle,
                                   RgnPlanReport* output) {
    return openVolumePlan(
        input, variants, variantCount, moves, moveCount, host, options, handle, output);
}

RgnStatus rgnVolumePlanWithOrientedFollowing(const RgnVolumeInput* input,
                                             const RgnVolumeVariant* variants,
                                             uint64_t variantCount,
                                             const RgnVolumeMove* moves,
                                             uint64_t moveCount,
                                             const RgnVolumeHost* host,
                                             const RgnOrientedFollowingOptions* options,
                                             RgnPlan** handle,
                                             RgnPlanReport* output) {
    return openVolumePlan(
        input, variants, variantCount, moves, moveCount, host, options, handle, output);
}

RgnStatus rgnVolumePlanWithAvoidingFollowing(const RgnVolumeInput* input,
                                             const RgnVolumeVariant* variants,
                                             uint64_t variantCount,
                                             const RgnVolumeMove* moves,
                                             uint64_t moveCount,
                                             const RgnVolumeHost* host,
                                             const RgnAvoidingFollowingOptions* options,
                                             RgnPlan** handle,
                                             RgnPlanReport* output) {
    return openVolumePlan(
        input, variants, variantCount, moves, moveCount, host, options, handle, output);
}

namespace {
RgnStatus openVolumeSession(const RgnVolumeSessionInput* input,
                            const RgnVolumeVariant* variants,
                            uint64_t variantCount,
                            const RgnVolumeMove* moves,
                            uint64_t moveCount,
                            const RgnVolumeHost* snapshot,
                            RgnValidatePhase live,
                            void* liveUser,
                            NavigationOpenOptions options,
                            RgnPlan** handle,
                            RgnSessionReport* output,
                            const NavigationConfiguration* profile = nullptr,
                            const RgnProfileSessionOrientation* orientation = nullptr) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!handle || !output)
        return rgnInvalid;
    *handle = nullptr;
    *output = {};
    if (!input || !variants || !variantCount || (!profile && (!moves || !moveCount)) || !snapshot
        || !snapshot->classify || !snapshot->validate || !live)
        return output->plan.status = rgnInvalid;
    const auto& volume = input->volume;
    const SessionInput session{input->source,
                               input->graph,
                               volume.request,
                               volume.world,
                               volume.initial,
                               volume.terminal,
                               volume.body,
                               input->searchScratchBytes,
                               input->changedStates};
    if (!validSessionInput(session)
        || (!profile && incrementalStrategyKey(volume.strategy).empty()))
        return output->plan.status = rgnInvalid;
    if (!withinLimits(volume, variantCount, moveCount))
        return output->plan.status = rgnMemoryLimit;
    if (profile
        && !allowsRoutingDomain(profile->values().routingDomains, NavigationSourceDomain::volume))
        return output->plan.status = rgnUnsupported;

    const CallGuard call;
    try {
        auto plan = std::make_unique<RgnPlan>(*snapshot, volume);
        if (!plan->work.consume(variantCount) || !plan->work.consume(moveCount))
            return planReport(output->plan, *plan, rgnWorkLimit);
        std::optional<NavigationSettings> values;
        if (!profile) {
            values = settings(*plan, volume, incrementalStrategyKey(volume.strategy));
            if (const auto status = configureOptions(*values, options, plan->work);
                status != rgnReady)
                return planReport(output->plan, *plan, status);
        }
        VolumeInputs data;
        const auto prepared = buildInputs(*plan,
                                          volume,
                                          *snapshot,
                                          {variants, variantCount},
                                          {moves, moveCount},
                                          data,
                                          followingPoseSampler(options));
        if (prepared != rgnReady)
            return planReport(output->plan, *plan, prepared);
        auto planning =
            std::make_shared<HostWorld>(RgnGroundHost{nullptr, snapshot->validate, snapshot->user},
                                        volume.world,
                                        volume.gravity);
        NavigationBuilder builder;
        builder.volume(std::shared_ptr<Volume>(std::move(plan->volume)),
                       data.variants,
                       {volume.sourceBytes, volume.sourceScratchBytes, volume.proposalsPerState});
        if (!profile)
            builder.movements(data.choices);
        const auto status =
            profile ? openResolvedSession(*plan,
                                          builder,
                                          *profile,
                                          session,
                                          std::move(planning),
                                          live,
                                          liveUser,
                                          orientation ? &orientation->live : nullptr,
                                          orientation ? &orientation->snapshot : nullptr)
                    : finishSession(*plan,
                                    builder,
                                    std::move(*values),
                                    session,
                                    std::move(planning),
                                    live,
                                    liveUser,
                                    options);
        return publishSession(plan, handle, *output, status);
    } catch (const std::bad_alloc&) {
        return output->plan.status = rgnAllocationFailure;
    } catch (...) {
        return output->plan.status = rgnNativeFailure;
    }
}
} // namespace

RgnStatus rgnNavigationProfileOpenVolumeSession(const RgnNavigationProfile* profile,
                                                const RgnVolumeProfileRequest* request,
                                                const RgnSessionRevisions* revisions,
                                                const RgnVolumeVariant* variants,
                                                uint64_t variantCount,
                                                const RgnVolumeHost* snapshot,
                                                RgnValidatePhase live,
                                                void* liveUser,
                                                RgnPlan** handle,
                                                RgnSessionReport* output) {
    return rgnNavigationProfileOpenVolumeSessionWithOrientation(profile,
                                                                request,
                                                                revisions,
                                                                variants,
                                                                variantCount,
                                                                snapshot,
                                                                live,
                                                                liveUser,
                                                                nullptr,
                                                                handle,
                                                                output);
}

RgnStatus rgnNavigationProfileOpenVolumeSessionWithOrientation(
    const RgnNavigationProfile* profile,
    const RgnVolumeProfileRequest* request,
    const RgnSessionRevisions* revisions,
    const RgnVolumeVariant* variants,
    uint64_t variantCount,
    const RgnVolumeHost* snapshot,
    RgnValidatePhase live,
    void* liveUser,
    const RgnProfileSessionOrientation* orientation,
    RgnPlan** handle,
    RgnSessionReport* output) {
    if (const auto status = access(profile); status != rgnReady)
        return refuseSessionOpen(status, handle, output);
    if (const auto bound =
            profileFollowingStatus(*profile, orientation ? &orientation->live : nullptr);
        bound != rgnReady)
        return refuseSessionOpen(bound, handle, output);
    if (!profile->value.repair)
        return refuseSessionOpen(rgnUnsupported, handle, output);
    if (!request || request->reserved || !revisions
        || (orientation && !orientation->snapshot.sample))
        return refuseSessionOpen(rgnInvalid, handle, output);
    const auto volume = profileVolumeInput(*request, *profile->value.repair);
    const RgnVolumeSessionInput input{volume, revisions->source, revisions->graph, 0, 0};
    return openVolumeSession(&input,
                             variants,
                             variantCount,
                             nullptr,
                             0,
                             snapshot,
                             live,
                             liveUser,
                             {},
                             handle,
                             output,
                             &*profile->value.repair,
                             orientation);
}

RgnStatus rgnVolumeSession(const RgnVolumeSessionInput* input,
                           const RgnVolumeVariant* variants,
                           uint64_t variantCount,
                           const RgnVolumeMove* moves,
                           uint64_t moveCount,
                           const RgnVolumeHost* snapshot,
                           RgnValidatePhase live,
                           void* liveUser,
                           RgnPlan** handle,
                           RgnSessionReport* output) {
    return openVolumeSession(input,
                             variants,
                             variantCount,
                             moves,
                             moveCount,
                             snapshot,
                             live,
                             liveUser,
                             nullptr,
                             handle,
                             output);
}

RgnStatus rgnVolumeSessionWithSmoothing(const RgnVolumeSessionInput* input,
                                        const RgnVolumeVariant* variants,
                                        uint64_t variantCount,
                                        const RgnVolumeMove* moves,
                                        uint64_t moveCount,
                                        const RgnVolumeHost* snapshot,
                                        RgnValidatePhase live,
                                        void* liveUser,
                                        const RgnSmoothingSettings* smoothing,
                                        RgnPlan** handle,
                                        RgnSessionReport* output) {
    const RgnNavigationOptions options{smoothing, nullptr};
    return openVolumeSession(input,
                             variants,
                             variantCount,
                             moves,
                             moveCount,
                             snapshot,
                             live,
                             liveUser,
                             &options,
                             handle,
                             output);
}

RgnStatus rgnVolumeSessionWithOptions(const RgnVolumeSessionInput* input,
                                      const RgnVolumeVariant* variants,
                                      uint64_t variantCount,
                                      const RgnVolumeMove* moves,
                                      uint64_t moveCount,
                                      const RgnVolumeHost* snapshot,
                                      RgnValidatePhase live,
                                      void* liveUser,
                                      const RgnNavigationOptions* options,
                                      RgnPlan** handle,
                                      RgnSessionReport* output) {
    return openVolumeSession(input,
                             variants,
                             variantCount,
                             moves,
                             moveCount,
                             snapshot,
                             live,
                             liveUser,
                             options,
                             handle,
                             output);
}

RgnStatus rgnVolumeSessionWithOrientedFollowing(const RgnVolumeSessionInput* input,
                                                const RgnVolumeVariant* variants,
                                                uint64_t variantCount,
                                                const RgnVolumeMove* moves,
                                                uint64_t moveCount,
                                                const RgnVolumeHost* snapshot,
                                                RgnValidatePhase live,
                                                void* liveUser,
                                                const RgnOrientedFollowingOptions* options,
                                                RgnPlan** handle,
                                                RgnSessionReport* output) {
    return openVolumeSession(input,
                             variants,
                             variantCount,
                             moves,
                             moveCount,
                             snapshot,
                             live,
                             liveUser,
                             options,
                             handle,
                             output);
}

RgnStatus rgnVolumeSessionWithAvoidingFollowing(const RgnVolumeSessionInput* input,
                                                const RgnVolumeVariant* variants,
                                                uint64_t variantCount,
                                                const RgnVolumeMove* moves,
                                                uint64_t moveCount,
                                                const RgnVolumeHost* snapshot,
                                                RgnValidatePhase live,
                                                void* liveUser,
                                                const RgnAvoidingFollowingOptions* options,
                                                RgnPlan** handle,
                                                RgnSessionReport* output) {
    return openVolumeSession(input,
                             variants,
                             variantCount,
                             moves,
                             moveCount,
                             snapshot,
                             live,
                             liveUser,
                             options,
                             handle,
                             output);
}

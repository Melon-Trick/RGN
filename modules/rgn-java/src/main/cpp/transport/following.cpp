// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "declared_input.h"
#include "steering_wire.h"
#include <algorithm>
#include <rgn/support/quota_resource.h>

namespace {
using namespace rgn;
using namespace rgn_java;

RgnRevision wireRevision(SourceRevision value) noexcept {
    return {value.identity, value.revision};
}
bool validRevision(RgnRevision value) noexcept {
    return value.identity && value.revision;
}
NavigationSession* session(const RgnPlan& plan) noexcept {
    return plan.incremental ? plan.incremental->session.get() : nullptr;
}
const NavigationConfiguration* ownerConfiguration(const RgnPlan& plan) noexcept {
    if (const auto* owner = session(plan))
        return &owner->configuration();
    return plan.plan ? &plan.plan->configuration() : nullptr;
}
uint64_t episode(const RgnPlan& plan) noexcept {
    const auto* owner = session(plan);
    return owner ? owner->report().search.episode : 0;
}
bool occupied(const RgnPlan& plan) noexcept {
    const auto* owner = session(plan);
    if (!owner)
        return plan.execution.has_value();
    const auto report = owner->execution();
    if (!report)
        return false;
    using enum ExecutionPhase;
    const bool terminal =
        report->phase == completed || report->phase == interrupted || report->phase == failed;
    return !terminal || owner->pending() || report->authority != ExecutionAuthority::notOwned;
}
RgnStatus admissionStatus(const NavigationAdmission& value) noexcept {
    if (value.status == NavigationAdmissionStatus::ready)
        return rgnReady;
    if (value.status == NavigationAdmissionStatus::authorityUnresolved)
        return rgnAuthorityUnresolved;
    return value.problem.issue == NavigationIssue::none ? rgnRefused : wire(value.problem);
}
void reportPolicy(RgnFollowingAdmissionReport& output,
                  const NavigationFollowingReport& value) noexcept {
    output.guide = wireRevision(value.input);
    output.policy = wireRevision(value.policy);
    output.permissions = wireRevision(value.permissions);
    output.configuration = wireRevision(value.configuration);
    output.policyStatus = wire(value.status);
    output.policyWork = value.statistics.work;
    output.residentBytes = value.statistics.residentBytes;
    output.peakBytes = value.statistics.peakBytes;
    output.quotaControlBytes = value.statistics.quotaControlBytes;
    output.hasPolicyReport = 1;
}

RgnStatus admit(RgnPlan& plan,
                const RgnFollowingAdmissionInput& input,
                RgnFollowingAdmissionReport& output,
                NavigationFollowingInput following,
                WorkBudget& work,
                std::unique_ptr<WorkBudget>& sessionWork) {
    auto* owner = session(plan);
    auto result = owner
                      ? owner->follow(revision(input.execution), std::move(following), work)
                      : plan.plan->follow(
                            plan.execution, revision(input.execution), std::move(following), work);
    if (result.committed && owner)
        plan.incremental->executionWork = std::move(sessionWork);
    output.admission.committed = result.committed;
    if (const auto report = owner            ? owner->execution()
                            : plan.execution ? std::optional{plan.execution->report()}
                                             : std::nullopt) {
        executionReport(output.admission.execution, plan, {ExecutionEvent::none, *report});
        output.admission.hasExecution = 1;
    }
    if (result.following)
        reportPolicy(output, *result.following);
    return admissionStatus(result);
}
} // namespace

RgnStatus rgn_java::configurationStatus(ConfigurationStatus status) noexcept {
    switch (status) {
        case ConfigurationStatus::ready:
            return rgnReady;
        case ConfigurationStatus::workLimit:
            return rgnWorkLimit;
        case ConfigurationStatus::memoryLimit:
        case ConfigurationStatus::collectionLimit:
        case ConfigurationStatus::keyLimit:
            return rgnMemoryLimit;
        case ConfigurationStatus::allocationFailure:
            return rgnAllocationFailure;
        case ConfigurationStatus::callbackFailure:
            return rgnCallbackFailure;
        default:
            return rgnInvalid;
    }
}

RgnStatus rgn_java::configureOptions(NavigationSettings& values,
                                     const RgnNavigationOptions* options,
                                     WorkBudget& work) {
    if (!options)
        return rgnReady;
    if (options->smoothing) {
        const auto status = configureSmoothing(values, *options->smoothing, work);
        if (status != rgnReady)
            return status;
    }
    const auto* following = options->following;
    if (!following)
        return rgnReady;
    const auto& input = *following;
    if (!input.strategy.data || !input.strategy.bytes || !input.weights || !input.weightCount)
        return rgnInvalid;
    // Only the key is copied here. Weights remain a borrowed span until the
    // resolver validates and owns the table under maximumConfigurationBytes.
    // K key bytes use O(K) work and temporary storage before resolution.
    auto keyBytes = input.maximumKeyBytes;
    if (!chargeBytes(keyBytes, input.strategy.bytes, sizeof(char))
        || input.weightCount > input.maximumCandidates
        || input.weightCount > static_cast<uint64_t>(PTRDIFF_MAX) / sizeof(double))
        return rgnMemoryLimit;
    if (!work.consume(input.strategy.bytes))
        return rgnWorkLimit;
    values.steering = SteeringSettings{
        input.maximumSpeed,
        input.maximumAcceleration,
        input.arrivalRadius,
        input.slowingRadius,
        input.maximumSteeringTerms,
        input.maximumSteeringScratchBytes,
        input.fleeDistance ? std::optional{FleeSettings{*input.fleeDistance}} : std::nullopt,
        {},
        {}};
    values.following =
        NavigationFollowingSettings{{std::string(input.strategy.data, input.strategy.bytes),
                                     input.lookAheadDistance,
                                     input.maximumPhaseCost,
                                     input.maximumLookAheadPhases,
                                     input.maximumModels,
                                     input.maximumFixedJunctions,
                                     input.maximumCandidates,
                                     input.maximumKeyBytes,
                                     input.maximumScratchBytes,
                                     {},
                                     input.maximumRecoveryPhases},
                                    {input.weights, input.weightCount},
                                    input.maximumPolicyBytes};
    return validSteeringSettings(*values.steering)
                   && validPathFollowingSettings(values.following->selection)
               ? rgnReady
               : rgnInvalid;
}

NavigationConfigurationResult rgn_java::configuration(const NavigationSettings& settings,
                                                      RgnRevision request,
                                                      WorkBudget& work,
                                                      const RgnNavigationOptions* options) {
    if (!options || !options->following)
        return configuration(settings, request);
    const auto& limits = *options->following;
    auto maximumKeyBytes =
        std::max(settings.strategy.size(), static_cast<std::size_t>(limits.maximumKeyBytes));
    if (settings.smoothing) {
        for (const auto& key : settings.smoothing->strategies())
            maximumKeyBytes = std::max(maximumKeyBytes, key.size());
    }
    const auto revision = rgn_java::revision(request);
    return NavigationConfigurationBuilder()
        .common(settings, revision)
        .requestPolicy({})
        .resolve(revision,
                 {maximumKeyBytes, {}, limits.maximumCandidates, limits.maximumConfigurationBytes},
                 work,
                 *std::pmr::new_delete_resource());
}

extern "C" RgnStatus rgnFollowingGuide(RgnPlan* plan, RgnFollowingGuide* output) {
    if (!output)
        return rgnInvalid;
    *output = {};
    if (const auto status = access(plan); status != rgnReady)
        return status;
    const auto* configured = ownerConfiguration(*plan);
    if (!configured || !configured->values().following)
        return rgnUnsupported;
    const auto* guide = plan->prepared();
    if (!guide)
        return rgnAbsent;
    *output = {wireRevision(guide->revision()), guide->phases().size(), episode(*plan)};
    return rgnReady;
}

extern "C" RgnStatus rgnFollowingAdmit(RgnPlan* plan,
                                       const RgnFollowingAdmissionInput* input,
                                       RgnFollowingAdmissionReport* output) {
    if (!output)
        return rgnInvalid;
    *output = {};
    if (const auto status = access(plan); status != rgnReady)
        return status;
    const auto* configured = ownerConfiguration(*plan);
    if (!configured || !configured->values().following)
        return rgnUnsupported;
    if (!input || !validRevision(input->guide) || !validRevision(input->permissions)
        || !validRevision(input->policy) || !validRevision(input->execution)
        || (input->modelCount && !input->modelPhases)
        || (input->junctionCount && !input->fixedJunctions))
        return rgnInvalid;
    if (occupied(*plan))
        return rgnAuthorityUnresolved;
    const auto* guide = plan->prepared();
    if (guide && (guide->revision() != revision(input->guide) || episode(*plan) != input->episode))
        return rgnStale;
    const auto& limits = configured->values().following->selection;
    auto remaining = input->maximumPermissionBytes;
    if (guide
        && (input->modelCount > limits.maximumModels
            || input->junctionCount > limits.maximumFixedJunctions
            || !chargeBytes(
                remaining, input->modelCount, sizeof(std::shared_ptr<const MovementModel>))
            || !chargeBytes(remaining, input->junctionCount, sizeof(std::size_t))))
        return rgnMemoryLimit;
    const CallGuard call;
    QuotaResource conversion(input->maximumPermissionBytes, *std::pmr::new_delete_resource());
    try {
        WorkBudget planWork(input->work);
        auto sessionWork = session(*plan) ? std::make_unique<WorkBudget>(input->work) : nullptr;
        auto& work = sessionWork ? *sessionWork : planWork;
        // The session can adopt this budget. Its native execution still owns
        // it when the report is written. Plan preparation uses a local grant.
        struct ReportWork {
            const WorkBudget& work;
            uint64_t& output;
            ~ReportWork() {
                output = work.used();
            }
        } report{work, output->work};
        if (!guide)
            return admit(*plan, *input, *output, {}, work, sessionWork);
        if (!work.consume(input->modelCount) || !work.consume(input->junctionCount))
            return rgnWorkLimit;
        // M model representatives and F fences take O(M+F) work and bounded
        // temporary references/indices. Resolve against the actual guide;
        // the native policy validates unique models and ordered fences.
        std::pmr::vector<std::shared_ptr<const MovementModel>> models(&conversion);
        std::pmr::vector<std::size_t> fixed(&conversion);
        models.reserve(input->modelCount);
        fixed.reserve(input->junctionCount);
        const auto phases = guide->phases();
        for (std::size_t index = 0; index < input->modelCount; ++index) {
            const auto representative = input->modelPhases[index];
            if (representative >= phases.size())
                return rgnInvalid;
            models.push_back(phases[representative].model);
        }
        for (std::size_t index = 0; index < input->junctionCount; ++index)
            fixed.push_back(input->fixedJunctions[index]);
        return admit(*plan,
                     *input,
                     *output,
                     {steering_wire::sharedBuiltInSteeringRegistry(),
                      {revision(input->permissions), revision(input->guide), models, fixed},
                      revision(input->policy)},
                     work,
                     sessionWork);
    } catch (const std::bad_alloc&) {
        return conversion.exhausted() ? rgnMemoryLimit : rgnAllocationFailure;
    } catch (...) {
        return rgnNativeFailure;
    }
}

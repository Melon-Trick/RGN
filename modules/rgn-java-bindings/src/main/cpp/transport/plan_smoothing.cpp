// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "plan.h"
#include "smoothing_callback.h"
#include <rgn/support/quota_resource.h>
#include <algorithm>
#include <array>

namespace {
using namespace rgn;
using namespace rgn_java;

constexpr std::array smoothingKeys{smoothingAlgorithms::greedyShortcut,
                                   smoothingAlgorithms::catmullRom,
                                   smoothingAlgorithms::gradientDescent,
                                   hostSmoothingKey,
                                   smoothingAlgorithms::naturalCubic};
constexpr auto maximumKeyLength =
    std::ranges::max(smoothingKeys, {}, &std::string_view::size).size();

RgnStatus planSmoothingAccess(const RgnPlan* plan) noexcept {
    const auto status = access(plan);
    if (status != rgnReady)
        return status;
    if (plan->execution)
        return rgnRefused;
    if (!plan->plan || !plan->plan->configuration().values().smoothing)
        return rgnUnsupported;
    return plan->prepared() ? rgnReady : rgnAbsent;
}

RgnStatus sessionSmoothingAccess(const RgnPlan* plan) noexcept {
    if (const auto status = access(plan); status != rgnReady)
        return status;
    if (!plan->incremental || !plan->incremental->session->configuration().values().smoothing)
        return rgnUnsupported;
    return plan->prepared() ? rgnReady : rgnAbsent;
}
} // namespace

extern "C" RgnStatus rgnNavigationBuiltinKey(uint32_t family, uint32_t id, RgnSteeringKey* output) {
    using namespace rgn_java;
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output)
        return rgnInvalid;
    *output = {};
    std::string_view key;
    if (family == rgnAlgorithmSearch)
        key = strategyKey(id);
    else if (family == rgnAlgorithmIncremental)
        key = incrementalStrategyKey(id);
    else if (family == rgnAlgorithmSmoothing && id < smoothingKeys.size())
        key = smoothingKeys[id];
    if (key.empty())
        return rgnUnsupported;
    *output = {key.data(), key.size()};
    return rgnReady;
}

RgnNavigationSmoothingInfo rgn_java::smoothingInfo(const SmoothingSettings& value) noexcept {
    RgnNavigationSmoothingInfo result{};
    result.strategyCount = value.strategies().size();
    result.maximumPasses = value.maximumPasses;
    result.maximumAttempts = value.maximumAttempts;
    result.maximumSpan = value.maximumSpan;
    result.maximumModels = value.maximumModels;
    result.maximumFixedJunctions = value.maximumFixedJunctions;
    result.scratchBytes = value.maximumScratchBytes;
    result.outputBytes = value.maximumOutputBytes;
    if (value.gradient) {
        result.hasGradient = 1;
        result.maximumGradientIterations = value.gradient->maximumIterations;
        result.gradientFidelity = value.gradient->fidelityWeight;
        result.gradientStep = value.gradient->step;
        result.maximumDisplacement = value.gradient->maximumDisplacement;
        result.convergenceDistance = value.gradient->convergenceDistance;
    }
    if (value.natural) {
        result.hasNatural = 1;
        result.naturalMaximumDisplacement = value.natural->maximumDisplacement;
        result.maximumAccelerationError = value.natural->maximumAccelerationError;
    }
    return result;
}
RgnStatus rgn_java::configureSmoothingParameters(std::optional<SmoothingSettings>& settings,
                                                 const RgnSmoothingSettings& input) {
    if (input.reserved || input.naturalReserved || input.hasGradient > 1 || input.hasNatural > 1)
        return rgnInvalid;
    SmoothingSettings values{{},
                             input.maximumAttempts,
                             input.maximumSpan,
                             input.maximumModels,
                             input.maximumFixedJunctions,
                             input.maximumScratchBytes,
                             input.maximumOutputBytes};
    values.maximumPasses = input.maximumPasses;
    if (input.hasGradient)
        values.gradient = SmoothingGradientSettings{input.gradientFidelity,
                                                    input.gradientStep,
                                                    input.maximumDisplacement,
                                                    input.convergenceDistance,
                                                    input.maximumGradientIterations};
    if (input.hasNatural)
        values.natural = SmoothingNaturalSettings{input.naturalMaximumDisplacement,
                                                  input.maximumAccelerationError};
    settings = std::move(values);
    return rgnReady;
}

RgnStatus rgn_java::configureSmoothing(std::optional<SmoothingSettings>& settings,
                                       const RgnSmoothingSettings& input,
                                       WorkBudget& work) {
    if (input.reserved || input.naturalReserved || input.hasGradient > 1 || input.hasNatural > 1
        || !input.strategies || !input.strategyCount)
        return rgnInvalid;
    // For K selected passes, O(K) conversion work and payload. Charge the
    // wire ID, string record and a worst-case fixed key per entry before
    // allocating. Configuration ownership and native solver memory are separate.
    constexpr auto bytesPerStrategy = sizeof(uint32_t) + sizeof(std::string) + maximumKeyLength + 1;
    if (input.strategyCount > input.maximumPasses
        || input.strategyCount > input.maximumConfigurationBytes / bytesPerStrategy)
        return rgnMemoryLimit;
    if (!work.consume(input.strategyCount))
        return rgnWorkLimit;
    std::optional<SmoothingSettings> decoded;
    if (const auto status = configureSmoothingParameters(decoded, input); status != rgnReady)
        return status;
    auto& values = *decoded;
    values.chain.reserve(input.strategyCount);
    for (const auto id : std::span(input.strategies, input.strategyCount)) {
        if (id >= smoothingKeys.size())
            return rgnUnsupported;
        values.chain.emplace_back(smoothingKeys[id]);
    }
    if (!validSmoothingSettings(values))
        return rgnInvalid;
    settings = std::move(values);
    return rgnReady;
}

RgnStatus rgn_java::configureSmoothing(NavigationSettings& settings,
                                       const RgnSmoothingSettings& input,
                                       WorkBudget& work) {
    return configureSmoothing(settings.smoothing, input, work);
}

RgnStatus rgnPlanSmoothingRevision(RgnPlan* plan, RgnRevision* sequence) {
    if (!sequence)
        return rgnInvalid;
    *sequence = {};
    const auto status = planSmoothingAccess(plan);
    if (status == rgnReady) {
        const auto value = plan->prepared()->revision();
        *sequence = {value.identity, value.revision};
    }
    return status;
}

RgnStatus rgnSessionSmoothingRevision(RgnPlan* plan, RgnSessionSmoothingRevision* output) {
    if (!output)
        return rgnInvalid;
    *output = {};
    if (const auto status = sessionSmoothingAccess(plan); status != rgnReady)
        return status;
    const auto sequence = plan->prepared()->revision();
    *output = {{sequence.identity, sequence.revision},
               plan->incremental->session->report().search.episode};
    return rgnReady;
}

namespace {
bool protectedTransfer(const RgnPlan& plan, const MovementModel* model) noexcept {
    return model
           && (model == plan.smoothingTransfers[0].get()
               || model == plan.smoothingTransfers[1].get());
}

RgnStatus smoothingJunctions(const RgnPlan& plan,
                             std::span<const PreparedMovementPhase> phases,
                             std::span<const uint64_t> requested,
                             std::size_t maximum,
                             WorkBudget& work,
                             std::pmr::vector<std::size_t>& output) {
    if (!plan.smoothingTransfers.front()) {
        if (!requested.empty())
            output.assign(requested.begin(), requested.end());
        return rgnReady;
    }
    uint64_t previous{};
    for (const auto index : requested) {
        if (index <= previous || index >= phases.size())
            return rgnInvalid;
        previous = index;
    }
    // P prepared phases and F caller boundaries. Merge in O(P + F) time
    // using constant cursor storage. The vector's allocations, including any
    // growth, share the explicit input quota with the converted model list.
    // Fixed boundaries are unique even for adjacent transfers or overlaps.
    auto cursor = requested.begin();
    for (std::size_t boundary = 1; boundary < phases.size(); ++boundary) {
        if (!work.consume(1))
            return rgnWorkLimit;
        const bool fixed = cursor != requested.end() && *cursor == boundary;
        if (fixed)
            ++cursor;
        if (fixed || protectedTransfer(plan, phases[boundary - 1].model.get())
            || protectedTransfer(plan, phases[boundary].model.get())) {
            if (output.size() >= maximum)
                return rgnMemoryLimit;
            output.push_back(boundary);
        }
    }
    return rgnReady;
}

RgnStatus smooth(RgnPlan& plan,
                 auto& owner,
                 const RgnSmoothingInput* input,
                 RgnSmoothingCallback callback,
                 void* user,
                 RgnSmoothingReport& output,
                 const SmoothingRegistry* selected = nullptr) {
    const auto finish = [&](RgnStatus status) {
        planReport(output.plan, plan, wire(owner.report()));
        output.hasPlanReport = 1;
        return output.status = status;
    };
    if (!input || input->reserved || input->allowReshape > 1 || !input->permissions.identity
        || !input->permissions.revision || (input->modelCount && !input->modelPhases)
        || (input->junctionCount && !input->fixedJunctions))
        return finish(rgnInvalid);
    const auto& sequence = *owner.prepared();
    const auto current = sequence.revision();
    if (revision(input->sequence) != current)
        return finish(rgnStale);
    if (input->output.identity != current.identity || input->output.revision <= current.revision)
        return finish(rgnInvalid);

    const auto& limits = *owner.configuration().values().smoothing;
    using Model = std::shared_ptr<const MovementModel>;
    if (input->modelCount > limits.maximumModels
        || input->junctionCount > limits.maximumFixedJunctions
        || input->modelCount > input->maximumInputBytes / sizeof(Model)
        || input->junctionCount > (input->maximumInputBytes - input->modelCount * sizeof(Model))
                                      / sizeof(std::size_t))
        return finish(rgnMemoryLimit);
    WorkBudget work(input->work);
    const auto complete = [&](RgnStatus status) {
        output.work = work.used();
        return finish(status);
    };
    if (!work.consume(input->modelCount) || !work.consume(input->junctionCount))
        return complete(rgnWorkLimit);

    const CallGuard call;
    QuotaResource memory(input->maximumInputBytes, *std::pmr::new_delete_resource());
    try {
        // M selected model objects and F fixed boundaries use O(M + F)
        // conversion work and payload. Phase lookup is O(1) and exact even
        // when different models share a revision. The plan owns the phases.
        std::pmr::vector<Model> models(&memory);
        models.reserve(input->modelCount);
        for (std::size_t i = 0; i < input->modelCount; ++i) {
            const auto index = input->modelPhases[i];
            if (index >= sequence.phases().size())
                return complete(rgnInvalid);
            const auto& model = sequence.phases()[index].model;
            if (protectedTransfer(plan, model.get()))
                return complete(rgnRefused);
            models.push_back(model);
        }
        std::pmr::vector<std::size_t> junctions(&memory);
        junctions.reserve(input->junctionCount);
        if (const auto status = smoothingJunctions(plan,
                                                   sequence.phases(),
                                                   {input->fixedJunctions, input->junctionCount},
                                                   limits.maximumFixedJunctions,
                                                   work,
                                                   junctions);
            status != rgnReady)
            return complete(status);
        std::optional<SmoothingRegistry> fallback;
        if (!selected) {
            fallback.emplace();
            if (callback && !addSmoothing(*fallback, std::string(hostSmoothingKey), callback, user))
                return complete(rgnInvalid);
            selected = &*fallback;
        }
        const auto result = owner.smooth(
            *selected,
            {revision(input->permissions), models, junctions, current, input->allowReshape != 0},
            revision(input->output),
            work);
        output.attempts = result.report.statistics.attempts;
        output.completedPasses = result.report.statistics.completedPasses;
        output.peakScratchBytes = result.report.statistics.peakScratchBytes;
        output.outputBytes = result.report.statistics.sequence.residentBytes;
        output.changed = result.report.changed ? 1U : 0U;
        output.committed = result.committed ? 1U : 0U;
        return complete(result.problem.issue == NavigationIssue::none ? wire(result.report.status)
                                                                      : wire(result.problem));
    } catch (const std::bad_alloc&) {
        return complete(memory.exhausted() ? rgnMemoryLimit : rgnAllocationFailure);
    } catch (...) {
        return complete(rgnNativeFailure);
    }
}
} // namespace

RgnStatus rgnPlanSmooth(RgnPlan* plan, const RgnSmoothingInput* input, RgnSmoothingReport* output) {
    return rgnPlanSmoothWithHost(plan, input, nullptr, nullptr, output);
}

RgnStatus rgnPlanSmoothWithHost(RgnPlan* plan,
                                const RgnSmoothingInput* input,
                                RgnSmoothingCallback callback,
                                void* user,
                                RgnSmoothingReport* output) {
    if (!output)
        return rgnInvalid;
    *output = {};
    if (const auto status = planSmoothingAccess(plan); status != rgnReady)
        return output->status = status;
    return smooth(*plan, *plan->plan, input, callback, user, *output);
}

RgnStatus rgnSessionSmooth(RgnPlan* plan,
                           uint64_t episode,
                           const RgnSmoothingInput* input,
                           RgnSmoothingReport* output) {
    return rgnSessionSmoothWithHost(plan, episode, input, nullptr, nullptr, output);
}

RgnStatus rgnSessionSmoothWithHost(RgnPlan* plan,
                                   uint64_t episode,
                                   const RgnSmoothingInput* input,
                                   RgnSmoothingCallback callback,
                                   void* user,
                                   RgnSmoothingReport* output) {
    if (!output)
        return rgnInvalid;
    *output = {};
    const auto status = sessionSmoothingAccess(plan);
    if (status != rgnReady && status != rgnAbsent)
        return output->status = status;
    auto& session = *plan->incremental->session;
    if (episode != session.report().search.episode)
        return output->status = rgnStale;
    if (status != rgnReady)
        return output->status = status;
    return smooth(*plan, session, input, callback, user, *output);
}

RgnStatus rgnPlanSmoothWithRegistry(RgnPlan* plan,
                                    const RgnSmoothingInput* input,
                                    const RgnSmoothingRegistry* registry,
                                    RgnSmoothingReport* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output)
        return rgnInvalid;
    *output = {};
    const SmoothingRegistry* selected{};
    if (const auto status = borrowSmoothingRegistry(registry, selected); status != rgnReady)
        return output->status = status;
    if (const auto status = planSmoothingAccess(plan); status != rgnReady)
        return output->status = status;
    return smooth(*plan, *plan->plan, input, nullptr, nullptr, *output, selected);
}
RgnStatus rgnSessionSmoothWithRegistry(RgnPlan* plan,
                                       uint64_t episode,
                                       const RgnSmoothingInput* input,
                                       const RgnSmoothingRegistry* registry,
                                       RgnSmoothingReport* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output)
        return rgnInvalid;
    *output = {};
    const SmoothingRegistry* selected{};
    if (const auto status = borrowSmoothingRegistry(registry, selected); status != rgnReady)
        return output->status = status;
    const auto status = sessionSmoothingAccess(plan);
    if (status != rgnReady && status != rgnAbsent)
        return output->status = status;
    auto& session = *plan->incremental->session;
    if (episode != session.report().search.episode)
        return output->status = rgnStale;
    if (status != rgnReady)
        return output->status = status;
    return smooth(*plan, session, input, nullptr, nullptr, *output, selected);
}

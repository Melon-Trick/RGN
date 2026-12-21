// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "guide_preparation.h"
#include <algorithm>
#include <stdexcept>

namespace rgn::studio::navigation_detail {
std::string_view modelKey(const NavigationConfiguration& profile,
                          const MovementModel& model) noexcept {
    for (const auto& selected : profile.movements())
        if (selected.entry->choice().model.get() == &model)
            return selected.entry->key();
    return {};
}
std::size_t allowedGuideModels(const NavigationConfiguration& configuration,
                               std::span<const std::string> keys,
                               std::span<std::shared_ptr<const MovementModel>> output) {
    // K host permission keys, M selected movements: O(K*M) lookup, O(K) copied
    // handles into caller's fixed stack buffer; no geometry/program copy.
    std::size_t count{};
    for (const auto& key : keys) {
        const auto selected =
            std::find_if(configuration.movements().begin(),
                         configuration.movements().end(),
                         [&](const auto& value) { return value.entry->key() == key; });
        if (selected == configuration.movements().end() || count == output.size())
            throw std::runtime_error("Motion permission outside host profile");
        output[count++] = selected->entry->choice().model;
    }
    return count;
}

MixedGuideJunctions mixedGuideJunctions(const MovementSequence& sequence,
                                        const NavigationConfiguration& configuration,
                                        WorkBudget& work) {
    MixedGuideJunctions result;
    // For the two Studio ports, finding the model and fencing P prepared
    // phases cost O(M+P) time for M resolved movements and O(1) stack storage.
    // Each consumer scans its own input revision; no cached pre-smoothing ordinals.
    const auto movements = configuration.movements();
    const auto transfer = std::ranges::find_if(movements, [](const auto& selected) {
        return selected.entry->key() == simulation::demonstration::keys::transfer;
    });
    if (transfer == movements.end()) {
        result.problem = {NavigationIssue::invalidSettings,
                          SearchSourceStatus::ready,
                          SearchCreationStatus::ready,
                          MovementStatus::invalidSettings};
        return result;
    }
    const auto* model = transfer->entry->choice().model.get();
    const auto phases = sequence.phases();
    if (!work.consume(phases.size())) {
        result.problem = {NavigationIssue::workLimit,
                          SearchSourceStatus::ready,
                          SearchCreationStatus::ready,
                          MovementStatus::workLimit};
        return result;
    }
    for (std::size_t i = 0; i < phases.size(); ++i) {
        if (phases[i].model.get() != model)
            continue;
        for (const auto boundary : {i, i + 1}) {
            if (!boundary || boundary == phases.size()
                || (result.size && result.boundaries[result.size - 1] == boundary))
                continue;
            if (result.size == result.boundaries.size()) {
                result.problem = {NavigationIssue::unsupported,
                                  SearchSourceStatus::ready,
                                  SearchCreationStatus::ready,
                                  MovementStatus::unsupported};
                return result;
            }
            result.boundaries[result.size++] = boundary;
        }
    }
    return result;
}

NavigationSmoothing smoothGuide(NavigationPlan& plan,
                                const NavigationConfiguration& configuration,
                                const JourneySettings& settings,
                                SourceRevision permissions,
                                SourceRevision output,
                                WorkBudget& work) {
    const auto before = work.used();
    const auto* sequence = plan.prepared();
    NavigationSmoothing refusal;
    refusal.report.permissions = permissions;
    refusal.report.output = output;
    refusal.report.configuration = configuration.provenance().effective;
    if (!sequence) {
        refusal.report.status = MovementStatus::invalidInput;
        refusal.problem = {NavigationIssue::invalidInput};
        return refusal;
    }
    std::array<std::shared_ptr<const MovementModel>, modelKeys.size()> allowed{};
    const auto count = allowedGuideModels(configuration, settings.smoothing.models, allowed);
    const auto fixed = settings.mixed ? mixedGuideJunctions(*sequence, configuration, work)
                                      : MixedGuideJunctions{};
    if (fixed.problem.issue != NavigationIssue::none) {
        refusal.report.status = fixed.problem.movement;
        refusal.report.input = sequence->revision();
        refusal.problem = fixed.problem;
        refusal.work = work.used() - before;
        return refusal;
    }
    SmoothingRegistry registry;
    auto result = plan.smooth(registry,
                              {permissions,
                               std::span(allowed).first(count),
                               fixed.view(),
                               sequence->revision(),
                               settings.smoothing.allowReshape},
                              output,
                              work);
    result.work = work.used() - before;
    return result;
}
}

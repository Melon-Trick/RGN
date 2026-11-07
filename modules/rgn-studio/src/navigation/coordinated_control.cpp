// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "coordinated_control.h"
#include "frame_clock.h"
#include <limits>
#include <utility>

namespace rgn::studio {
namespace {
bool physical(JourneyPhase phase) noexcept {
    return phase == JourneyPhase::ready || phase == JourneyPhase::executing
           || phase == JourneyPhase::stopping;
}
}

CoordinatedControl::CoordinatedControl(PreviewScene& scene,
                                       SceneBuilders builders,
                                       JourneySettings settings,
                                       CoordinatedJourneySettings options,
                                       std::pmr::memory_resource& memory)
    : scene_(scene), builders_(builders), memory_(memory),
      journey_(scene, std::move(settings), options, memory), guide_(&memory) {}

bool CoordinatedControl::request(JourneyAction action) noexcept {
    if (edit_ || action_ != JourneyAction::none)
        return false;
    const auto phase = journey_.phase();
    switch (action) {
        case JourneyAction::planForward:
        case JourneyAction::planReverse:
            if (!journey_.released() || phase == JourneyPhase::planning)
                return false;
            break;
        case JourneyAction::play:
        case JourneyAction::step:
            if (!physical(phase))
                return false;
            break;
        case JourneyAction::pause:
            if (!playing_)
                return false;
            break;
        case JourneyAction::interrupt:
            if (phase != JourneyPhase::planning && !physical(phase))
                return false;
            break;
        case JourneyAction::none:
            return false;
    }
    action_ = action;
    return true;
}

void CoordinatedControl::frame(double elapsed) {
    if (editPhase_ == EditPhase::queued) {
        journey_.interrupt();
        editPhase_ = EditPhase::waitingForStop;
        playing_ = journey_.phase() == JourneyPhase::stopping;
    }
    if (edit_ && journey_.released()) {
        publishEdit();
        return;
    }
    switch (std::exchange(action_, JourneyAction::none)) {
        case JourneyAction::planForward:
            backlog_ = 0;
            playing_ = false;
            invalidClock_ = false;
            clearGuide();
            journey_.plan(false);
            break;
        case JourneyAction::planReverse:
            backlog_ = 0;
            playing_ = false;
            invalidClock_ = false;
            clearGuide();
            journey_.plan(true);
            break;
        case JourneyAction::play:
            playing_ = true;
            break;
        case JourneyAction::pause:
            playing_ = false;
            break;
        case JourneyAction::step:
            playing_ = false;
            journey_.step();
            if (journey_.phase() == JourneyPhase::planning && !journey_.prepared(0))
                clearGuide();
            return;
        case JourneyAction::interrupt:
            journey_.interrupt();
            playing_ = journey_.phase() == JourneyPhase::stopping;
            break;
        case JourneyAction::none:
            break;
    }
    if (journey_.phase() == JourneyPhase::planning) {
        journey_.step();
        if (journey_.phase() != JourneyPhase::planning && guide_.empty() && !guideLimited_)
            rebuildGuide();
        return;
    }
    if (playing_ && physical(journey_.phase())) {
        invalidClock_ = !advanceFrameClock(
            elapsed,
            settings(),
            backlog_,
            [&] { return physical(journey_.phase()); },
            [&] { return journey_.observations()[0].time; },
            [&] { journey_.step(); });
    }
    if (journey_.phase() == JourneyPhase::planning) {
        if (!journey_.prepared(0))
            clearGuide();
    } else if (invalidClock_ || !physical(journey_.phase()))
        playing_ = false;
    if (edit_) {
        if (journey_.released())
            publishEdit();
        else if (!playing_)
            finishEdit(EditIssue::bodyState);
    }
}

bool CoordinatedControl::disturb(std::size_t member, Vec3 impulse) {
    return !edit_ && action_ == JourneyAction::none && journey_.disturb(member, impulse);
}

bool CoordinatedControl::requestEdit(const PreviewDefinition& definition,
                                     const JourneySettings& draft) {
    if (edit_ || action_ != JourneyAction::none)
        return false;
    if (definition.domain != scene_.definition().domain || definition.domain == SceneDomain::mixed
        || bool(draft.volume) != (definition.domain == SceneDomain::volume) || draft.mixed
        || draft.smoothing.enabled || draft.following.enabled
        || draft.strategy.size() > draft.maximumStrategyKeyLength
        || (draft.volume
            && draft.volume->variants.size()
                   > draft.volume->source.maximumRetainedBytes / sizeof(VolumeMovementVariant))) {
        finishEdit(EditIssue::settings);
        return false;
    }
    if (!fitsSceneGeometry(definition)) {
        finishEdit(EditIssue::geometryLimit);
        return false;
    }
    try {
        edit_.emplace(Edit{definition, draft});
    } catch (const std::bad_alloc&) {
        finishEdit(EditIssue::allocation);
        return false;
    }
    editPhase_ = EditPhase::queued;
    editIssue_ = EditIssue::none;
    return true;
}

void CoordinatedControl::publishEdit() {
    const auto current = scene_.revision();
    if (current.revision == std::numeric_limits<std::uint64_t>::max()) {
        finishEdit(EditIssue::revisionExhausted);
        return;
    }
    try {
        PreviewScene candidate(std::move(edit_->definition),
                               builders_,
                               {current.identity, current.revision + 1},
                               memory_);
        const auto issue = journey_.replaceScene(std::move(candidate), std::move(edit_->settings));
        if (issue == EditIssue::none) {
            clearGuide();
            backlog_ = 0;
            playing_ = false;
            invalidClock_ = false;
        }
        finishEdit(issue);
    } catch (const std::bad_alloc&) {
        finishEdit(EditIssue::allocation);
    } catch (const std::exception&) {
        finishEdit(EditIssue::buildOrDefinition);
    }
}

void CoordinatedControl::finishEdit(EditIssue issue) noexcept {
    edit_.reset();
    editIssue_ = issue;
    editPhase_ = issue == EditIssue::none ? EditPhase::published : EditPhase::refused;
}

void CoordinatedControl::clearGuide() noexcept {
    guide_.clear();
    if (guide_.capacity() > settings().maximumPreviewBytes / sizeof(PredictionSegment))
        std::pmr::vector<PredictionSegment>(&memory_).swap(guide_);
    firstSegments_ = 0;
    guideLimited_ = false;
}

void CoordinatedControl::rebuildGuide() {
    const auto* first = journey_.prepared(0);
    const auto* second = journey_.prepared(1);
    const auto firstCount = first ? first->phases().size() : 0;
    const auto secondCount = second ? second->phases().size() : 0;
    const auto limit = settings().maximumPreviewBytes / sizeof(PredictionSegment);
    if (firstCount > limit || secondCount > limit - firstCount) {
        guideLimited_ = true;
        return;
    }
    try {
        // One segment per prepared phase, O(P) time and retained space under
        // one cap for both bodies. A redraw borrows spans with no route copy.
        guide_.reserve(firstCount + secondCount);
        if (guide_.capacity() > limit) {
            std::pmr::vector<PredictionSegment>(&memory_).swap(guide_);
            guideLimited_ = true;
            return;
        }
        const auto& definition = scene_.definition();
        const auto origin = definition.domain == SceneDomain::volume ? definition.origin : Vec3{};
        for (const auto* route : {first, second})
            if (route)
                for (const auto& phase : route->phases()) {
                    const auto& request = phase.candidate.request();
                    guide_.push_back(
                        {request.initial.position + origin, request.terminal.position + origin, 0});
                }
        firstSegments_ = firstCount;
    } catch (const std::bad_alloc&) {
        clearGuide();
        guideLimited_ = true;
    }
}

JourneyReport CoordinatedControl::report() const noexcept {
    const auto source = journey_.report();
    const std::string_view problem = invalidClock_   ? "Horloge de simulation invalide"
                                     : guideLimited_ ? "Guides masques par le quota d'affichage"
                                                     : "";
    return {.phase = source.phase,
            .playing = playing_,
            .pending = edit_.has_value() || action_ != JourneyAction::none,
            .navigationWork = source.planningWork,
            .physicalWork = source.physicalWork,
            .backlog = backlog_,
            .action = source.settledSlots,
            .problem = problem,
            .search = source.calendar,
            .execution = source.execution,
            .coordination = static_cast<const CoordinationInspection&>(source)};
}

JourneyView CoordinatedControl::view() const noexcept {
    auto observed = journey_.observations();
    if (scene_.definition().domain == SceneDomain::volume)
        for (auto& body : observed)
            body.state.position = body.state.position + scene_.definition().origin;
    const std::span<const PredictionSegment> guide = guide_;
    return {observed[0], guide.first(firstSegments_), observed[1], guide.subspan(firstSegments_)};
}

EditReport CoordinatedControl::editReport() const noexcept {
    return {editPhase_, editIssue_, scene_.revision()};
}
const JourneySettings& CoordinatedControl::settings() const noexcept {
    return journey_.settings();
}
const NavigationConfiguration& CoordinatedControl::configuration() const noexcept {
    return journey_.configuration();
}
} // namespace rgn::studio

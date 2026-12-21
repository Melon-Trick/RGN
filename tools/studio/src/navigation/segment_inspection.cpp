// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "segment_inspection.h"
#include "detail/guide_preparation.h"
#include <algorithm>

namespace rgn::studio {
SegmentInspection::SegmentInspection(const NavigationConfiguration& profile,
                                     std::size_t bytes,
                                     std::pmr::memory_resource& upstream)
    : profile_(profile), memory_(bytes, upstream), options_(&memory_), path_(&memory_),
      phases_(&memory_), effects_(&memory_) {}

void SegmentInspection::evaluated(const MovementTransition& link,
                                  MovementRefusal reason,
                                  std::optional<double> score) noexcept {
    if (truncated_)
        return;
    // O(M) for M configured models, amortized O(1) append. Account for both
    // allocations during growth. A full buffer never retries on later offers.
    try {
        options_.push_back({link.from,
                            link.target,
                            link.action,
                            navigation_detail::modelKey(profile_, *link.model),
                            link.request.terminal.position,
                            reason,
                            score});
    } catch (...) {
        truncated_ = true;
    }
}
void SegmentInspection::selected(std::span<const SearchPathStep> path) noexcept {
    try {
        path_.assign(path.begin(), path.end());
    } catch (...) {
        truncated_ = true;
    }
}
void SegmentInspection::guide(const MovementSequence& guide) noexcept {
    try {
        // O(P*M) for P phases, M model keys. Match by actual endpoints after
        // smoothing. A reshaped phase never inherits evidence by index alone.
        const auto count = guide.phases().size();
        const bool original = phases_.empty() && !truncated_;
        const bool sameCount = count == phases_.size();
        phases_.resize(count);
        for (std::size_t i = 0; i < count; ++i) {
            auto& previous = phases_[i];
            const auto& phase = guide.phases()[i];
            const auto& request = phase.candidate.request();
            const auto model = navigation_detail::modelKey(profile_, *phase.model);
            const bool unchanged = sameCount && !model.empty() && previous.model == model
                                   && previous.from == request.initial
                                   && previous.to == request.terminal
                                   && previous.duration == request.duration;
            if (!unchanged) {
                const auto edge =
                    original && path_.size() == count + 1 ? std::optional{i} : std::nullopt;
                previous = {model, request.initial, request.terminal, request.duration, edge};
            }
        }
    } catch (...) {
        phases_.clear();
        truncated_ = true;
    }
}
void SegmentInspection::submitted(const MovementCommand& command, std::size_t phase) noexcept {
    execution_ = command.execution();
    pending_ = InspectedEffect{phase,
                               command.sequence(),
                               command.kind(),
                               command.candidate().modelRevision(),
                               command.candidate().request().terminal.position,
                               command.end(),
                               ExecutionReceiptStatus::unknown,
                               ExecutionIssue::none,
                               {},
                               0,
                               false};
}
void SegmentInspection::settled(const ExecutionReceipt& receipt,
                                const ExecutionUpdate& update) noexcept {
    if (!pending_ || receipt.execution != execution_ || receipt.sequence != pending_->sequence
        || update.event == ExecutionEvent::ignored
        || update.event == ExecutionEvent::awaitingReceipt
        || receipt.status == ExecutionReceiptStatus::unknown || !receipt.observation)
        return;
    auto& effect = *pending_;
    effect.status = receipt.status;
    effect.observed = receipt.observation->state;
    effect.version = receipt.observation->version;
    effect.issue = update.report.problem.issue;
    effect.deviation =
        effect.status == ExecutionReceiptStatus::applied
        && effect.kind != MovementCommandKind::interrupt
        && (effect.issue == ExecutionIssue::deviation || update.report.recoveryNeeded);
    if (!truncated_) {
        try {
            effects_.push_back(effect);
        } catch (...) {
            truncated_ = true;
        }
    }
    pending_.reset();
}

SegmentReplay::SegmentReplay(std::span<const InspectedEffect> reference, std::size_t maximumBytes)
    : memory_(maximumBytes, *std::pmr::new_delete_resource()),
      reference_(reference.begin(), reference.end(), &memory_) {}
std::optional<SegmentDifference> SegmentReplay::compare(std::span<const InspectedEffect> current,
                                                        bool finished) const noexcept {
    using Cause = SegmentDifference::Cause;
    // O(N) ordered comparison on demand, O(1) scratch. Absolute observation
    // versions identify a run and must not be equated across executions.
    const auto count = std::min(current.size(), reference_.size());
    for (std::size_t i = 0; i < count; ++i) {
        const auto& a = reference_[i];
        const auto& b = current[i];
        if (a.phase != b.phase || a.sequence != b.sequence || a.kind != b.kind || a.model != b.model
            || a.target != b.target || a.end != b.end)
            return SegmentDifference{i, b.phase, Cause::command};
        if (a.status != b.status || a.issue != b.issue || a.deviation != b.deviation)
            return SegmentDifference{i, b.phase, Cause::receipt};
        if (a.observed != b.observed)
            return SegmentDifference{i, b.phase, Cause::observation};
    }
    if (current.size() > count || (finished && reference_.size() > count))
        return SegmentDifference{count,
                                 current.size() > count ? current[count].phase
                                                        : reference_[count].phase,
                                 Cause::length};
    return {};
}
}

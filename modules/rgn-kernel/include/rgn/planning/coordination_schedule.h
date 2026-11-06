// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/planning/search.h>

namespace rgn {
struct CoordinationSlot {
    std::uint64_t index;
    double begin, end;
    // Number of completed legs at the beginning of this slot, in member order.
    std::span<const std::uint64_t> progress;
    std::optional<std::size_t> movingMember; // Empty requests a physical hold for every member.
};

struct CoordinationSlotCheck {
    SearchSourceStatus status;
    bool admissible;
};

// Immutable planning view. A ready/admissible answer must account for the
// whole slot, including every wait, the moving body's declared next leg,
// actual commitments, applicable contingencies and bounded external actors.
// ready/false excludes just this slot under the declared model. A gap in
// observations or coverage is missingData, not a rejected or clear slot.
// No effects, reentry, ownership changes or retained context/slot spans.
class CoordinationScheduleWorld {
public:
    virtual ~CoordinationScheduleWorld() = default;
    virtual SourceRevision revision() const noexcept = 0;
    virtual CoordinationSlotCheck check(const CoordinationSlot&, WorkContext&) = 0;
    // Controls whether exhaustion proves noPath in the declared horizon.
    virtual SearchSourceStatus exhaustionStatus() const noexcept = 0;
};

struct CoordinationScheduleSettings {
    double startTime, slotDuration, clockTolerance;
    std::size_t maximumMembers;
    std::uint64_t maximumSlots;
};
struct CoordinationScheduleBuild;
struct CoordinationSlotRead {
    SearchSourceStatus status;
    std::optional<CoordinationSlot> slot;
};

// Implicit schedule of ordered legs with at most one moving member per slot.
// Start at state zero. Action zero is a joint hold; member i uses action i+1.
// Each edge costs one slot. The shared registry owns search state, frontier,
// path and their limits. This view borrows immutable leg counts and world;
// the supplied revision covers those inputs, their identities and the clock.
// The result ranks tentative slots. Real admission uses fresh observations
// and the existing movement authority/permit checks before any effect.
class CoordinationSchedule final : public SearchSpace {
public:
    static CoordinationScheduleBuild build(CoordinationScheduleWorld&,
                                           std::span<const std::uint64_t> legCounts,
                                           const CoordinationScheduleSettings&,
                                           SourceRevision,
                                           WorkBudget&) noexcept;
    SourceRevision revision() const noexcept override;
    SearchEvaluation evaluate(SearchState, WorkContext&) override;
    SearchSourceStatus expand(SearchState, SearchTransitionSink&, WorkContext&) override;
    SearchSourceStatus exhaustionStatus() const noexcept override;
    std::span<const std::uint64_t> legCounts() const noexcept {
        return legs_;
    }
    double clockTolerance() const noexcept {
        return settings_.clockTolerance;
    }
    // Read an edge of the unchanged, complete copied path from this report.
    // Decoded progress borrows caller storage. Refusals leave it unchanged.
    [[nodiscard]] CoordinationSlotRead readSlot(const SearchReport&,
                                                std::span<const SearchPathStep>,
                                                std::size_t index,
                                                std::span<std::uint64_t> progress,
                                                WorkBudget&) const noexcept;

private:
    CoordinationSchedule(CoordinationScheduleWorld&,
                         std::span<const std::uint64_t>,
                         const CoordinationScheduleSettings&,
                         SourceRevision,
                         SourceRevision worldRevision,
                         std::uint64_t width) noexcept;
    SearchSourceStatus health(const WorkBudget&) const noexcept;

    CoordinationScheduleWorld& world_;
    std::span<const std::uint64_t> legs_;
    CoordinationScheduleSettings settings_;
    SourceRevision revision_, worldRevision_;
    std::uint64_t width_;
};

struct CoordinationScheduleBuild {
    SearchSourceStatus status;
    std::optional<CoordinationSchedule> schedule;
};
} // namespace rgn

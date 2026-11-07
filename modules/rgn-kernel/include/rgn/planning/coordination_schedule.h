// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/planning/search.h>
#include <variant>

namespace rgn {
// Bit i selects member i in an explicitly proposed simultaneous subgroup.
struct CoordinationSubgroup {
    std::uint64_t mask;
};

// Hold, single member, advance every unfinished member, or a subgroup.
// The span alternative borrows the immutable leg counts for this schedule.
using CoordinationAdvance =
    std::variant<std::monostate, std::size_t, std::span<const std::uint64_t>, CoordinationSubgroup>;

struct CoordinationSlot {
    std::uint64_t index;
    double begin, end;
    // Number of completed legs at the beginning of this slot, in member order.
    std::span<const std::uint64_t> progress;
    CoordinationAdvance advance{};

    [[nodiscard]] bool holds() const noexcept {
        return std::holds_alternative<std::monostate>(advance);
    }
    [[nodiscard]] bool moves(std::size_t member) const noexcept {
        if (const auto* single = std::get_if<std::size_t>(&advance))
            return member == *single;
        if (const auto* group = std::get_if<CoordinationSubgroup>(&advance))
            return member < progress.size() && member < 64
                   && (group->mask & (std::uint64_t{1} << member)) != 0;
        const auto* legs = std::get_if<std::span<const std::uint64_t>>(&advance);
        return legs && member < progress.size() && member < legs->size()
               && progress[member] < (*legs)[member];
    }
    [[nodiscard]] std::optional<std::size_t> movingMember() const noexcept {
        if (const auto* single = std::get_if<std::size_t>(&advance))
            return *single;
        return {};
    }
};

struct CoordinationSlotCheck {
    SearchSourceStatus status;
    bool admissible;
};

// Immutable planning view. A ready/admissible answer must account for the
// whole slot, including every wait, each moving body's declared next leg,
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
    bool simultaneous{};
    bool progressingPrefix{};
    // Optional sorted, distinct proper subsets of at least two members.
    // Caller-owned and immutable for the schedule lifetime. The explicit
    // list bounds proposals per expansion; validation and search charge work.
    std::span<const CoordinationSubgroup> subgroups{};
    // Alternatively, bound automatic proper subsets per state. Zero disables.
    // Exhaustion can report unsupported when this bound excludes choices.
    std::uint64_t maximumAutomaticSubgroups{};
};
struct CoordinationScheduleBuild;
struct CoordinationSlotRead {
    SearchSourceStatus status;
    std::optional<CoordinationSlot> slot;
};

// Implicit schedule of ordered legs. Start at state zero. Action zero is a
// joint hold; member i uses action i+1. Simultaneous mode adds one action
// (member count + 1) advancing all unfinished members, if at least two remain.
// Further actions identify configured subgroups in list order or automatic
// proposals in deterministic order at their source state.
// Complete mode minimizes slot count. Prefix mode also accepts a nonempty
// advance at the horizon and ranks it by G+1 minus advances per slot.
// The shared registry owns search state, frontier,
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
                         std::uint64_t width,
                         bool completeProposals) noexcept;
    SearchSourceStatus health(const WorkBudget&) const noexcept;
    bool goal(std::uint64_t index, std::uint64_t packed) const noexcept;

    CoordinationScheduleWorld& world_;
    std::span<const std::uint64_t> legs_;
    CoordinationScheduleSettings settings_;
    SourceRevision revision_, worldRevision_;
    std::uint64_t width_;
    bool completeProposals_;
};

struct CoordinationScheduleBuild {
    SearchSourceStatus status;
    std::optional<CoordinationSchedule> schedule;
};
} // namespace rgn

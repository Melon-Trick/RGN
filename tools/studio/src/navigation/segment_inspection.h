// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/navigation/navigation.h>
#include <rgn/support/quota_resource.h>
#include <vector>

namespace rgn::studio {
struct InspectedOption {
    SearchState from, target;
    SearchAction action;
    std::string_view model;
    Vec3 destination;
    MovementRefusal refusal;
    std::optional<double> score;
};
struct InspectedPhase {
    std::string_view model;
    MovementState from, to;
    double duration;
    std::optional<std::size_t> graphEdge;
};
// Owned numeric evidence only. A replay may outlive the scene and profile.
struct InspectedEffect {
    std::size_t phase;
    std::uint64_t sequence;
    MovementCommandKind kind;
    SourceRevision model;
    Vec3 target;
    double end;
    ExecutionReceiptStatus status;
    ExecutionIssue issue;
    MovementState observed;
    std::uint64_t version;
    bool deviation;
};
struct SegmentDifference {
    enum class Cause {
        command,
        receipt,
        observation,
        length
    };
    std::size_t index, phase;
    Cause cause;
};

// The observer and its string views retire before the configured catalogue.
// Allocation failures only truncate evidence. No motion work or model calls.
class SegmentInspection final : public MovementSearchObserver {
public:
    SegmentInspection(const NavigationConfiguration&,
                      std::size_t maximumBytes,
                      std::pmr::memory_resource&);
    void
    evaluated(const MovementTransition&, MovementRefusal, std::optional<double>) noexcept override;
    void selected(std::span<const SearchPathStep>) noexcept override;
    void guide(const MovementSequence&) noexcept;
    void submitted(const MovementCommand&, std::size_t phase) noexcept;
    void settled(const ExecutionReceipt&, const ExecutionUpdate&) noexcept;

    std::span<const InspectedOption> options() const noexcept {
        return options_;
    }
    std::span<const SearchPathStep> path() const noexcept {
        return path_;
    }
    std::span<const InspectedPhase> phases() const noexcept {
        return phases_;
    }
    std::span<const InspectedEffect> effects() const noexcept {
        return effects_;
    }
    const std::optional<InspectedEffect>& pending() const noexcept {
        return pending_;
    }
    bool truncated() const noexcept {
        return truncated_;
    }
    std::size_t peakBytes() const noexcept {
        return memory_.peak();
    }

private:
    const NavigationConfiguration& profile_;
    QuotaResource memory_;
    std::pmr::vector<InspectedOption> options_;
    std::pmr::vector<SearchPathStep> path_;
    std::pmr::vector<InspectedPhase> phases_;
    std::pmr::vector<InspectedEffect> effects_;
    SourceRevision execution_{};
    std::optional<InspectedEffect> pending_;
    bool truncated_{};
};

// Compare two independent Studio runs. Never feed an old receipt to the host.
class SegmentReplay {
public:
    SegmentReplay(std::span<const InspectedEffect>, std::size_t maximumBytes);
    std::optional<SegmentDifference> compare(std::span<const InspectedEffect>,
                                             bool finished) const noexcept;

private:
    QuotaResource memory_;
    std::pmr::vector<InspectedEffect> reference_;
};
}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"
#include "../detail/keep.h"
#include <algorithm>

namespace rgn::smoothing_detail {
namespace {
enum class Preference {
    comfort,
    balanced
};

// A stack-local view ends the delegate's loop at the selected window. The
// original pass still validates and publishes every trial under the same quotas.
class Window final : public SmoothingPass {
public:
    Window(SmoothingPass& pass, std::size_t end) noexcept : pass_(pass), end_(end) {}

    std::span<const PreparedMovementPhase> phases() const noexcept override {
        return pass_.phases().first(end_);
    }
    std::size_t position() const noexcept override {
        return pass_.position();
    }
    std::size_t windowEnd() const noexcept override {
        return std::min(end_, pass_.windowEnd());
    }
    std::size_t attemptsRemaining() const noexcept override {
        return pass_.attemptsRemaining();
    }
    const SmoothingSettings& settings() const noexcept override {
        return pass_.settings();
    }
    bool reshapingAllowed() const noexcept override {
        return pass_.reshapingAllowed();
    }
    SmoothingTrial shortcut(std::size_t end) override {
        return pass_.shortcut(end);
    }
    SmoothingTrial reshape(std::span<const SmoothingKnot> knots) override {
        return pass_.reshape(knots);
    }
    SmoothingTrial reshape(std::span<const SmoothingKnot> knots,
                           SmoothingCurveConstraints constraints) override {
        return pass_.reshape(knots, constraints);
    }
    MovementStatus keep() override {
        return pass_.keep();
    }

private:
    SmoothingPass& pass_;
    const std::size_t end_;
};

std::optional<bool> changesDirection(std::span<const PreparedMovementPhase> phases,
                                     WorkBudget& work) {
    std::optional<Vec3> previous;
    for (const auto& phase : phases) {
        if (!work.consume(1))
            return std::nullopt;
        const auto& request = phase.candidate.request();
        const auto direction = (request.terminal.position - request.initial.position).unit();
        if (!direction
            || (previous
                && (cross(*previous, *direction) != Vec3{} || dot(*previous, *direction) <= 0)))
            return true;
        previous = direction;
    }
    return false;
}

MovementStatus smooth(SmoothingPass& pass, WorkContext& context, Preference preference) {
    // P phases in non-overlapping windows: O(P) selection, charged at most once
    // per scanned phase, O(1) selection scratch and no history. Delegates,
    // their allocations, exact costs and physical preparation are additional.
    const auto phases = pass.phases();
    while (pass.position() < phases.size()) {
        const auto first = pass.position();
        const auto end = pass.windowEnd();
        if (!pass.attemptsRemaining())
            return keepUntil(pass, phases.size());
        if (end == first + 1 || (!pass.reshapingAllowed() && preference == Preference::comfort)) {
            const auto status = keepUntil(pass, end);
            if (status != MovementStatus::ready)
                return status;
            continue;
        }

        auto strategy = greedyShortcut;
        if (preference == Preference::comfort) {
            strategy = pass.settings().natural ? naturalCubic : cubicBSpline;
        } else if (pass.reshapingAllowed()) {
            const auto turns = changesDirection(phases.subspan(first, end - first), context.work);
            if (!turns)
                return MovementStatus::workLimit;
            if (*turns)
                strategy = pass.settings().gradient ? gradientDescent : cubicBSpline;
        }
        Window window(pass, end);
        const auto status = strategy(window, context);
        if (status != MovementStatus::ready)
            return status;
    }
    return MovementStatus::ready;
}
}

MovementStatus adaptiveOptimal(SmoothingPass& pass, WorkContext&) {
    // P phases and W maximum window: O(P*W) prefix totals in the worst
    // case. At most the caller's attempt cap invokes a physical trial.
    // Selection retains no additional sequence or search graph.
    while (pass.position() < pass.phases().size()) {
        if (!pass.attemptsRemaining())
            return keepUntil(pass, pass.phases().size());
        if (pass.windowEnd() > pass.position() + 1) {
            const auto trial = pass.bestShortcut();
            if (trial.status != MovementStatus::ready)
                return trial.status;
            if (trial.accepted)
                continue;
        }
        const auto status = pass.keep();
        if (status != MovementStatus::ready)
            return status;
    }
    return MovementStatus::ready;
}

MovementStatus adaptiveComfort(SmoothingPass& pass, WorkContext& context) {
    return smooth(pass, context, Preference::comfort);
}

MovementStatus adaptiveBalanced(SmoothingPass& pass, WorkContext& context) {
    return smooth(pass, context, Preference::balanced);
}
} // namespace rgn::smoothing_detail

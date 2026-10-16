#pragma once
#include <algorithm>
#include <cstddef>

#include <rgn_editor/runner.h>

namespace rgn_editor {
enum class RunFailurePolicy {
    stop,
    observeStalls
};
// The GUI and command line advance the same fixed-step session. Rendering may
// divide it across frames but cannot change its termination or simulation clock.
// Explicit diagnostic observation preserves stall failures and the original settings;
// it ends at the step budget, when active actors park, or at any other failure.
class RunExecution {
public:
    explicit RunExecution(std::size_t maximumSteps,
                          RunFailurePolicy failurePolicy = RunFailurePolicy::stop)
        : maximumSteps_(maximumSteps), failurePolicy_(failurePolicy) {}
    bool advance(Runner& runner, const Document& document) {
        if (finished_)
            return false;
        if (steps_ < maximumSteps_ && mayAdvance(runner)) {
            const auto before = runner.report().steps;
            if (runner.step(document)) {
                if (runner.report().steps > before)
                    ++steps_;
                return true;
            }
        }
        runner.finishReport();
        finished_ = true;
        return false;
    }

private:
    [[nodiscard]] bool mayAdvance(const Runner& runner) const {
        if (!runner.report().failed())
            return runner.report().navigation() == RunVerdict::running;
        return failurePolicy_ == RunFailurePolicy::observeStalls
               && runner.report().hasOnlyStallFailures()
               && std::ranges::any_of(runner.actors(), [](const auto& actor) {
                      return actor.runnable && !actor.parked && !actor.targets.empty();
                  });
    }
    std::size_t maximumSteps_{};
    RunFailurePolicy failurePolicy_;
    std::size_t steps_{};
    bool finished_{};
};
} // namespace rgn_editor

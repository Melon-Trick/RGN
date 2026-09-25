#pragma once
#include <cstddef>

#include <bts_editor/runner.h>

namespace bts_editor {
// The GUI and command line advance the same fixed-step session. Rendering may
// divide it across frames but cannot change its termination or simulation clock.
class RunExecution {
public:
    explicit RunExecution(std::size_t maximumSteps) : maximumSteps_(maximumSteps) {}
    bool advance(Runner& runner, const Document& document) {
        if (finished_)
            return false;
        if (steps_ < maximumSteps_ && !runner.report().failed()
            && runner.report().navigation() == RunVerdict::running) {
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
    std::size_t maximumSteps_{};
    std::size_t steps_{};
    bool finished_{};
};
} // namespace bts_editor

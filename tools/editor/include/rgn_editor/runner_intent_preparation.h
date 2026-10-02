#pragma once
#include <rgn/motion/avoidance/physical_avoidance_intents.h>

#include <atomic>
#include <memory>

#include <rgn_editor/runner.h>
namespace rgn_editor {
/// Prototype owner-only bridge. Rebuild must be complete; no update/event/physics publication.
struct RunnerIntentPreparation {
    static rgn::AvoidanceIntentResult prepare(
        Runner&, const Document&, const std::shared_ptr<const std::atomic_bool>& cancellation = {});
};
} // namespace rgn_editor

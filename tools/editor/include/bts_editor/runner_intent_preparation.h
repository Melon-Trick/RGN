#pragma once
#include <beyond_the_stars/motion/avoidance/physical_avoidance_intents.h>

#include <atomic>
#include <memory>

#include <bts_editor/runner.h>
namespace bts_editor {
/// Prototype owner-only bridge. Rebuild must be complete; no update/event/physics publication.
struct RunnerIntentPreparation {
    static beyond_the_stars::AvoidanceIntentResult prepare(
        Runner&, const Document&, const std::shared_ptr<const std::atomic_bool>& cancellation = {});
};
} // namespace bts_editor

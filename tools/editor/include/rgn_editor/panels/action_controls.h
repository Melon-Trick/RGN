#pragma once

namespace rgn_editor {
struct ActorDefinition;
/// Borrowed edit of the actor's owning action/controller settings. The caller
/// publishes the scene-change event; this panel never modifies a live session.
[[nodiscard]] bool drawActorActionControls(ActorDefinition& actor);
} // namespace rgn_editor

#include <cstddef>

#include <bts_editor/application.h>
#include <bts_editor/document.h>
namespace bts_editor {
void Application::changed() {
    ++document.revision;
    playing = false;
    accumulator = 0;
}
ActorDefinition* Application::selectedActor() {
    const int index = document.view.selectedActor;
    return index >= 0 && static_cast<std::size_t>(index) < document.actors.size()
               ? &document.actors[static_cast<std::size_t>(index)]
               : nullptr;
}
Vec3 Application::actorPosition(std::size_t index) const {
    return !terrainWorkspace && runner.current(document) ? runner.actors().at(index).position
                                                         : document.actors.at(index).start;
}
} // namespace bts_editor

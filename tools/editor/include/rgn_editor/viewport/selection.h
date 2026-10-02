#pragma once
#include <cstddef>
#include <optional>
#include <string>

#include <rgn_editor/scene/editing/scene_edit.h>
namespace rgn_editor::selection {
struct PointerInput {
    Vec3 origin, direction;
    std::optional<Vec3> hit;
    bool leftClicked{}, leftDragging{}, leftReleased{}, rightReleased{};
};
// Owner-thread adapter for publication and displayed poses. No solver or GUI is required.
class ISelectionHost {
public:
    ISelectionHost() = default;
    virtual ~ISelectionHost() = default;
    ISelectionHost(const ISelectionHost&) = delete;
    ISelectionHost& operator=(const ISelectionHost&) = delete;
    ISelectionHost(ISelectionHost&&) = delete;
    ISelectionHost& operator=(ISelectionHost&&) = delete;
    [[nodiscard]] virtual Vec3 actorPosition(std::size_t index) const = 0;
    virtual void changed() = 0;
    virtual void pause() = 0;
    virtual void fail(std::string message) = 0;
};
// Borrowed only for one synchronous gesture; never retained by commands. Edits to
// references are immediately visible, including before an exception propagates.
struct SelectionContext {
    Document& document;
    EditTool& tool;
    EditTarget& selection;
    EditTarget& popup;
    SceneDrag& drag;
    int& pointToPlace;
    int& selectedObject;
    bool terrainWorkspace, rightOrbit;
    float dragSnap;
    ISelectionHost& host;
};
[[nodiscard]] ActorDefinition* selectedActor(Document& document);
// Drag processing takes precedence over selection and placement.
void apply(SelectionContext& context, const PointerInput& input);
} // namespace rgn_editor::selection

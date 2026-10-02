#pragma once
#include <rgn_editor/rendering/scene_renderer.h>
namespace rgn_editor {
struct Application;
class ApplicationSceneView final : public rendering::ISceneView {
public:
    ApplicationSceneView(const Application& app, bool terrain) : app_(app), terrain_(terrain) {}
    rendering::WorldView world() const override;
    rgn::Aabb bounds() const override;
    rendering::EditorView editor() const override;
    bool current() const override;
    bool live() const override;
    double seconds() const override;
    std::size_t simulatedActors() const override;
    int triangleOwner(std::size_t index) const override;
    rendering::ActorView actor(std::size_t index) const override;
    std::vector<const rgn::NavigationInspection*>
    inspections(const ViewOptions& view) const override;
    std::vector<rgn::NavigationCongestionObservation> traffic() const override;

private:
    const Application& app_;
    bool terrain_;
};
} // namespace rgn_editor

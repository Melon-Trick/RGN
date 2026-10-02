#pragma once
#include <memory>

#include <rgn_editor/rendering/viewport_renderer.h>
namespace rgn_editor {
/// Composition only. Requires a live Sokol environment; two independently owned
/// targets for navigation/terrain. Only one Sokol GL owner per environment.
[[nodiscard]] std::unique_ptr<rendering::IViewportRenderer> createSokolViewportRenderer();
} // namespace rgn_editor

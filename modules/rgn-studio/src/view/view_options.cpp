#include <cstddef>

#include <rgn_editor/view/layer_catalog.h>
#include <rgn_editor/view/view_options.h>

namespace rgn_editor {
ViewOptions::ViewOptions() {
    for (std::size_t i = 0; i < visible.size(); ++i)
        visible[i] = layerDefinitions[i].initial;
}
bool ViewOptions::show(Layer layer) const {
    return visible.at(static_cast<std::size_t>(layer));
}
void ViewOptions::applyPreset(ViewPreset preset) {
    visible.fill(false);
    for (const auto layer : {Layer::terrain, Layer::actors})
        visible[static_cast<std::size_t>(layer)] = true;
    if (preset == ViewPreset::navigation) {
        visible[static_cast<std::size_t>(Layer::curve)] = true;
        visible[static_cast<std::size_t>(Layer::corridor)] = true;
    } else
        visible[static_cast<std::size_t>(preset == ViewPreset::regions ? Layer::regions
                                                                       : Layer::navmesh)] = true;
    xray = false;
    regionFilter = -1;
}
} // namespace rgn_editor

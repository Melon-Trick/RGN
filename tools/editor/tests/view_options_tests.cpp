#include <algorithm>
#include <array>
#include <cstddef>
#include <exception>
#include <iostream>
#include <set>
#include <string_view>

#include <rgn_editor/view/layer_catalog.h>
#include <rgn_editor/view/view_options.h>

#include "assertions.h"
#include "layer_keys_fixture.h"

int main() {
    using namespace rgn_editor;
    using editor_tests::require;
    try {
        ViewOptions view;
        std::set<std::string_view> names;
        for (std::size_t i = 0; i < layerDefinitions.size(); ++i) {
            const auto& layer = layerDefinitions[i];
            require(std::string_view(layer.key) == editor_tests::legacyLayerKeys[i],
                    "layer wire identity is independent of its display label");
            require(layer.key[0] && layer.label[0] && layer.explanation[0],
                    "every layer has a legend");
            require(names.insert(layer.key).second, "persistence keys must be unique");
            require(view.show(static_cast<Layer>(i)) == layer.initial, "default layer visibility");
            require(std::ranges::all_of(layer.color, [](float c) { return c >= 0 && c <= 1; }),
                    "layer colors are normalized");
        }
        for (const auto preset : {ViewPreset::navigation, ViewPreset::regions, ViewPreset::mesh}) {
            view.visible.fill(true);
            view.xray = true;
            view.regionFilter = 12;
            view.selectedActor = 3;
            view.maximumPrimitives = 42;
            view.applyPreset(preset);
            std::array<bool, static_cast<std::size_t>(Layer::count)> expected{};
            expected[static_cast<std::size_t>(Layer::terrain)] = true;
            expected[static_cast<std::size_t>(Layer::actors)] = true;
            if (preset == ViewPreset::navigation) {
                expected[static_cast<std::size_t>(Layer::curve)] = true;
                expected[static_cast<std::size_t>(Layer::corridor)] = true;
            } else {
                expected[static_cast<std::size_t>(
                    preset == ViewPreset::regions ? Layer::regions : Layer::navmesh)] = true;
            }
            require(view.visible == expected && !view.xray && view.regionFilter == -1,
                    "preset replaces the previous display filters");
            require(view.selectedActor == 3 && view.maximumPrimitives == 42,
                    "preset preserves selection and rendering budget");
        }
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}

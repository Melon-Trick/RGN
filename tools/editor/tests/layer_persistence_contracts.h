#pragma once
#include <array>
#include <cstddef>
#include <filesystem>

#include <nlohmann/json.hpp>
#include <rgn_editor/framework/io/json_file.h>
#include <rgn_editor/scene/scene_io.h>
#include <rgn_editor/scene/scene_json.h>

#include "assertions.h"
#include "layer_keys_fixture.h"

namespace editor_tests {
inline void layerPersistenceContracts(const rgn_editor::Document& document) {
    using namespace rgn_editor;
    const auto path = std::filesystem::temp_directory_path() / "rgn-editor-layer-identity.json";
    const auto original = documentJson(document);
    require(original.at("layers").size() == legacyLayerKeys.size(), "complete layer catalogue");
    for (unsigned schema = 1; schema <= editorSceneSchemaVersion; ++schema) {
        for (std::size_t pattern = 0; pattern < 2 + 2 * legacyLayerKeys.size(); ++pattern) {
            auto data = original;
            data["editor_schema"] = schema;
            std::array<bool, legacyLayerKeys.size()> expected{};
            for (std::size_t index = 0; index < expected.size(); ++index) {
                const bool single = pattern >= 2 && index == (pattern - 2) / 2;
                expected[index] = pattern == 0 || (pattern >= 2 && (single != (pattern % 2 != 0)));
                data["layers"][legacyLayerKeys[index]] = expected[index];
            }
            writeJson(data, path);
            const auto loaded = loadDocument(path);
            require(loaded.view.visible == expected, "legacy layer visibility survives loading");
            require(documentJson(loaded).at("layers") == data.at("layers"),
                    "saving preserves every legacy layer key and value");
        }
        for (bool unknownLabel : {false, true}) {
            auto data = original;
            data["editor_schema"] = schema;
            data.erase("layers");
            if (unknownLabel)
                data["layers"] = {{"Renamed display label", true}};
            writeJson(data, path);
            const auto loaded = loadDocument(path);
            require(loaded.view.visible == ViewOptions{}.visible,
                    "omitted or unknown display labels do not override layer defaults");
            require(documentJson(loaded).at("layers").size() == legacyLayerKeys.size(),
                    "unknown display text never becomes a persisted identity");
        }
    }
    std::filesystem::remove(path);
}
} // namespace editor_tests

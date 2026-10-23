#include <rgn/test_lab/scenario.h>

#include <cstddef>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>
#include <nlohmann/json_fwd.hpp>
#include <rgn_editor/framework/io/json_file.h>
#include <rgn_editor/scene/document.h>
#include <rgn_editor/scene/scene_io.h>
#include <rgn_editor/scene/scene_json.h>

#include "../../../scene/obj_mesh.h"
#include "../serialization/keys/report_keys.h"
#include "../serialization/keys/scene_keys.h"
#include "serialization/scene_codec.h"

namespace rgn_editor {
namespace report_fields = rgn_editor::serialization_keys::report;
} // namespace rgn_editor
namespace rgn_editor {
namespace scene_fields = rgn_editor::serialization_keys::scene;
} // namespace rgn_editor

namespace rgn_editor {
namespace {
using Json = nlohmann::json;
} // namespace
Document loadDocument(const std::filesystem::path& path) {
    if (std::filesystem::file_size(path) > 256ULL * 1024ULL * 1024ULL)
        throw std::runtime_error("Fichier au-dela du budget de 256 Mio");
    Document result;
    const auto name = path.stem().u8string();
    result.name.assign(name.begin(), name.end());
    if (path.extension() == ".obj") {
        auto mesh = rgn_scene::readObj(path);
        result.replaceGeometry(std::move(mesh.triangles));
        const auto box = result.bounds();
        result.actors.front().start = box.min + box.size() * .25F;
        result.actors.front().goal = box.min + box.size() * .75F;
        return result;
    }
    std::ifstream input(path);
    if (!input)
        throw std::runtime_error("Lecture impossible");
    auto data = Json::parse(input);
    if (data.contains(report_fields::report_schema)) {
        if (data.at(report_fields::report_schema) != 1)
            throw std::runtime_error("Version de rapport inconnue");
        auto scene = data.at(report_fields::scene);
        data = std::move(scene);
    }
    if (!data.contains(scene_fields::editor_schema)) {
        const auto scenario = rgn::test_lab::loadScenario(path);
        if (!scenario)
            throw std::runtime_error(scenario.error);
        result.procedural = scenario.scenario;
        result.generate();
        result.name = scenario.scenario.name;
        result.actors.front().start = scenario.scenario.agent.start;
        result.actors.front().goal = scenario.scenario.agent.goal;
        result.actors.front().profile.radius = scenario.scenario.agent.radius;
        result.actors.front().profile.maximumSpeed = scenario.scenario.agent.maximumSpeed;
        return result;
    }
    decodeEditorScene(data, result);
    return result;
}
void saveDocument(const Document& document, const std::filesystem::path& path) {
    writeJson(documentJson(document), path);
}
} // namespace rgn_editor

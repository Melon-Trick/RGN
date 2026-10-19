#include <rgn/navigation/configuration/navigation_defaults.h>

#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <string>

#include <nlohmann/json.hpp>
#include <rgn_editor/scene/document.h>
#include <rgn_editor/scene/reservation_settings.h>
#include <rgn_editor/scene/scene_io.h>
#include <rgn_editor/scene/scene_json.h>
#include <rgn_editor/timing.h>

#include "assertions.h"

using namespace rgn_editor;
using editor_tests::require;
namespace {
Document load(const nlohmann::json& scene, const std::filesystem::path& path) {
    std::ofstream(path) << scene.dump(2);
    return loadDocument(path);
}
void contracts(const std::filesystem::path& output) {
    Document fresh(InitialScene::empty);
    const auto defaults = rgn::configuration::defaults::pathfinding::reservations::delayStepSeconds;
    require(fresh.reservationDelayStepSeconds == defaults,
            "new documents use the owning native schema default");
    auto json = documentJson(fresh);
    require(json.at("editor_schema") == editorSceneSchemaVersion,
            "new timing needs an explicit scene version");
    auto current = json;
    current["reservations"].erase("delay_step_seconds");
    require(load(current, output / "current-omitted.json").reservationDelayStepSeconds == defaults,
            "omitted current setting uses the native default");
    for (unsigned version : {1U, 2U, 3U}) {
        auto old = current;
        old["editor_schema"] = version;
        const auto legacy = load(old, output / ("legacy-" + std::to_string(version) + ".json"));
        require(legacy.reservationDelayStepSeconds == static_cast<double>(simulationStepSeconds),
                "legacy omission retains the exact fixed simulation cadence");
        const auto timing = reservationSettings(legacy);
        require(timing && timing->delayStepSeconds == legacy.reservationDelayStepSeconds,
                "migration reaches the shared native settings adapter");
        saveDocument(legacy, output / "migrated.json");
        require(loadDocument(output / "migrated.json").reservationDelayStepSeconds
                    == legacy.reservationDelayStepSeconds,
                "save/load does not replace the migrated cadence with the new default");
    }
    for (const auto cadence : {.01, .05, .125}) {
        fresh.reservationDelayStepSeconds = cadence;
        fresh.reservationDelaySteps = 80;
        const auto snapshot = fresh.snapshot();
        require(snapshot.reservationDelayStepSeconds == cadence
                    && snapshot.reservationDelaySteps == fresh.reservationDelaySteps,
                "worker snapshot retains the user's independent timing");
        saveDocument(fresh, output / "explicit.json");
        const auto restored = loadDocument(output / "explicit.json");
        const auto timing = reservationSettings(restored);
        require(timing && timing->delayStepSeconds == cadence && timing->maximumDelaySteps == 80,
                "chosen cadence and count reach the native table without overrides");
        auto cadenceVersion = documentJson(fresh);
        cadenceVersion["editor_schema"] = reservationCadenceSceneSchemaVersion;
        require(load(cadenceVersion, output / "cadence-version.json").reservationDelayStepSeconds
                    == cadence,
                "schema four cadence is not remigrated when guidance format advances");
    }
    for (const auto invalid : {0.,
                               -1.,
                               std::numeric_limits<double>::infinity(),
                               std::numeric_limits<double>::quiet_NaN(),
                               std::numeric_limits<double>::max()}) {
        fresh.reservationDelayStepSeconds = invalid;
        require(!reservationSettings(fresh),
                "invalid or overflowing physical horizons are refused");
    }
    current["reservations"]["delay_step_seconds"] = 0;
    bool rejected{};
    try {
        static_cast<void>(load(current, output / "invalid.json"));
    } catch (const std::exception&) {
        rejected = true;
    }
    require(rejected, "codec refuses an explicitly invalid departure cadence");
}
} // namespace
int main(int argc, char** argv) {
    try {
        require(argc == 2, "output directory required");
        const std::filesystem::path output(argv[1]);
        std::filesystem::create_directories(output);
        contracts(output);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

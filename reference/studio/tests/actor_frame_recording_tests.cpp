#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/configuration/navigation_defaults.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>

#include <nlohmann/json.hpp>
#include <rgn_editor/reporting/report_io.h>
#include <rgn_editor/runner.h>
#include <rgn_editor/scene/document.h>
#include <rgn_editor/scene/scene_io.h>
#include <rgn_editor/scene/scene_json.h>
#include <rgn_editor/timeline/run_timeline.h>

#include "assertions.h"
namespace {
using namespace rgn_editor;
using editor_tests::require;
using Json = nlohmann::json;
Document load(const Json& value, const std::filesystem::path& file) {
    std::ofstream(file) << value.dump();
    return loadDocument(file);
}
void codecs(const std::filesystem::path& output) {
    Document d(InitialScene::empty);
    for (const std::size_t points : {0U, 1U, 7U})
        for (const std::size_t bytes : {0U, 1U, 65536U}) {
            d.maximumTrailPoints = points;
            d.publicationWorkspaceBytes = bytes;
            const auto snapshot = d.snapshot();
            require(snapshot.maximumTrailPoints == points
                        && snapshot.publicationWorkspaceBytes == bytes,
                    "worker snapshot retains both user limits");
            const auto value = documentJson(d);
            require(value.at("editor_schema") == editorSceneSchemaVersion,
                    "limits have an explicit scene schema");
            const auto restored = load(value, output / "roundtrip.json");
            require(restored.maximumTrailPoints == points
                        && restored.publicationWorkspaceBytes == bytes,
                    "explicit limits survive persistence without overrides");
        }
    auto omitted = documentJson(d);
    omitted.erase("maximum_trail_points");
    omitted.erase("publication_workspace_bytes");
    for (const auto version : {stationaryVisibilitySceneSchemaVersion, editorSceneSchemaVersion}) {
        omitted["editor_schema"] = version;
        const auto restored = load(omitted, output / "omitted.json");
        require(
            restored.maximumTrailPoints
                    == rgn::configuration::defaults::runtime::studioRecording::maximumTrailPoints
                && restored.publicationWorkspaceBytes
                       == rgn::configuration::defaults::runtime::studioPublication::
                           maximumWorkspaceBytes,
            "legacy and current omissions use their generated defaults");
    }
    for (const auto* field : {"maximum_trail_points", "publication_workspace_bytes"})
        for (const auto& value : {Json(-1), Json(.5), Json(true), Json(), Json("unbounded")}) {
            auto invalid = omitted;
            invalid[field] = value;
            bool rejected{};
            try {
                static_cast<void>(load(invalid, output / "invalid.json"));
            } catch (const std::runtime_error&) {
                rejected = true;
            }
            require(rejected, "malformed or wrapping limits are refused");
        }
}
Document fixture(const std::filesystem::path& input) {
    auto d = loadDocument(input);
    d.ground.maximumInspectionCells = 0;
    d.actors.assign(1, ActorDefinition{});
    d.actors.front().start = {-4, 0, 0};
    d.actors.front().goal = {4, 0, 0};
    return d;
}
void receiptHistory() {
    std::array<ActorState, 1> actors;
    actors.front().model = std::make_shared<rgn::GroundVehicleMotionModel>();
    actors.front().dynamics.receipt = rgn::NavigationDrivenStepReceipt{
        rgn::NavigationDrivenStepOrigin::reservedHold,
        rgn::TrajectoryConstraintStamp{rgn::navigation_domains::ground, 47, 53}};
    RunTimeline history;
    history.record(actors, 1, .25);
    actors.front().dynamics.receipt.reset();
    history.record(actors, 2, .5);
    require(history.frames().size() == 2, "two historical observations retained");
    const auto& before = history.frames().front().actors.front().dynamics->receipt;
    const auto& after = history.frames().back().actors.front().dynamics->receipt;
    require(before && before->origin == rgn::NavigationDrivenStepOrigin::reservedHold
                && before->constraint
                       == std::optional{rgn::TrajectoryConstraintStamp{
                           rgn::navigation_domains::ground, 47, 53}}
                && !after,
            "timeline owns receipt with its original body; later absence does not rewrite history");
    std::cout << "Studio_receipt_history independent_frames=2\n";
}
void runtime(const std::filesystem::path& input, const std::filesystem::path& output) {
    for (const std::size_t points : {0U, 1U, 3U})
        for (const std::size_t bytes : {0U, 65536U}) {
            auto d = fixture(input);
            d.maximumTrailPoints = points;
            d.publicationWorkspaceBytes = bytes;
            Runner runner;
            require(runner.rebuild(d), "recording runtime fixture builds");
            if (!runner.actors().front().runnable)
                throw std::runtime_error("recording fixture is not runnable: "
                                         + runner.actors().front().status);
            require(runner.actors().front().trail.size() == std::min(points, std::size_t{1}),
                    "zero recording suppresses the initial sample too");
            std::size_t retained{};
            for (std::size_t step = 0; step < 6; ++step) {
                require(runner.step(d), "bounded recording never changes physical execution");
                require(runner.actors().front().trail.size() == std::min(points, step + 2),
                        "the user controls every appended sample");
                const auto storage = runner.publicationStorage();
                require(storage.present && storage.ledgerEnabled == (bytes != 0)
                            && storage.maximumBytes == bytes && storage.committedFrames == step + 1,
                        "workspace observation identifies the actual owner, ledger and committed "
                        "frames");
                if (!step)
                    retained = storage.usedBytes;
                require(storage.usedBytes == retained
                            && (!bytes || (retained && retained <= bytes)),
                        "publication ledger remains cumulative and stable between frames");
            }
            require(runner.actors().front().position != d.actors.front().start,
                    "trace omission does not suppress movement");
            const auto reportPath = output / "runtime-report.json";
            saveRunReport(d, runner, reportPath, false);
            std::ifstream stream(reportPath);
            const auto report = Json::parse(stream);
            const auto& publication = report.at("actor_frame_publication");
            require(publication.at("workspace_present") == true
                        && publication.at("ledger_enabled") == (bytes != 0)
                        && publication.at("maximum_workspace_bytes") == bytes
                        && publication.at("maximum_trail_points") == points
                        && publication.at("committed_frames") == 6
                        && publication.at("staging_bytes")
                               == runner.publicationStorage().stagingBytes,
                    "reports preserve actual publication storage and user limits");
            require(bytes ? publication.at("admitted_bytes") == retained
                          : publication.at("admitted_bytes").is_null(),
                    "absence of admission is never reported as zero usage");
        }
    auto d = fixture(input);
    d.publicationWorkspaceBytes = 1;
    Runner refused;
    require(refused.rebuild(d), "workspace is admitted only when a frame needs it");
    const auto state = refused.actors().front().observedMovement();
    const auto trace = refused.actors().front().trail;
    require(!refused.step(d) && refused.message.find("Budget de publication") != std::string::npos,
            "workspace refusal has an explicit diagnostic");
    require(refused.actors().front().position == state.position
                && refused.actors().front().velocity == state.velocity
                && refused.actors().front().trail == trace && refused.seconds == 0
                && !refused.step(d),
            "admission refusal publishes no actor frame and requires reset");
    auto unsupported = fixture(input);
    unsupported.formation.enabled = unsupported.formation.moving = true;
    unsupported.publicationWorkspaceBytes = 65536;
    Runner formation;
    require(!formation.rebuild(unsupported)
                && formation.message.find("non pris en charge") != std::string::npos,
            "an ordinary publication budget is never silently ignored by another execution owner");
}
} // namespace
int main(int argc, char** argv) {
    try {
        require(argc == 3, "fixture and output directory required");
        const std::filesystem::path output(argv[2]);
        std::filesystem::create_directories(output);
        receiptHistory();
        codecs(output);
        runtime(argv[1], output);
        std::cout << "frame_recording_roundtrips=9 invalid_limits=10 runtime_limits=6 "
                     "workspace_refusal=1\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

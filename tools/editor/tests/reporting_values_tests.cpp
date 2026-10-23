#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>

#include <nlohmann/json.hpp>
#include <rgn_editor/framework/io/json_file.h>
#include <rgn_editor/reporting/run_report.h>

#include "assertions.h"
#include "failure_code_contracts.h"

int main(int argc, char** argv) {
    using namespace rgn_editor;
    using editor_tests::require;
    try {
        editor_tests::failureCodeContracts();
        require(argc == 2, "reporting test output directory");
        RunReport report;
        require(report.navigation() == RunVerdict::empty && !report.failed(), "no active agents");
        report.agents.resize(2);
        report.agents.front().navigation = RunVerdict::running;
        require(report.navigation() == RunVerdict::running, "an active route remains pending");
        report.stopped = true;
        require(report.navigation() == RunVerdict::incomplete, "stopping does not certify arrival");
        report.agents.front().navigation = RunVerdict::succeeded;
        require(report.navigation() == RunVerdict::succeeded,
                "inactive agents do not block arrival");
        report.agents.back().failure.emplace();
        require(report.navigation() == RunVerdict::failed && report.failed(),
                "body failure overrides navigation success");
        require(!report.hasOnlyStallFailures(), "an unnamed failure cannot be observed as a stall");
        report.agents.back().failure->code = RunFailureKind::stalled;
        require(report.hasOnlyStallFailures() && report.failed(),
                "diagnostic observation preserves the failed verdict");
        report.agents.front().bodyFailed = true;
        require(!report.hasOnlyStallFailures(),
                "a later body failure still stops observation after a first stall");
        report.agents.front().bodyFailed = false;
        report.agents.front().navigation = RunVerdict::failed;
        require(!report.hasOnlyStallFailures(), "unexplained navigation failures stop observation");
        report.agents.front().navigation = RunVerdict::succeeded;
        report.error = "interrupted";
        require(!report.hasOnlyStallFailures(), "session errors stop observation");
        report.error.clear();
        report.agents.back().failure->code = RunFailureKind::physicalIntentRefused;
        require(!report.hasOnlyStallFailures(), "other native refusals stop observation");
        report.agents.back().failure.reset();
        require(!report.hasOnlyStallFailures(), "a successful report is not a stall failure");

        const std::filesystem::path directory(argv[1]);
        std::filesystem::create_directories(directory);
        const auto file = directory / "values.json";
        writeJson({{"epoch", 1}}, file);
        writeJson({{"epoch", 2}}, file);
        std::ifstream input(file);
        require(nlohmann::json::parse(input).at("epoch") == 2, "existing files are replaced");
        require(!std::filesystem::exists(file.string() + ".tmp"),
                "successful publication consumes temp file");
        const auto occupied = directory / "occupied";
        std::filesystem::create_directories(occupied);
        const auto sentinel = occupied / "sentinel.json";
        writeJson({{"preserved", true}}, sentinel);
        bool refused = false;
        try {
            writeJson({{"epoch", 3}}, occupied);
        } catch (const std::filesystem::filesystem_error&) {
            refused = true;
        }
        require(refused && std::filesystem::exists(sentinel),
                "failed replacement preserves the previous destination");
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}

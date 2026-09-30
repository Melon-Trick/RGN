#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>

#include <bts_editor/framework/io/json_file.h>
#include <bts_editor/reporting/run_report.h>
#include <nlohmann/json.hpp>

#include "assertions.h"

int main(int argc, char** argv) {
    using namespace bts_editor;
    using editor_tests::require;
    try {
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

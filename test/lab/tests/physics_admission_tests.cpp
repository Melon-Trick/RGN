#include <rgn/test_lab/lab_runner.h>

#include "support/update_witness.h"

#include <cstddef>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

#include <nlohmann/json.hpp>
#include <nlohmann/json_fwd.hpp>

namespace {
using namespace rgn::test_lab;
using namespace rgn::test_lab::support;

void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}

nlohmann::json readJson(const std::filesystem::path& path) {
    std::ifstream input(path);
    require(static_cast<bool>(input), "composed report exists");
    return nlohmann::json::parse(input);
}

void successfulJourney(const std::filesystem::path& scenario, const std::filesystem::path& output) {
    auto& witness = updateWitness();
    witness = {};
    require(runLab({scenario, output}) == 0, "shared runner reaches the historical goal");
    const auto summary = readJson(output / "summary.json");
    require(summary.at("passed").get<bool>() && summary.at("failure").get<std::string>().empty(),
            "same runner publishes a successful terminal report");
    for (const auto& check : summary.at("checks"))
        require(check.get<bool>(), "historical scenario checks remain true");
    require(witness.calls == summary.at("metrics").at("steps").get<std::size_t>()
                && witness.deliveredFailures == 0 && witness.backend == UpdateError::None,
            "real Jolt advances once per successful runner interval");
    std::cout << "composed_success=1 updates=" << witness.calls << '\n';
}
} // namespace

int main(int argc, char** argv) {
    try {
        require(argc == 3, "provide the scenario and explicit output owner");
        successfulJourney(argv[1], std::filesystem::path{argv[2]} / "success");
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

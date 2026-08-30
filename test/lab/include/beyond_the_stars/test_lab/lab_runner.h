#pragma once

#include <cstdint>
#include <filesystem>

namespace beyond_the_stars::test_lab {

struct LabRunOptions {
    std::filesystem::path scenarioPath;
    std::filesystem::path outputDirectory;
    bool live{};
    bool spawnViewer{true};
};

[[nodiscard]] int runLab(const LabRunOptions& options);

} // namespace beyond_the_stars::test_lab

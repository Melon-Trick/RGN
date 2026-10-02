#pragma once

#include <cstdint>
#include <filesystem>

namespace rgn::test_lab {

struct LabRunOptions {
    std::filesystem::path scenarioPath;
    std::filesystem::path outputDirectory;
};

[[nodiscard]] int runLab(const LabRunOptions& options);

} // namespace rgn::test_lab

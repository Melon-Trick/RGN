#include <beyond_the_stars/test_lab/lab_runner.h>

#include <filesystem>
#include <iostream>
#include <string_view>

namespace {

void printUsage() {
    std::cout
        << "Usage: beyond-the-stars.lab --scenario FILE --output DIRECTORY "
           "[--live|--connect|--headless]\n";
}

} // namespace

int main(int argc, char** argv) {
    beyond_the_stars::test_lab::LabRunOptions options;
    for (int index = 1; index < argc; ++index) {
        const std::string_view argument(argv[index]);
        if (argument == "--scenario" && index + 1 < argc) {
            options.scenarioPath = argv[++index];
        } else if (argument == "--output" && index + 1 < argc) {
            options.outputDirectory = argv[++index];
        } else if (argument == "--live") {
            options.live = true;
            options.spawnViewer = true;
        } else if (argument == "--connect") {
            options.live = true;
            options.spawnViewer = false;
        } else if (argument == "--headless") {
            options.live = false;
        } else if (argument == "--help" || argument == "-h") {
            printUsage();
            return 0;
        } else {
            std::cerr << "Unknown or incomplete argument: " << argument << '\n';
            printUsage();
            return 2;
        }
    }
    if (options.scenarioPath.empty() || options.outputDirectory.empty()) {
        printUsage();
        return 2;
    }
    return beyond_the_stars::test_lab::runLab(options);
}

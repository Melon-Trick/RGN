#include <algorithm>
#include <charconv>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <system_error>

#include <bts_editor/scene/document.h>
#include <bts_editor/reporting/report_io.h>
#include <bts_editor/reporting/run_report.h>
#include <bts_editor/run_execution.h>
#include <bts_editor/runner.h>
#include <bts_editor/scene/scene_io.h>

int main(int argc, char* argv[]) {
    const bool debug = argc == 5 && std::string(argv[4]) == "--debug";
    if (argc != 4 && !debug) {
        std::cerr << "Usage: beyond-the-stars.editor-report scene rapport.json pas [--debug]\n";
        return 2;
    }
    try {
        const std::string value = argv[3];
        int steps{};
        const auto parsed = std::from_chars(value.data(), value.data() + value.size(), steps);
        if (parsed.ec != std::errc{} || parsed.ptr != value.data() + value.size() || steps < 0
            || steps > 100'000)
            throw std::runtime_error("Le budget attend 0..100000 pas");
        const std::filesystem::path source{
            std::u8string(argv[1], argv[1] + std::char_traits<char>::length(argv[1]))};
        const std::filesystem::path output{
            std::u8string(argv[2], argv[2] + std::char_traits<char>::length(argv[2]))};
        auto document = bts_editor::loadDocument(source);
        bts_editor::Runner runner;
        if (!runner.rebuild(document)) {
            bts_editor::saveRunReport(document, runner, output, debug);
            return 1;
        }
        bts_editor::RunExecution execution(static_cast<std::size_t>(steps));
        while (execution.advance(runner, document)) {}
        bts_editor::saveRunReport(document, runner, output, debug);
        const bool integrated = std::ranges::any_of(
            runner.actors(), [](const auto& actor) { return static_cast<bool>(actor.model); });
        std::cout << bts_editor::verdictName(runner.report().navigation())
                  << (integrated ? "; physics=motion_models_only\n" : "; physics=not_simulated\n");
        // No zero exit status can be interpreted as physical certification.
        return runner.report().failed() ? 1 : 3;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 2;
    }
}

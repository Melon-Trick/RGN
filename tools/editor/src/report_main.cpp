#include <charconv>
#include <exception>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <system_error>

#include <bts_editor/document.h>
#include <bts_editor/run_report.h>
#include <bts_editor/runner.h>

#include "btscase_importer.h"

int main(int argc, char* argv[]) {
    if (argc != 4) {
        std::cerr << "Usage: beyond-the-stars.editor-report scene rapport.json pas\n";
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
        auto document = source.extension() == ".btscase" ? bts_minecraft::importReplayCase(source)
                                                         : bts_editor::loadDocument(source);
        bts_editor::Runner runner;
        if (!runner.rebuild(document)) {
            bts_editor::saveRunReport(document, runner, output);
            return 1;
        }
        for (int step = 0; step < steps && !runner.report().failed()
                           && runner.report().navigation() == bts_editor::RunVerdict::running;
             ++step)
            if (!runner.step(document))
                break;
        runner.finishReport();
        bts_editor::saveRunReport(document, runner, output);
        std::cout << bts_editor::verdictName(runner.report().navigation())
                  << "; physics=not_simulated\n";
        // No zero exit status can be interpreted as physical certification.
        return runner.report().failed() ? 1 : 3;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 2;
    }
}

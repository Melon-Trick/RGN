// Original RGN code; see modules/LICENSE.
#include "application/settings.h"
#include "application/view.h"
#include "graphics/window.h"
#include <cstdio>
#include <exception>
#include <vector>

int main(int argc, char* argv[]) {
    try {
        std::vector<std::string_view> arguments;
        arguments.reserve(static_cast<std::size_t>(argc - 1));
        for (int i = 1; i < argc; ++i) arguments.emplace_back(argv[i]);
        auto parsed = rgn::studio::parseArguments(arguments);
        if (parsed.help) {
            std::puts("RGN Studio [--width N] [--height N] [--font-size N] [--inspector-share N] [--frames N] [--capture file.ppm] [--capture-bytes N]");
            return 0;
        }
        if (!parsed.settings) { std::fprintf(stderr, "%s\n", parsed.error.c_str()); return 1; }
        rgn::studio::Workspace workspace(parsed.settings->inspectorShare);
        return rgn::studio::runDesktop(*parsed.settings, workspace);
    } catch (const std::exception& exception) {
        std::fprintf(stderr, "%s\n", exception.what());
        return 1;
    }
}

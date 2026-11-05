// Original RGN code; see modules/LICENSE.
#include "application/settings.h"
#include "application/view.h"
#include "graphics/window.h"
#include "scene/preview.h"
#include "application/scenario.h"
#include <cstdio>
#include <exception>
#include <utility>
#include <vector>

int main(int argc, char* argv[]) {
    try {
        std::vector<std::string_view> arguments;
        arguments.reserve(static_cast<std::size_t>(argc - 1));
        for (int i = 1; i < argc; ++i)
            arguments.emplace_back(argv[i]);
        auto parsed = rgn::studio::parseArguments(arguments);
        if (parsed.help) {
            std::puts(
                "RGN Studio [--domain ground|volume|mixed] [--following on|off] [--width N] [--height N] [--font-size N] [--inspector-share N] [--frames N] [--capture file.ppm] [--capture-bytes N] [--yaw radians] [--pitch radians] [--field-of-view radians] [--target-bytes N] [--render-vertices N] [--render-commands N] [--scenario forward|roundtrip|interrupt|edit|resume] [--simulation-delta seconds]");
            return 0;
        }
        if (!parsed.settings) {
            std::fprintf(stderr, "%s\n", parsed.error.c_str());
            return 1;
        }
        rgn::RecastGroundBuilder builder;
        rgn::SparseVolumeBuilder volumeBuilder;
        const auto volume = parsed.settings->domain == rgn::studio::SceneDomain::volume;
        const auto mixed = parsed.settings->domain == rgn::studio::SceneDomain::mixed;
        rgn::studio::PreviewScene scene(mixed    ? rgn::studio::defaultMixedPreview()
                                        : volume ? rgn::studio::defaultVolumePreview()
                                                 : rgn::studio::defaultPreview(),
                                        {builder, volumeBuilder},
                                        {1, 1},
                                        *std::pmr::new_delete_resource());
        auto journeySettings = mixed    ? rgn::studio::defaultMixedJourneySettings()
                               : volume ? rgn::studio::defaultVolumeJourneySettings()
                                        : rgn::studio::defaultJourneySettings();
        if (parsed.settings->following)
            journeySettings.following.enabled = *parsed.settings->following;
        rgn::studio::SceneJourney journey(scene,
                                          {builder, volumeBuilder},
                                          std::move(journeySettings),
                                          {1},
                                          *std::pmr::new_delete_resource());
        rgn::studio::Workspace workspace(*parsed.settings, scene, journey);
        rgn::studio::ScenarioDriver driver(*parsed.settings, scene, journey);
        const auto result = rgn::studio::runDesktop(
            *parsed.settings,
            workspace,
            [&](double elapsed) { driver.advance(elapsed); },
            [&] { driver.summary(); });
        return result ? result : journey.phase() == rgn::studio::JourneyPhase::failed ? 1 : 0;
    } catch (const std::exception& exception) {
        std::fprintf(stderr, "%s\n", exception.what());
        return 1;
    }
}

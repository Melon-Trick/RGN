// Original RGN code; see modules/LICENSE.
#include "application/settings.h"
#include "application/view.h"
#include "graphics/window.h"
#include "scene/preview.h"
#include "application/scenario.h"
#include "application/coordinated_scenario.h"
#include "application/local_steering_scenario.h"
#include <cstdio>
#include <exception>
#include <utility>
#include <vector>

namespace {
template <class Driver>
int showStudio(const rgn::studio::Settings& settings,
               const rgn::studio::PreviewScene& scene,
               rgn::studio::JourneyControl& journey,
               Driver& driver) {
    rgn::studio::Workspace workspace(settings, scene, journey);
    return rgn::studio::runDesktop(
        settings,
        workspace,
        [&](double elapsed) { driver.advance(elapsed); },
        [&] { driver.summary(); });
}
}

int main(int argc, char* argv[]) {
    try {
        std::vector<std::string_view> arguments;
        arguments.reserve(static_cast<std::size_t>(argc - 1));
        for (int i = 1; i < argc; ++i)
            arguments.emplace_back(argv[i]);
        auto parsed = rgn::studio::parseArguments(arguments);
        if (parsed.help) {
            std::puts(
                "RGN Studio [--domain ground|volume|mixed] [--coordination on|off|simultaneous] [--coordination-window N] [--neighbor passage|conflict|detour|transition-detour|signal-loss] [--local-steering retarget|signal-loss|revoked] [--following on|off] [--smoothing on|off] [--player-view on|off] [--width N] [--height N] [--font-size N] [--inspector-share N] [--frames N] [--frame-profile N] [--capture file.ppm] [--capture-bytes N] [--yaw radians] [--pitch radians] [--field-of-view radians] [--target-bytes N] [--render-vertices N] [--render-commands N] [--scenario forward|roundtrip|interrupt|edit|resume|recovery|regional-recovery|regional-availability|regional-passage|regional-passage-unknown|regional-passage-revoked|regional-passage-brake|regional-passage-closure|regional-passage-joint|regional-passage-joint-brake|regional-passage-availability|regional-passage-streaming] [--recovery-impulse speed] [--simulation-delta seconds]");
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
        const auto neighbor = parsed.settings->neighbor;
        const bool external = neighbor != rgn::studio::ExternalNeighborScene::none;
        const rgn::studio::SceneBuilders builders{builder, volumeBuilder};
        auto& memory = *std::pmr::new_delete_resource();
        if (rgn::studio::isRegionalPassage(parsed.settings->scenario)) {
            using namespace rgn::studio;
            const auto domain = parsed.settings->domain;
            const auto scenario = parsed.settings->scenario;
            const bool streamDetail = scenario == Scenario::regionalPassageStreaming;
            const bool waitsForDetail =
                scenario == Scenario::regionalPassageAvailability || streamDetail;
            const bool jointBrake = scenario == Scenario::regionalPassageJointBrake;
            const bool joint =
                scenario == Scenario::regionalPassageJoint || jointBrake || waitsForDetail;
            const auto demo = regionalPassageSettings(domain, joint, streamDetail);
            const PreviewScene scene(regionalCoursePreview(domain, demo),
                                     builders,
                                     {1, 1},
                                     memory,
                                     PreviewNavigation::regional);
            auto coordination = defaultCoordinationSettings();
            coordination.population.horizon = demo.phaseDuration;
            coordination.simultaneous = joint;
            const auto delivery = waitsForDetail ? RegionalPassageDelivery::awaitDetail
                                  : jointBrake   ? RegionalPassageDelivery::closeJointPort
                                  : joint || scenario == Scenario::regionalPassageUnknown
                                      ? RegionalPassageDelivery::unknownOnce
                                  : scenario == Scenario::regionalPassageRevoked
                                      ? RegionalPassageDelivery::revokeBeforeTransfer
                                  : scenario == Scenario::regionalPassageBrake
                                      ? RegionalPassageDelivery::exhaustDuringPassage
                                  : scenario == Scenario::regionalPassageClosure
                                      ? RegionalPassageDelivery::closePort
                                      : RegionalPassageDelivery::normal;
            RegionalPassage passage(scene, demo, coordination, delivery, memory);
            RegionalPassageScenario driver(*parsed.settings, passage, demo.availabilityWaitFrames);
            const auto result = showStudio(*parsed.settings, scene, passage, driver);
            return result ? result : passage.finished() ? 0 : 1;
        }
        if (rgn::studio::isRegionalRecovery(parsed.settings->scenario)) {
            const rgn::studio::PreviewScene scene(
                rgn::studio::regionalRecoveryPreview(), builders, {1, 1}, memory);
            const auto demo = rgn::studio::regionalRecoverySettings();
            const auto mode =
                parsed.settings->scenario == rgn::studio::Scenario::regionalAvailability
                    ? rgn::studio::RegionalRecoveryMode::awaitAvailability
                    : rgn::studio::RegionalRecoveryMode::immediate;
            rgn::studio::RegionalJourney journey(
                scene, demo, *parsed.settings->recoveryImpulse, memory, mode);
            rgn::studio::RegionalRecoveryScenario driver(
                *parsed.settings, journey, demo.availabilityWaitFrames);
            const auto result = showStudio(*parsed.settings, scene, journey, driver);
            return result ? result : journey.finished() ? 0 : 1;
        }
        if (const auto mode = parsed.settings->localSteering;
            mode != rgn::studio::LocalSteeringScene::none) {
            const auto domain = parsed.settings->domain;
            const rgn::studio::PreviewScene scene(
                rgn::studio::localSteeringPreview(domain), builders, {1, 1}, memory);
            rgn::studio::LocalSteeringControl control(
                scene, mode, rgn::studio::localSteeringSettings(domain, mode), memory);
            rgn::studio::LocalSteeringScenario driver(*parsed.settings, control);
            const auto result = showStudio(*parsed.settings, scene, control, driver);
            const auto incomplete =
                !control.finished()
                && (parsed.settings->maximumFrames || !control.report().problem.empty());
            return result ? result : incomplete ? 1 : 0;
        }
        const bool coordinatedGround = parsed.settings->coordinated && !volume && !mixed;
        rgn::studio::PreviewScene scene(
            external                       ? rgn::studio::defaultExternalPreview(neighbor)
            : mixed                        ? rgn::studio::defaultMixedPreview()
            : coordinatedGround            ? rgn::studio::defaultCoordinatedGroundPreview()
            : parsed.settings->coordinated ? rgn::studio::defaultCoordinatedPreview()
            : volume                       ? rgn::studio::defaultVolumePreview()
                                           : rgn::studio::defaultPreview(),
            builders,
            {1, 1},
            memory);
        auto journeySettings = external ? rgn::studio::defaultExternalJourneySettings()
                               : mixed  ? rgn::studio::defaultMixedJourneySettings()
                               : volume ? rgn::studio::defaultVolumeJourneySettings()
                                        : rgn::studio::defaultJourneySettings();
        if (parsed.settings->following)
            journeySettings.following.enabled = *parsed.settings->following;
        if (parsed.settings->smoothing)
            journeySettings.smoothing.enabled = *parsed.settings->smoothing;
        journeySettings.resumeAfterDeviation =
            parsed.settings->scenario == rgn::studio::Scenario::recovery;
        journeySettings.rerouteAfterExternalRefusal =
            neighbor == rgn::studio::ExternalNeighborScene::detour
            || neighbor == rgn::studio::ExternalNeighborScene::transitionDetour;
        if (parsed.settings->coordinated) {
            if (!mixed)
                journeySettings =
                    rgn::studio::coordinatedJourneySettings(std::move(journeySettings));
            auto coordination =
                mixed               ? rgn::studio::defaultMixedCoordinationSettings(journeySettings)
                : coordinatedGround ? rgn::studio::defaultGroundCoordinationSettings()
                                    : rgn::studio::defaultCoordinationSettings();
            coordination.simultaneous = parsed.settings->simultaneousCoordination;
            if (const auto horizon = parsed.settings->coordinationWindow) {
                coordination.rolling = true;
                coordination.maximumSlots = *horizon;
            }
            rgn::studio::CoordinatedControl journey(
                scene, builders, std::move(journeySettings), coordination, memory);
            rgn::studio::CoordinatedScenarioDriver driver(*parsed.settings, scene, journey);
            const auto result = showStudio(*parsed.settings, scene, journey, driver);
            return result ? result : driver.finished() ? 0 : 1;
        }
        rgn::studio::SceneJourney journey(
            scene,
            builders,
            std::move(journeySettings),
            {1},
            memory,
            external ? std::optional(rgn::studio::defaultExternalNeighbor(neighbor))
                     : std::nullopt);
        rgn::studio::ScenarioDriver driver(*parsed.settings, scene, journey);
        const auto result = showStudio(*parsed.settings, scene, journey, driver);
        return result ? result : driver.finished() ? 0 : 1;
    } catch (const std::exception& exception) {
        std::fprintf(stderr, "%s\n", exception.what());
        return 1;
    }
}

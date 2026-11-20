// Original RGN code; see modules/LICENSE.
#include "settings.h"
#include <charconv>
#include <cmath>
#include <utility>

namespace rgn::studio {
namespace {
bool validLocalSteering(const Settings& settings) noexcept {
    switch (settings.localSteering) {
        case LocalSteeringScene::none:
            return true;
        case LocalSteeringScene::retarget:
        case LocalSteeringScene::signalLoss:
        case LocalSteeringScene::revoked:
            return settings.domain != SceneDomain::mixed && !settings.coordinated
                   && settings.neighbor == ExternalNeighborScene::none
                   && settings.scenario == Scenario::none && settings.following != true;
    }
    return false;
}
bool validNeighbor(const Settings& settings) noexcept {
    switch (settings.neighbor) {
        case ExternalNeighborScene::none:
            return true;
        case ExternalNeighborScene::passage:
        case ExternalNeighborScene::conflict:
        case ExternalNeighborScene::detour:
        case ExternalNeighborScene::transitionDetour:
        case ExternalNeighborScene::signalLoss:
            return settings.domain == SceneDomain::volume && !settings.coordinated
                   && settings.following != true
                   && (settings.scenario == Scenario::none
                       || settings.scenario == Scenario::forward);
    }
    return false;
}
bool validRecovery(const Settings& settings) noexcept {
    const bool regional = isRegionalRecovery(settings.scenario);
    if (!regional && settings.scenario != Scenario::recovery)
        return !settings.recoveryImpulse;
    if (regional
        && (settings.domain != SceneDomain::volume || settings.coordinated
            || settings.following == true || settings.playerView))
        return false;
    return settings.recoveryImpulse && std::isfinite(*settings.recoveryImpulse)
           && *settings.recoveryImpulse != 0;
}
bool validPassage(const Settings& settings) noexcept {
    return !isRegionalPassage(settings.scenario)
           || (settings.domain != SceneDomain::mixed && !settings.coordinated
               && settings.following != true && !settings.playerView);
}
bool validCoordination(const Settings& settings) noexcept {
    if (!settings.coordinated)
        return true;
    if (settings.following == true)
        return false;
    return settings.domain != SceneDomain::mixed
           || (!settings.coordinationWindow
               && (settings.scenario == Scenario::none || settings.scenario == Scenario::forward
                   || settings.scenario == Scenario::roundtrip
                   || settings.scenario == Scenario::interrupt));
}
bool validSmoothing(const Settings& settings) noexcept {
    return settings.smoothing != true
           || ((!settings.coordinated || settings.domain == SceneDomain::mixed)
               && settings.neighbor == ExternalNeighborScene::none
               && settings.localSteering == LocalSteeringScene::none
               && !isRegionalRecovery(settings.scenario) && !isRegionalPassage(settings.scenario));
}
}
bool Settings::valid() const noexcept {
    return width > 0 && height > 0 && std::isfinite(fontSize) && fontSize > 0
           && std::isfinite(inspectorShare) && inspectorShare > 0 && inspectorShare < 1
           && frameProfileSamples <= maximumFrames && maximumCaptureBytes > 0
           && (capturePath.empty() || maximumFrames > 0) && camera.valid() && viewport.valid()
           && (domain == SceneDomain::ground || domain == SceneDomain::volume
               || domain == SceneDomain::mixed)
           && (scenario == Scenario::none || maximumFrames > 0) && validCoordination(*this)
           && (!simultaneousCoordination || coordinated) && validNeighbor(*this)
           && (!coordinationWindow || (coordinated && *coordinationWindow > 0))
           && validLocalSteering(*this) && validRecovery(*this) && validPassage(*this)
           && validSmoothing(*this)
           && (scenario != Scenario::resume || domain == SceneDomain::mixed || coordinated)
           && (!simulationDelta
               || ((scenario != Scenario::none || localSteering != LocalSteeringScene::none)
                   && std::isfinite(*simulationDelta) && *simulationDelta > 0));
}
namespace {
template <class T>
bool parse(std::string_view text, T& output) {
    const auto result = std::from_chars(text.data(), text.data() + text.size(), output);
    return result.ec == std::errc{} && result.ptr == text.data() + text.size();
}
} // namespace
ParsedSettings parseArguments(std::span<const std::string_view> arguments) {
    if (arguments.size() == 1 && arguments.front() == "--help")
        return {.help = true};
    Settings settings = defaultSettings();
    for (std::size_t i = 0; i < arguments.size(); ++i) {
        const auto option = arguments[i];
        if (++i == arguments.size())
            return {.error = "Option sans valeur"};
        const auto value = arguments[i];
        bool accepted{};
        if (option == "--width")
            accepted = parse(value, settings.width);
        else if (option == "--height")
            accepted = parse(value, settings.height);
        else if (option == "--font-size")
            accepted = parse(value, settings.fontSize);
        else if (option == "--inspector-share")
            accepted = parse(value, settings.inspectorShare);
        else if (option == "--frames")
            accepted = parse(value, settings.maximumFrames);
        else if (option == "--frame-profile")
            accepted =
                parse(value, settings.frameProfileSamples) && settings.frameProfileSamples > 0;
        else if (option == "--capture-bytes")
            accepted = parse(value, settings.maximumCaptureBytes);
        else if (option == "--yaw")
            accepted = parse(value, settings.camera.yaw);
        else if (option == "--pitch")
            accepted = parse(value, settings.camera.pitch);
        else if (option == "--field-of-view")
            accepted = parse(value, settings.camera.fieldOfView);
        else if (option == "--target-bytes")
            accepted = parse(value, settings.viewport.maximumTargetBytes);
        else if (option == "--render-vertices")
            accepted = parse(value, settings.viewport.maximumVertices);
        else if (option == "--render-commands")
            accepted = parse(value, settings.viewport.maximumCommands);
        else if (option == "--simulation-delta") {
            double delta{};
            accepted = parse(value, delta);
            if (accepted)
                settings.simulationDelta = delta;
        } else if (option == "--recovery-impulse") {
            double speed{};
            accepted = parse(value, speed);
            if (accepted)
                settings.recoveryImpulse = speed;
        } else if (option == "--following") {
            accepted = value == "on" || value == "off";
            if (accepted)
                settings.following = value == "on";
        } else if (option == "--smoothing") {
            accepted = value == "on" || value == "off";
            if (accepted)
                settings.smoothing = value == "on";
        } else if (option == "--player-view") {
            accepted = value == "on" || value == "off";
            if (accepted)
                settings.playerView = value == "on";
        } else if (option == "--coordination") {
            accepted = value == "on" || value == "off" || value == "simultaneous";
            if (accepted) {
                settings.coordinated = value != "off";
                settings.simultaneousCoordination = value == "simultaneous";
            }
        } else if (option == "--coordination-window") {
            std::uint64_t slots{};
            accepted = parse(value, slots) && slots > 0;
            if (accepted)
                settings.coordinationWindow = slots;
        } else if (option == "--local-steering") {
            accepted = true;
            if (value == "retarget")
                settings.localSteering = LocalSteeringScene::retarget;
            else if (value == "signal-loss")
                settings.localSteering = LocalSteeringScene::signalLoss;
            else if (value == "revoked")
                settings.localSteering = LocalSteeringScene::revoked;
            else
                accepted = false;
        } else if (option == "--neighbor") {
            accepted = true;
            if (value == "passage")
                settings.neighbor = ExternalNeighborScene::passage;
            else if (value == "conflict")
                settings.neighbor = ExternalNeighborScene::conflict;
            else if (value == "detour")
                settings.neighbor = ExternalNeighborScene::detour;
            else if (value == "transition-detour")
                settings.neighbor = ExternalNeighborScene::transitionDetour;
            else if (value == "signal-loss")
                settings.neighbor = ExternalNeighborScene::signalLoss;
            else
                accepted = false;
        } else if (option == "--domain") {
            accepted = true;
            if (value == "ground")
                settings.domain = SceneDomain::ground;
            else if (value == "volume")
                settings.domain = SceneDomain::volume;
            else if (value == "mixed")
                settings.domain = SceneDomain::mixed;
            else
                accepted = false;
        } else if (option == "--scenario") {
            accepted = true;
            if (value == "forward")
                settings.scenario = Scenario::forward;
            else if (value == "roundtrip")
                settings.scenario = Scenario::roundtrip;
            else if (value == "interrupt")
                settings.scenario = Scenario::interrupt;
            else if (value == "edit")
                settings.scenario = Scenario::edit;
            else if (value == "resume")
                settings.scenario = Scenario::resume;
            else if (value == "recovery")
                settings.scenario = Scenario::recovery;
            else if (value == "regional-recovery")
                settings.scenario = Scenario::regionalRecovery;
            else if (value == "regional-availability")
                settings.scenario = Scenario::regionalAvailability;
            else if (value == "regional-passage")
                settings.scenario = Scenario::regionalPassage;
            else if (value == "regional-passage-unknown")
                settings.scenario = Scenario::regionalPassageUnknown;
            else if (value == "regional-passage-revoked")
                settings.scenario = Scenario::regionalPassageRevoked;
            else if (value == "regional-passage-brake")
                settings.scenario = Scenario::regionalPassageBrake;
            else if (value == "regional-passage-closure")
                settings.scenario = Scenario::regionalPassageClosure;
            else if (value == "regional-passage-joint")
                settings.scenario = Scenario::regionalPassageJoint;
            else if (value == "regional-passage-joint-brake")
                settings.scenario = Scenario::regionalPassageJointBrake;
            else if (value == "regional-passage-availability")
                settings.scenario = Scenario::regionalPassageAvailability;
            else if (value == "regional-passage-streaming")
                settings.scenario = Scenario::regionalPassageStreaming;
            else
                accepted = false;
        } else if (option == "--capture") {
            accepted = !value.empty();
            settings.capturePath = value;
        } else
            return {.error = "Option inconnue : " + std::string(option)};
        if (!accepted)
            return {.error = "Valeur invalide pour " + std::string(option)};
    }
    if (!validCoordination(settings))
        return {
            .error =
                "La coordination exige le suivi desactive. En mode mixte, choisir forward, roundtrip ou interrupt sans fenetre glissante"};
    if (settings.coordinationWindow && !settings.coordinated)
        return {.error = "Une fenetre de creneaux exige la coordination Studio"};
    if (!validNeighbor(settings))
        return {.error =
                    "Le voisin externe exige Volume seul et un scenario forward ou interactif"};
    if (!validLocalSteering(settings))
        return {.error =
                    "Le steering local exige Ground ou Volume seul, sans suivi ni autre scenario"};
    if (!validRecovery(settings))
        return {
            .error =
                "Les scenarios de reprise exigent --recovery-impulse non nul. La reprise regionale utilise Volume seul"};
    if (!validPassage(settings))
        return {
            .error =
                "Le passage regional exige Ground ou Volume, sans autre coordination, suivi ni vue joueur"};
    if (!validSmoothing(settings))
        return {.error = "Le lissage exige un trajet individuel standard ou un calendrier mixte"};
    if (!settings.valid())
        return {.error = "Dimensions/police/budget invalides ; une capture exige --frames > 0"};
    return {.settings = std::move(settings)};
}
} // namespace rgn::studio

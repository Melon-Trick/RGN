// Original RGN code; see modules/LICENSE.
#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include "presentation/camera.h"
#include "graphics/viewport.h"
#include "scene/preview.h"

namespace rgn::studio {
enum class Scenario {
    none,
    forward,
    roundtrip,
    interrupt,
    edit,
    resume,
    recovery,
    regionalRecovery,
    regionalAvailability,
    regionalPassage,
    regionalPassageUnknown,
    regionalPassageRevoked,
    regionalPassageBrake,
    regionalPassageClosure,
    regionalPassageJoint,
    regionalPassageJointBrake,
    regionalPassageAvailability,
    regionalPassageStreaming
};
constexpr bool isRegionalRecovery(Scenario scenario) noexcept {
    return scenario == Scenario::regionalRecovery || scenario == Scenario::regionalAvailability;
}
constexpr bool isRegionalPassage(Scenario scenario) noexcept {
    return scenario == Scenario::regionalPassage || scenario == Scenario::regionalPassageUnknown
           || scenario == Scenario::regionalPassageRevoked
           || scenario == Scenario::regionalPassageBrake
           || scenario == Scenario::regionalPassageClosure
           || scenario == Scenario::regionalPassageJoint
           || scenario == Scenario::regionalPassageJointBrake
           || scenario == Scenario::regionalPassageAvailability
           || scenario == Scenario::regionalPassageStreaming;
}
struct Settings {
    int width{};
    int height{};
    float fontSize{};
    float inspectorShare{};
    // Zero means an interactive window with no automatic frame termination.
    std::uint64_t maximumFrames{};
    // Samples from the end of a bounded run. Zero disables diagnostics.
    std::size_t frameProfileSamples{};
    // Bounds the CPU RGBA capture buffer and output file separately. Graphics
    // driver/staging resources and allocator metadata are outside this quota.
    std::size_t maximumCaptureBytes{};
    std::string capturePath;
    CameraSettings camera;
    ViewportLimits viewport;
    SceneDomain domain;
    Scenario scenario{Scenario::none};
    std::optional<double> simulationDelta;
    std::optional<double> recoveryImpulse;
    // Presence overrides the journey's compiled configuration; false is explicit.
    std::optional<bool> following;
    std::optional<bool> smoothing;
    bool playerView{};
    bool coordinated{};
    bool simultaneousCoordination{};
    std::optional<std::uint64_t> coordinationWindow;
    ExternalNeighborScene neighbor{ExternalNeighborScene::none};
    LocalSteeringScene localSteering{LocalSteeringScene::none};
    [[nodiscard]] bool valid() const noexcept;
};
struct ParsedSettings {
    std::optional<Settings> settings;
    bool help{};
    std::string error;
};
[[nodiscard]] Settings defaultSettings() noexcept;
// Borrow arguments only during the call. No files/GPU state are touched; an
// invalid command never publishes a partially configured Settings value.
[[nodiscard]] ParsedSettings parseArguments(std::span<const std::string_view> arguments);
} // namespace rgn::studio

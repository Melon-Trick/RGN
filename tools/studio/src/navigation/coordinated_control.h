// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "coordinated_journey.h"

namespace rgn::studio {
PreviewDefinition defaultCoordinatedPreview();
CoordinatedJourneySettings defaultCoordinationSettings();
PreviewDefinition defaultCoordinatedGroundPreview();
JourneySettings coordinatedJourneySettings(JourneySettings);
CoordinatedJourneySettings defaultGroundCoordinationSettings();
CoordinatedJourneySettings defaultMixedCoordinationSettings(const JourneySettings&);

// Adapts window intents to the existing coordinated owner. A frame is the
// only entry point for advancing search, physics or scene publication.
class CoordinatedControl final : public JourneyControl {
public:
    CoordinatedControl(PreviewScene&,
                       SceneBuilders,
                       JourneySettings,
                       CoordinatedJourneySettings,
                       std::pmr::memory_resource&);
    bool request(JourneyAction) noexcept override;
    void frame(double elapsed);
    bool disturb(std::size_t member, Vec3 impulse);
    JourneyReport report() const noexcept override;
    JourneyView view() const noexcept override;
    bool requestEdit(const PreviewDefinition&, const JourneySettings&) override;
    EditReport editReport() const noexcept override;
    const JourneySettings& settings() const noexcept override;
    const NavigationConfiguration& configuration() const noexcept override;

private:
    struct Edit {
        PreviewDefinition definition;
        JourneySettings settings;
    };
    void publishEdit();
    void finishEdit(EditIssue) noexcept;
    void rebuildGuide();
    void clearGuide() noexcept;

    PreviewScene& scene_;
    SceneBuilders builders_;
    std::pmr::memory_resource& memory_;
    CoordinatedJourney journey_;
    std::pmr::vector<PredictionSegment> guide_;
    std::size_t firstSegments_{};
    std::optional<Edit> edit_;
    EditPhase editPhase_{};
    EditIssue editIssue_{};
    JourneyAction action_{};
    bool playing_{}, guideLimited_{}, invalidClock_{};
    double backlog_{};
};
} // namespace rgn::studio

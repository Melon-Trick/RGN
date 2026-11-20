// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "coordinated_journey.h"
#include "scene/regional_passage.h"

namespace rgn::studio {
namespace simulation {
class ExternalNeighborFeed;
}
enum class RegionalPassageDelivery {
    normal,
    unknownOnce,
    revokeBeforeTransfer,
    exhaustDuringPassage,
    closePort,
    invalidateRecovery,
    closeJointPort,
    awaitDetail
};

struct RegionalPassageReport : RegionalPassageInspection {
    JourneyPhase phase;
    std::array<MovementObservation, 2> observations;
    std::uint64_t navigationWork, physicalWork;
    ExecutionProblem problem;
    std::optional<std::array<MovementObservation, 2>> recoveryStops;
    SearchStatus itineraryStatus{SearchStatus::inProgress};
    std::size_t simultaneousPassages{};
    std::size_t peakPopulationBytes{}, neighborInputBytes{};
    // Charged parts of the planned and applied whole-phase separation proofs.
    CoordinationProofWork calendarProof{}, admissionProof{};
};

// Ground or Volume scenario. Joint passages share one scene clock and submit
// each physical effect to its body owner. An optional feed must outlive the
// passage and is sampled only on its owner thread. The desktop projects the pair.
class RegionalPassage final : public JourneyControl {
public:
    RegionalPassage(const PreviewScene&,
                    RegionalPassageSettings,
                    CoordinatedJourneySettings,
                    RegionalPassageDelivery,
                    std::pmr::memory_resource&,
                    const simulation::ExternalNeighborFeed* external = nullptr);
    ~RegionalPassage();
    void frame(double elapsed);
    // An accepted host offer publishes synchronously in the reference mode.
    // With a stream it admits construction, followed by publication in frame().
    [[nodiscard]] SearchSourceStatus publishAvailability(SourceRevision missing) noexcept;
    // Development host only. Replace the fixed-frame collision boxes after
    // the running pair has stopped under its existing authority.
    [[nodiscard]] bool requestCollisionEdit(SourceRevision expected, std::span<const Aabb>);
    RegionalPassageReport passageReport() const noexcept;
    std::size_t memberCount() const noexcept;
    std::optional<MovementObservation> memberObservation(std::size_t member) const noexcept;
    bool finished() const noexcept;
    bool request(JourneyAction) noexcept override;
    bool requestEdit(const PreviewDefinition&, const JourneySettings&) override {
        return false;
    }
    EditReport editReport() const noexcept override;
    JourneyReport report() const noexcept override;
    JourneyView view() const noexcept override;
    const JourneySettings& settings() const noexcept override;
    const NavigationConfiguration& configuration() const noexcept override;

private:
    struct Run;
    std::unique_ptr<Run> run_;
};
}

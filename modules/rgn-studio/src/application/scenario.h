// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "settings.h"
#include "navigation/journey.h"
#include <algorithm>
#include <cstdio>
#include <stdexcept>

namespace rgn::studio {
namespace scenario_format {
// Owned opt-in stdout record, for the desktop fixture consumer.
inline constexpr auto summary =
    "RGN Journey: phase=%s time=%.17g position=%.17g,%.17g,%.17g owner=%s nav=%llu host=%llu velocity=%.17g,%.17g,%.17g\n";
inline constexpr auto editSummary = "RGN Edit: phase=%s revision=%llu issue=%u replanned=%s\n";
inline constexpr auto proposalSummary =
    "RGN Prepared: revision=%llu:%llu search_cost=%.17g proposal_cost=%.17g phases=%zu smoothing=%s attempts=%zu shortcuts=%zu\n";
}
class ScenarioDriver {
public:
    ScenarioDriver(const Settings& settings, const PreviewScene& scene, SceneJourney& journey)
        : settings_(settings), scene_(scene), journey_(journey) {}
    void advance(double elapsed) {
        if (settings_.scenario != Scenario::none) {
            const auto phase = journey_.phase();
            if (phase == JourneyPhase::idle) {
                request(JourneyAction::planForward);
                if (edited_)
                    replanned_ = true;
            } else if (phase == JourneyPhase::ready)
                request(JourneyAction::play);
            else if (settings_.scenario == Scenario::roundtrip && phase == JourneyPhase::arrived
                     && !returning_) {
                request(JourneyAction::planReverse);
                returning_ = true;
            } else if (settings_.scenario == Scenario::interrupt && phase == JourneyPhase::executing
                       && !journey_.view().observation.state.support && !interrupted_) {
                request(JourneyAction::interrupt);
                interrupted_ = true;
            } else if (settings_.scenario == Scenario::edit && phase == JourneyPhase::executing
                       && !journey_.view().observation.state.support && !edited_) {
                auto definition = scene_.definition();
                if (definition.domain == SceneDomain::ground) {
                    const auto& destination = definition.platforms.back();
                    definition.goal = {destination.center().x,
                                       destination.maximum().y + definition.bodyHalf.y,
                                       destination.center().z};
                }
                definition.obstacles.clear();
                std::reverse(definition.platforms.begin(), definition.platforms.end());
                if (!journey_.requestEdit(definition, journey_.settings()))
                    throw std::runtime_error("Scenario edit refused; no implicit retry");
                edited_ = true;
            }
        }
        journey_.frame(settings_.simulationDelta.value_or(elapsed));
    }
    void summary() const {
        if (settings_.scenario == Scenario::none)
            return;
        const auto observation = journey_.view().observation;
        const auto p = observation.state.position;
        const char* phase = "other";
        switch (journey_.phase()) {
            case JourneyPhase::idle:
                phase = "idle";
                break;
            case JourneyPhase::planning:
                phase = "planning";
                break;
            case JourneyPhase::ready:
                phase = "ready";
                break;
            case JourneyPhase::executing:
                phase = "executing";
                break;
            case JourneyPhase::stopping:
                phase = "stopping";
                break;
            case JourneyPhase::arrived:
                phase = "arrived";
                break;
            case JourneyPhase::stopped:
                phase = "stopped";
                break;
            case JourneyPhase::failed:
                phase = "failed";
                break;
        }
        std::printf(scenario_format::summary,
                    phase,
                    observation.time,
                    p.x,
                    p.y,
                    p.z,
                    observation.owner ? "held" : "free",
                    static_cast<unsigned long long>(journey_.navigationUsed()),
                    static_cast<unsigned long long>(journey_.physicalUsed()),
                    observation.state.velocity.x,
                    observation.state.velocity.y,
                    observation.state.velocity.z);
        const auto prepared = journey_.report();
        if (prepared.proposal) {
            const auto& proposal = *prepared.proposal;
            std::printf(scenario_format::proposalSummary,
                        static_cast<unsigned long long>(proposal.revision.identity),
                        static_cast<unsigned long long>(proposal.revision.revision),
                        prepared.search.cost,
                        proposal.cost,
                        proposal.phases,
                        prepared.smoothing
                            ? (prepared.smoothing->committed ? "published" : "refused")
                            : (journey_.settings().smoothing.enabled ? "pending" : "disabled"),
                        prepared.smoothing ? prepared.smoothing->report.statistics.attempts : 0,
                        prepared.smoothing ? prepared.smoothing->report.statistics.shortcuts : 0);
        }
        if (settings_.scenario == Scenario::edit) {
            const auto edit = journey_.editReport();
            std::printf(scenario_format::editSummary,
                        edit.phase == EditPhase::published ? "published"
                        : edit.phase == EditPhase::refused ? "refused"
                                                           : "pending",
                        static_cast<unsigned long long>(edit.revision.revision),
                        static_cast<unsigned>(edit.issue),
                        replanned_ ? "yes" : "no");
        }
    }

private:
    void request(JourneyAction action) {
        if (!journey_.request(action))
            throw std::runtime_error("Scenario intent refused; no implicit retry");
    }
    const Settings& settings_;
    const PreviewScene& scene_;
    SceneJourney& journey_;
    bool returning_{}, interrupted_{}, edited_{}, replanned_{};
};
} // namespace rgn::studio

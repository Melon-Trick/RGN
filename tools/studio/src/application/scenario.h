// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "settings.h"
#include "navigation/journey.h"
#include "navigation/regional_journey.h"
#include "navigation/regional_passage.h"
#include "simulation/movement_descriptions.h"
#include <algorithm>
#include <cstdio>
#include <stdexcept>

namespace rgn::studio {
namespace scenario_format {
// Owned opt-in stdout record, for the desktop fixture consumer.
inline constexpr auto summary =
    "RGN Journey: phase=%s time=%.17g position=%.17g,%.17g,%.17g owner=%s nav=%llu host=%llu velocity=%.17g,%.17g,%.17g\n";
inline constexpr auto editSummary = "RGN Edit: phase=%s revision=%llu issue=%u replanned=%s\n";
inline constexpr auto resumeSummary = "RGN Resume: time=%.17g position=%.17g,%.17g,%.17g\n";
inline constexpr auto recoverySummary =
    "RGN Recovery: impulse=%s phase=%u connections=%zu stop=%s time=%.17g\n";
inline constexpr auto regionalRecoverySummary =
    "RGN Regional Recovery: finished=%s direct=%s alternate=%s stop=%s stop_time=%.17g position=%.17g,%.17g,%.17g owner=%s nav=%llu host=%llu windows=%zu peak_windows=%zu problem=%.*s\n";
inline constexpr auto regionalAvailabilitySummary =
    "RGN Regional Availability: wait_frames=%zu published=%s\n";
inline constexpr auto proposalSummary =
    "RGN Prepared: revision=%llu:%llu search_cost=%.17g proposal_cost=%.17g phases=%zu smoothing=%s attempts=%zu shortcuts=%zu\n";
inline constexpr auto followingSummary =
    "RGN Following: initial_override=%s effective_enabled=%s admission=%s\n";
inline constexpr auto admissionSummary = "RGN Admission: status=%u committed=%s issue=%u\n";
inline constexpr auto followingRevisionSummary =
    "RGN Following revisions: input=%llu:%llu policy=%llu:%llu permissions=%llu:%llu configuration=%llu:%llu status=%u\n";
inline constexpr auto policySummary =
    "RGN Last preparation: revision=%llu:%llu phase=%zu status=%u target_changed=%s work=%llu peak_bytes=%zu\n";
inline constexpr auto commandSummary =
    "RGN Last command: execution=%llu:%llu sequence=%llu kind=%u phase=%zu\n";
inline constexpr auto terminalVelocitySummary =
    "RGN Prepared endpoint velocity: value=%.17g,%.17g,%.17g\n";
inline constexpr auto failureSummary =
    "RGN Failure: reason=%.*s last_execution_issue=%u last_movement=%u last_refusal=%u\n";
}
class ScenarioDriver {
public:
    ScenarioDriver(const Settings& settings, const PreviewScene& scene, SceneJourney& journey)
        : settings_(settings), scene_(scene), journey_(journey) {}
    void advance(double elapsed) {
        if (settings_.scenario == Scenario::recovery && !disturbed_) {
            const auto report = journey_.report();
            if (report.phase == JourneyPhase::executing && report.command
                && report.command->kind == MovementCommandKind::advance
                && !report.command->phaseFinal
                && (settings_.domain != SceneDomain::mixed
                    || report.model == simulation::demonstration::keys::flight)) {
                if (!journey_.disturb({0, 0, *settings_.recoveryImpulse}))
                    throw std::runtime_error("Scenario impulse refused");
                disturbed_ = true;
            }
        }
        if (settings_.scenario != Scenario::none) {
            const auto phase = journey_.phase();
            if (phase == JourneyPhase::idle) {
                request(JourneyAction::planForward);
                if (edited_)
                    replanned_ = true;
            } else if (phase == JourneyPhase::ready && !journey_.awaitingCanonicalAdmission())
                request(JourneyAction::play);
            else if (settings_.scenario == Scenario::roundtrip && phase == JourneyPhase::arrived
                     && !returning_) {
                request(JourneyAction::planReverse);
                returning_ = true;
            } else if ((settings_.scenario == Scenario::interrupt
                        || settings_.scenario == Scenario::resume)
                       && phase == JourneyPhase::executing
                       && !journey_.view().observation.state.support && !interrupted_) {
                request(JourneyAction::interrupt);
                interrupted_ = true;
            } else if (settings_.scenario == Scenario::resume && phase == JourneyPhase::stopped
                       && interrupted_ && !resumed_) {
                const auto held = journey_.view().observation;
                if (held.owner || held.state.support || held.state.velocity != Vec3{})
                    throw std::runtime_error("Resume scenario requires an observed airborne stop");
                const auto position = held.state.position;
                std::printf(
                    scenario_format::resumeSummary, held.time, position.x, position.y, position.z);
                request(JourneyAction::planForward);
                resumed_ = true;
            } else if (settings_.scenario == Scenario::edit && phase == JourneyPhase::executing
                       && !journey_.view().observation.state.support && !edited_
                       && (settings_.domain != SceneDomain::mixed
                           || (journey_.currentModel() == simulation::demonstration::keys::transfer
                               && journey_.view().observation.state.velocity.y < 0))) {
                auto definition = scene_.definition();
                if (definition.domain == SceneDomain::ground) {
                    const auto& destination = definition.platforms.back();
                    definition.goal = {destination.center().x,
                                       destination.maximum().y + definition.body.bottomOffset(),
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
    bool finished() const noexcept {
        const auto phase = journey_.phase();
        if (settings_.scenario == Scenario::recovery) {
            const auto recovery = journey_.report().recovery;
            return disturbed_ && phase == JourneyPhase::arrived && recovery && recovery->stop;
        }
        if (settings_.scenario == Scenario::none
            || settings_.neighbor == ExternalNeighborScene::none)
            return phase != JourneyPhase::failed;
        const auto report = journey_.report();
        const auto view = journey_.view();
        if (!report.external || !report.external->receipt || view.observation.owner
            || view.observation.state.velocity != Vec3{})
            return false;
        const auto& receipt = *report.external->receipt;
        switch (settings_.neighbor) {
            case ExternalNeighborScene::passage:
                return phase == JourneyPhase::arrived && report.external->sampled
                       && receipt.status == ExecutionReceiptStatus::applied;
            case ExternalNeighborScene::detour:
            case ExternalNeighborScene::transitionDetour:
                return phase == JourneyPhase::arrived && report.external->sampled
                       && report.external->detourPrepared
                       && receipt.status == ExecutionReceiptStatus::applied;
            case ExternalNeighborScene::conflict:
                return phase == JourneyPhase::failed && view.observation.time == 0
                       && receipt.status == ExecutionReceiptStatus::declined
                       && receipt.problem.refusal == MovementRefusal::coverage;
            case ExternalNeighborScene::signalLoss:
                return phase == JourneyPhase::stopped && !report.external->sampled
                       && report.external->boundsValid && view.observation.time > 0
                       && receipt.status == ExecutionReceiptStatus::applied;
            case ExternalNeighborScene::none:
                return false;
        }
        return false;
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
            case JourneyPhase::completed:
                phase = "completed";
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
        if (settings_.scenario == Scenario::recovery && prepared.recovery) {
            const auto& recovery = *prepared.recovery;
            std::printf(scenario_format::recoverySummary,
                        disturbed_ ? "applied" : "absent",
                        static_cast<unsigned>(recovery.phase),
                        recovery.connections,
                        recovery.stop ? "confirmed" : "absent",
                        recovery.stop ? recovery.stop->time : -1);
        }
        if (const auto& external = prepared.external) {
            const auto peer = journey_.view().companion;
            std::printf(
                "RGN Neighbor: completed=%s sampled=%s bounds=%s sample_time=%.17g peer_z=%.17g receipt=%u refusal=%u\n",
                finished() ? "yes" : "no",
                external->sampled ? "yes" : "no",
                external->boundsValid ? "yes" : "no",
                peer ? peer->time : -1,
                peer ? peer->state.position.z : 0,
                static_cast<unsigned>(external->receipt ? external->receipt->status
                                                        : ExecutionReceiptStatus::unknown),
                static_cast<unsigned>(external->receipt ? external->receipt->problem.refusal
                                                        : MovementRefusal::none));
        }
        if (prepared.phase == JourneyPhase::failed)
            std::printf(scenario_format::failureSummary,
                        static_cast<int>(prepared.problem.size()),
                        prepared.problem.data(),
                        static_cast<unsigned>(prepared.execution.issue),
                        static_cast<unsigned>(prepared.execution.movement),
                        static_cast<unsigned>(prepared.execution.refusal));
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
        if (settings_.following.has_value() || journey_.settings().following.enabled)
            followingSummary(prepared);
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
    // Inspect retained values only. No policy/model evaluation or physical effects.
    // Indices are zero-based and enum values describe the native stage, not arrival.
    void followingSummary(const JourneyReport& report) const {
        std::printf(scenario_format::followingSummary,
                    settings_.following ? (*settings_.following ? "on" : "off") : "absent",
                    journey_.settings().following.enabled ? "yes" : "no",
                    report.following ? "recorded" : "absent");
        if (report.following) {
            const auto& admission = *report.following;
            std::printf(scenario_format::admissionSummary,
                        static_cast<unsigned>(admission.status),
                        admission.committed ? "yes" : "no",
                        static_cast<unsigned>(admission.problem.issue));
            if (admission.following) {
                const auto& stage = *admission.following;
                std::printf(scenario_format::followingRevisionSummary,
                            static_cast<unsigned long long>(stage.input.identity),
                            static_cast<unsigned long long>(stage.input.revision),
                            static_cast<unsigned long long>(stage.policy.identity),
                            static_cast<unsigned long long>(stage.policy.revision),
                            static_cast<unsigned long long>(stage.permissions.identity),
                            static_cast<unsigned long long>(stage.permissions.revision),
                            static_cast<unsigned long long>(stage.configuration.identity),
                            static_cast<unsigned long long>(stage.configuration.revision),
                            static_cast<unsigned>(stage.status));
            }
        }
        if (report.policy) {
            const auto& policy = *report.policy;
            std::printf(scenario_format::policySummary,
                        static_cast<unsigned long long>(policy.revision.identity),
                        static_cast<unsigned long long>(policy.revision.revision),
                        policy.phase,
                        static_cast<unsigned>(policy.status),
                        policy.targetChanged ? "yes" : "no",
                        static_cast<unsigned long long>(policy.work),
                        policy.peakBytes);
        }
        if (report.command) {
            const auto& command = *report.command;
            std::printf(scenario_format::commandSummary,
                        static_cast<unsigned long long>(command.execution.identity),
                        static_cast<unsigned long long>(command.execution.revision),
                        static_cast<unsigned long long>(command.sequence),
                        static_cast<unsigned>(command.kind),
                        command.phase);
            // Interrupt is a request to the host, not the old candidate's end state.
            if (command.kind != MovementCommandKind::interrupt)
                std::printf(scenario_format::terminalVelocitySummary,
                            command.terminalVelocity.x,
                            command.terminalVelocity.y,
                            command.terminalVelocity.z);
        }
    }
    void request(JourneyAction action) {
        if (!journey_.request(action))
            throw std::runtime_error("Scenario intent refused; no implicit retry");
    }
    const Settings& settings_;
    const PreviewScene& scene_;
    SceneJourney& journey_;
    bool returning_{}, interrupted_{}, edited_{}, replanned_{}, resumed_{};
    bool disturbed_{};
};
class RegionalAvailabilityCue {
public:
    explicit RegionalAvailabilityCue(std::size_t waitFrames) noexcept : waitFrames_(waitFrames) {}
    void advance(std::optional<SourceRevision> missing, auto& journey) {
        if (missing && !published_ && ++waiting_ >= waitFrames_) {
            if (journey.publishAvailability(*missing) != SearchSourceStatus::ready)
                throw std::runtime_error("Regional detail publication refused");
            published_ = true;
        }
    }
    void summary(std::optional<bool> publication = {}) const {
        std::printf(scenario_format::regionalAvailabilitySummary,
                    waiting_,
                    publication.value_or(published_) ? "yes" : "no");
    }

private:
    const std::size_t waitFrames_;
    std::size_t waiting_{};
    bool published_{};
};

class RegionalRecoveryScenario {
public:
    RegionalRecoveryScenario(const Settings& settings,
                             RegionalJourney& journey,
                             std::size_t availabilityWaitFrames) noexcept
        : settings_(settings), journey_(journey), availability_(availabilityWaitFrames) {}
    void advance(double elapsed) {
        journey_.frame(settings_.simulationDelta.value_or(elapsed));
        const auto report = journey_.report();
        if (report.recovery->phase == JourneyRecoveryPhase::waitingForDetail)
            availability_.advance(report.regional->missingDetail, journey_);
    }
    void summary() const {
        const auto report = journey_.report();
        const auto observation = journey_.view().observation;
        const auto& regional = *report.regional;
        const auto& recovery = *report.recovery;
        const auto point = observation.state.position;
        std::printf(scenario_format::regionalRecoverySummary,
                    journey_.finished() ? "yes" : "no",
                    regional.directClosed ? "closed" : "open",
                    regional.alternateObserved ? "observed" : "absent",
                    recovery.stop ? "confirmed" : "absent",
                    recovery.stop ? recovery.stop->time : -1,
                    point.x,
                    point.y,
                    point.z,
                    observation.owner ? "held" : "free",
                    static_cast<unsigned long long>(report.navigationWork),
                    static_cast<unsigned long long>(report.physicalWork),
                    regional.residentBytes,
                    regional.peakResidentBytes,
                    static_cast<int>(report.problem.size()),
                    report.problem.empty() ? "" : report.problem.data());
        if (settings_.scenario == Scenario::regionalAvailability)
            availability_.summary();
    }

private:
    const Settings& settings_;
    RegionalJourney& journey_;
    RegionalAvailabilityCue availability_;
};
class RegionalPassageScenario {
public:
    RegionalPassageScenario(const Settings& settings,
                            RegionalPassage& passage,
                            std::size_t availabilityWaitFrames) noexcept
        : settings_(settings), passage_(passage), availability_(availabilityWaitFrames) {}
    void advance(double elapsed) {
        passage_.frame(settings_.simulationDelta.value_or(elapsed));
        if (settings_.scenario == Scenario::regionalPassageAvailability
            || settings_.scenario == Scenario::regionalPassageStreaming)
            availability_.advance(passage_.passageReport().missingDetail, passage_);
    }
    void summary() const {
        const auto report = passage_.passageReport();
        std::printf(
            "RGN Regional Passage: finished=%s order=%zu,%zu arrival=%.17g,%.17g transfers=%zu unknown=%zu phase=%u nav=%llu host=%llu windows=%zu peak_windows=%zu fallback=%llu clock=%.17g protected=%s detail=%zu peak_detail=%zu regional=%zu peak_regional=%zu detail_builds=%zu detail_hits=%zu detail_work=%llu stops_confirmed=%s itinerary=%u simultaneous=%zu\n",
            passage_.finished() ? "yes" : "no",
            report.order[0] ? *report.order[0] + 1 : 0,
            report.order[1] ? *report.order[1] + 1 : 0,
            report.arrivals[0].value_or(-1),
            report.arrivals[1].value_or(-1),
            report.transfers,
            report.unknownReceipts,
            static_cast<unsigned>(report.phase),
            static_cast<unsigned long long>(report.navigationWork),
            static_cast<unsigned long long>(report.physicalWork),
            report.residentBytes,
            report.peakResidentBytes,
            static_cast<unsigned long long>(report.fallbackWork),
            report.observations[0].time,
            report.protectedHold ? "yes" : "no",
            report.detailBytes,
            report.peakDetailBytes,
            report.regionalBytes,
            report.peakRegionalBytes,
            report.detailBuilds,
            report.detailHits,
            static_cast<unsigned long long>(report.detailWork),
            report.recoveryStops ? "yes" : "no",
            static_cast<unsigned>(report.itineraryStatus),
            report.simultaneousPassages);
        if (settings_.scenario == Scenario::regionalPassageAvailability)
            availability_.summary();
        if (const auto& stream = report.streaming) {
            availability_.summary(stream->publications != 0);
            std::printf(
                "RGN Regional Streaming: frames=%zu submitted=%zu published=%zu discarded=%zu acquired=%zu resident=%zu peak=%zu reserved=%zu control=%zu owner_work=%llu construction_work=%llu max_owner_ns=%llu\n",
                stream->frames,
                stream->submissions,
                stream->publications,
                stream->discarded,
                stream->acquisitions,
                stream->residentBytes,
                stream->peakBytes,
                stream->reservedBytes,
                stream->controlBytes,
                static_cast<unsigned long long>(stream->ownerWork),
                static_cast<unsigned long long>(stream->constructionWork),
                static_cast<unsigned long long>(stream->maximumOwnerNanoseconds));
        }
    }

private:
    const Settings& settings_;
    RegionalPassage& passage_;
    RegionalAvailabilityCue availability_;
};
} // namespace rgn::studio

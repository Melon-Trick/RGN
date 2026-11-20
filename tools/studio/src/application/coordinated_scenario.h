// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "settings.h"
#include "navigation/coordinated_control.h"
#include <cstdio>
#include <stdexcept>

namespace rgn::studio {
// Scripted requests use the same control as the inspector. Enabled only by an
// explicit scenario. The terminal callback records results but cannot actuate.
class CoordinatedScenarioDriver {
public:
    CoordinatedScenarioDriver(const Settings& settings,
                              const PreviewScene& scene,
                              CoordinatedControl& journey)
        : settings_(settings), scene_(scene), journey_(journey) {}

    void advance(double elapsed) {
        if (settings_.scenario != Scenario::none)
            requestScenario();
        journey_.frame(settings_.simulationDelta.value_or(elapsed));
    }

    bool finished() const noexcept {
        const auto report = journey_.report();
        const auto phase = report.phase;
        switch (settings_.scenario) {
            case Scenario::none:
                return phase != JourneyPhase::failed;
            case Scenario::forward:
                return phase == JourneyPhase::arrived;
            case Scenario::roundtrip:
                return returning_ && phase == JourneyPhase::arrived;
            case Scenario::interrupt:
                return interrupted_ && phase == JourneyPhase::stopped;
            case Scenario::edit:
                return edited_ && journey_.editReport().phase == EditPhase::published
                       && phase == JourneyPhase::arrived;
            case Scenario::resume:
                return resumed_ && phase == JourneyPhase::arrived;
            case Scenario::recovery:
                return disturbed_ && phase == JourneyPhase::arrived && report.coordination->recovery
                       && report.coordination->recovery->phase == JourneyRecoveryPhase::arrived;
            case Scenario::regionalRecovery:
            case Scenario::regionalAvailability:
            case Scenario::regionalPassage:
            case Scenario::regionalPassageUnknown:
            case Scenario::regionalPassageRevoked:
            case Scenario::regionalPassageBrake:
            case Scenario::regionalPassageClosure:
            case Scenario::regionalPassageJoint:
            case Scenario::regionalPassageJointBrake:
            case Scenario::regionalPassageAvailability:
            case Scenario::regionalPassageStreaming:
                return false;
        }
        return false;
    }

    void summary() const {
        if (settings_.scenario == Scenario::none)
            return;
        const auto report = journey_.report();
        const auto& coordination = *report.coordination;
        const auto edit = journey_.editReport();
        const auto view = journey_.view();
        std::printf(
            "RGN Coordination: completed=%s phase=%s slots=%zu calendar=%u revision=%llu edit=%s\n",
            finished() ? "yes" : "no",
            journeyPhaseName(report.phase),
            coordination.settledSlots,
            static_cast<unsigned>(coordination.calendar.status),
            static_cast<unsigned long long>(edit.revision.revision),
            editPhaseName(edit.phase));
        if (settings_.coordinationWindow)
            std::printf("RGN Coordination windows: settled=%zu\n", coordination.settledWindows);
        if (const auto& smoothing = report.smoothing)
            std::printf(
                "RGN Coordination smoothing: committed=%s status=%u passes=%zu reshapes=%zu\n",
                smoothing->committed ? "yes" : "no",
                static_cast<unsigned>(smoothing->report.status),
                smoothing->report.statistics.completedPasses,
                smoothing->report.statistics.reshapes);
        if (coordination.recovery) {
            const auto& recovery = *coordination.recovery;
            std::printf("RGN Coordination recovery: phase=%s stop=%.17g\n",
                        journeyRecoveryPhaseName(recovery.phase),
                        recovery.stop ? recovery.stop->front().time : -1.);
        }
        const std::array bodies{view.observation, *view.companion};
        for (std::size_t i = 0; i < bodies.size(); ++i) {
            const auto& body = bodies[i];
            const auto& receipt = coordination.receipts[i];
            std::printf(
                "RGN Body %zu: position=%.17g,%.17g,%.17g time=%.17g owner=%s receipt=%llu/%llu status=%u\n",
                i + 1,
                body.state.position.x,
                body.state.position.y,
                body.state.position.z,
                body.time,
                body.owner ? "held" : "free",
                static_cast<unsigned long long>(receipt ? receipt->execution.revision : 0),
                static_cast<unsigned long long>(receipt ? receipt->sequence : 0),
                static_cast<unsigned>(receipt ? receipt->status : ExecutionReceiptStatus::unknown));
        }
    }

private:
    void request(JourneyAction action) {
        if (!journey_.request(action))
            throw std::runtime_error("Coordinated Studio scenario intent refused");
    }
    void requestScenario() {
        const auto phase = journey_.report().phase;
        if (phase == JourneyPhase::idle) {
            request(JourneyAction::planForward);
        } else if (phase == JourneyPhase::ready && !journey_.report().playing) {
            request(JourneyAction::play);
        } else if (settings_.scenario == Scenario::roundtrip && phase == JourneyPhase::arrived
                   && !returning_) {
            request(JourneyAction::planReverse);
            returning_ = true;
        } else if (settings_.scenario == Scenario::resume && phase == JourneyPhase::stopped
                   && interrupted_ && !resumed_) {
            request(JourneyAction::planForward);
            resumed_ = true;
        } else if (phase == JourneyPhase::executing) {
            const auto view = journey_.view();
            if (view.observation.state.velocity == Vec3{}
                && view.companion->state.velocity == Vec3{})
                return;
            if ((settings_.scenario == Scenario::interrupt
                 || settings_.scenario == Scenario::resume)
                && !interrupted_) {
                request(JourneyAction::interrupt);
                interrupted_ = true;
            } else if (settings_.scenario == Scenario::recovery && !disturbed_) {
                const std::size_t member = view.observation.state.velocity == Vec3{} ? 1 : 0;
                if (!journey_.disturb(member, {0, 0, *settings_.recoveryImpulse}))
                    throw std::runtime_error("Coordinated Studio disturbance refused");
                disturbed_ = true;
            } else if (settings_.scenario == Scenario::edit && !edited_) {
                auto draft = scene_.definition();
                draft.obstacles.clear();
                if (!journey_.requestEdit(draft, journey_.settings()))
                    throw std::runtime_error("Coordinated Studio scenario edit refused");
                edited_ = true;
            }
        }
    }

    const Settings& settings_;
    const PreviewScene& scene_;
    CoordinatedControl& journey_;
    bool returning_{}, interrupted_{}, edited_{}, resumed_{}, disturbed_{};
};
} // namespace rgn::studio

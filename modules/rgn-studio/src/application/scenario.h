// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "settings.h"
#include "navigation/journey.h"
#include <cstdio>
#include <stdexcept>

namespace rgn::studio {
namespace scenario_format {
// Owned opt-in stdout record, for the desktop fixture consumer.
inline constexpr auto summary="RGN Journey: phase=%s time=%.17g position=%.17g,%.17g,%.17g owner=%s nav=%llu host=%llu\n";
}
class ScenarioDriver {
public:
    ScenarioDriver(const Settings& settings,GroundJourney& journey):settings_(settings),journey_(journey){}
    void advance(double elapsed){
        if(settings_.scenario!=Scenario::none){
            const auto phase=journey_.phase();
            if(phase==JourneyPhase::idle)request(JourneyAction::planForward);
            else if(phase==JourneyPhase::ready)request(JourneyAction::play);
            else if(settings_.scenario==Scenario::roundtrip&&phase==JourneyPhase::arrived&&!returning_){request(JourneyAction::planReverse);returning_=true;}
            else if(settings_.scenario==Scenario::interrupt&&phase==JourneyPhase::executing&&!journey_.view().observation.state.support&&!interrupted_){request(JourneyAction::interrupt);interrupted_=true;}
        }
        journey_.frame(settings_.simulationDelta.value_or(elapsed));
    }
    void summary()const{
        if(settings_.scenario==Scenario::none)return;
        const auto observation=journey_.view().observation;const auto p=observation.state.position;
        const char* phase="other";
        switch(journey_.phase()){
            case JourneyPhase::idle:phase="idle";break;case JourneyPhase::planning:phase="planning";break;case JourneyPhase::ready:phase="ready";break;
            case JourneyPhase::executing:phase="executing";break;case JourneyPhase::stopping:phase="stopping";break;case JourneyPhase::arrived:phase="arrived";break;
            case JourneyPhase::stopped:phase="stopped";break;case JourneyPhase::failed:phase="failed";break;
        }
        std::printf(scenario_format::summary,phase,observation.time,p.x,p.y,p.z,observation.owner?"held":"free",
            static_cast<unsigned long long>(journey_.navigationUsed()),static_cast<unsigned long long>(journey_.physicalUsed()));
    }
private:
    void request(JourneyAction action){if(!journey_.request(action))throw std::runtime_error("Scenario intent refused; no implicit retry");}
    const Settings& settings_;GroundJourney& journey_;bool returning_{},interrupted_{};
};
} // namespace rgn::studio

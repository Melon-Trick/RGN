// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "cubic_motion.h"
#include <cmath>

namespace rgn::movement_detail {
namespace {
class Translation final:public MovementModel {
public:
    Translation(TranslationSettings settings,SourceRevision revision,MovementContact contact,std::optional<double> controlAcceleration={})
        :settings_(settings),revision_(revision),contact_(contact),controlAcceleration_(controlAcceleration){}
    SourceRevision revision()const noexcept override{return revision_;}
    MovementPrediction predict(const MovementRequest& r,Vec3 gravity,WorkContext& context)const override{
        MovementProgram program{{},{},settings_.fixedCost+settings_.costPerSecond*r.duration,settings_.priority,contact_,0};
        if(!context.work.consume(1))return {MovementStatus::workLimit,MovementRefusal::none,program};
        if(r.duration>settings_.maximumDuration)return {MovementStatus::refused,MovementRefusal::duration,program};
        if(contact_==MovementContact::continuousSupport&&(!r.initial.support||!r.terminal.support))
            return {MovementStatus::refused,MovementRefusal::support,program};
        if(controlAcceleration_&&(r.initial.support||r.terminal.support))
            return {MovementStatus::refused,MovementRefusal::support,program};
        if(r.initial.hostState!=r.terminal.hostState)return {MovementStatus::unsupported,MovementRefusal::capability,program};
        const auto distance=(r.terminal.position-r.initial.position).length();
        if(!std::isfinite(distance))return {MovementStatus::numericRange,MovementRefusal::none,program};
        if(distance>settings_.maximumRange)return {MovementStatus::refused,MovementRefusal::range,program};
        const auto c=controls(r,program);if(!c)return {MovementStatus::numericRange,MovementRefusal::none,program};
        const auto speed=velocityBound(*c,r.duration),acceleration=accelerationBound(*c,r.duration);
        if(!std::isfinite(speed)||!std::isfinite(acceleration))return {MovementStatus::numericRange,MovementRefusal::none,program};
        // Derivative control boxes give sufficient bounds for the entire cubic,
        // not sampled dynamics. This conservative primitive need not admit every
        // physically feasible curve; another registered model may tighten it.
        if(speed>settings_.maximumSpeed)return {MovementStatus::refused,MovementRefusal::velocity,program};
        if(acceleration>settings_.maximumAcceleration)return {MovementStatus::refused,MovementRefusal::acceleration,program};
        if(controlAcceleration_){
            if(!gravity.finite())return {MovementStatus::numericRange,MovementRefusal::none,program};
            const auto required=accelerationBound(*c,r.duration,{},gravity);
            if(!std::isfinite(required))return {MovementStatus::numericRange,MovementRefusal::none,program};
            if(required>*controlAcceleration_)return {MovementStatus::refused,MovementRefusal::acceleration,program};
        }
        return {MovementStatus::ready,MovementRefusal::none,program};
    }
    MovementSampleResult sample(const MovementCandidate& c,double t,WorkContext& work)const override{return sampleCubic(c,t,work);}
    MovementBoundsResult bounds(const MovementCandidate& c,double a,double b,WorkContext& work)const override{return boundCubic(c,a,b,work);}
private:
    TranslationSettings settings_;SourceRevision revision_;MovementContact contact_;std::optional<double> controlAcceleration_;
};
}
MovementCreation translation(TranslationSettings settings,SourceRevision revision,MovementContact contact) noexcept{
    if(!valid(settings))return {MovementStatus::invalidSettings,{}};
    try{return {MovementStatus::ready,std::make_shared<Translation>(settings,revision,contact)};}
    catch(const std::bad_alloc&){return {MovementStatus::allocationFailure,{}};}
}
} // namespace rgn::movement_detail

namespace rgn {
MovementCreation createFlightModel(FlightSettings settings,SourceRevision revision)noexcept{
    if(!movement_detail::valid(settings.motion)||!std::isfinite(settings.maximumControlAcceleration)
        ||settings.maximumControlAcceleration<0)return {MovementStatus::invalidSettings,{}};
    try{return {MovementStatus::ready,std::make_shared<movement_detail::Translation>(settings.motion,revision,
        MovementContact::endpointSupport,settings.maximumControlAcceleration)};}
    catch(const std::bad_alloc&){return {MovementStatus::allocationFailure,{}};}
}
} // namespace rgn

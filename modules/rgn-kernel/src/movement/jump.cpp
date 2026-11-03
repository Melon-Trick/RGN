// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "cubic_motion.h"
#include <cmath>

namespace rgn {
namespace {
class Jump final:public MovementModel {
public:
    Jump(JumpSettings settings,SourceRevision revision):settings_(settings),revision_(revision){}
    SourceRevision revision()const noexcept override{return revision_;}
    MovementPrediction predict(const MovementRequest& r,Vec3 gravity,WorkContext& context)const override{
        MovementProgram program{{},{},settings_.fixedCost+settings_.costPerSecond*r.duration,settings_.priority,MovementContact::takeoffAndLanding,0};
        if(!context.work.consume(1))return {MovementStatus::workLimit,MovementRefusal::none,program};
        if(r.duration>settings_.maximumDuration)return {MovementStatus::refused,MovementRefusal::duration,program};
        if(!r.initial.support||!r.terminal.support)return {MovementStatus::refused,MovementRefusal::support,program};
        if(r.initial.hostState!=r.terminal.hostState)return {MovementStatus::unsupported,MovementRefusal::capability,program};
        const auto direction=gravity.unit();const auto g=gravity.length();
        if(!direction||!std::isfinite(g))return {MovementStatus::unsupported,MovementRefusal::capability,program};
        const auto up=*direction*(-1),delta=r.terminal.position-r.initial.position;
        const auto height=dot(delta,up),range=(delta-up*height).length();
        const auto launch=height/r.duration+.5*g*r.duration,impact=height/r.duration-.5*g*r.duration;
        const auto initialChange=launch-dot(r.initial.velocity,up),terminalChange=dot(r.terminal.velocity,up)-impact;
        if(!std::isfinite(range)||!std::isfinite(initialChange)||!std::isfinite(terminalChange))
            return {MovementStatus::numericRange,MovementRefusal::none,program};
        if(range>settings_.maximumRange)return {MovementStatus::refused,MovementRefusal::range,program};
        // Speeds are measured along gravity's vertical axis, not the magnitude
        // of a kick relative to the incoming/outgoing requested velocity. The
        // host separately certifies that it can realize those explicit kicks.
        if(launch<0||initialChange<0||launch>settings_.maximumLaunchSpeed)return {MovementStatus::refused,MovementRefusal::launch,program};
        if(terminalChange<0||std::abs(impact)>settings_.maximumLandingSpeed)return {MovementStatus::refused,MovementRefusal::landing,program};
        program.initialVelocityChange=up*initialChange;program.terminalVelocityChange=up*terminalChange;
        const auto c=movement_detail::controls(r,program);if(!c)return {MovementStatus::numericRange,MovementRefusal::none,program};
        const auto speed=movement_detail::velocityBound(*c,r.duration,up),acceleration=movement_detail::accelerationBound(*c,r.duration,up);
        if(!std::isfinite(speed)||!std::isfinite(acceleration))return {MovementStatus::numericRange,MovementRefusal::none,program};
        if(speed>settings_.maximumHorizontalSpeed)return {MovementStatus::refused,MovementRefusal::velocity,program};
        if(acceleration>settings_.maximumHorizontalAcceleration)return {MovementStatus::refused,MovementRefusal::acceleration,program};
        return {MovementStatus::ready,MovementRefusal::none,program};
    }
    MovementSampleResult sample(const MovementCandidate& c,double t,WorkContext& context)const override{return movement_detail::sampleCubic(c,t,context);}
    MovementBoundsResult bounds(const MovementCandidate& c,double a,double b,WorkContext& context)const override{return movement_detail::boundCubic(c,a,b,context);}
private:
    JumpSettings settings_;SourceRevision revision_;
};
}
MovementCreation createJumpModel(JumpSettings settings,SourceRevision revision) noexcept{
    if(!movement_detail::valid(settings))return {MovementStatus::invalidSettings,{}};
    try{return {MovementStatus::ready,std::make_shared<Jump>(settings,revision)};}
    catch(const std::bad_alloc&){return {MovementStatus::allocationFailure,{}};}
}
} // namespace rgn

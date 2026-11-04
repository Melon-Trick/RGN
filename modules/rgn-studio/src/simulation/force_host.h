// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/navigation/execution.h>
#include "box_world.h"
#include <rgn/support/interval_arithmetic.h>

namespace rgn::studio::simulation {
class GroundContacts {
public:
    virtual ~GroundContacts()=default;
    virtual double plane()const noexcept=0;
    virtual std::optional<MovementSupport> contact(Vec3 position,Vec3 velocity)const=0;
    virtual bool covers(const Aabb&)const=0;
};
struct ForceBodySettings {
    ForceBodySettings(double mass,double force,double impulse,double braking,double contactTime,double contactPosition,
        double impulseError,std::size_t samplingBytes)
        :mass(mass),maximumForce(force),maximumImpulseSpeed(impulse),brakingAcceleration(braking),contactTimeTolerance(contactTime),
          contactPositionTolerance(contactPosition),impulseSpeedTolerance(impulseError),samplingBytes(samplingBytes) {}
    double mass,maximumForce,maximumImpulseSpeed,brakingAcceleration,contactTimeTolerance,contactPositionTolerance,impulseSpeedTolerance;
    std::size_t samplingBytes;
};
// Independent physical trajectory: integrals of actual acceleration/jerk from
// actual initial state, NEVER model positions/velocities. Bounds use scalar
// interval arithmetic over Newton's polynomial, not the model's Bezier kernel.
struct ForceMotion {
    Vec3 position,velocity,acceleration,jerk;
    double originTime{};
    MovementSample sample(double time) const {
        const auto t=time-originTime,t2=t*t*.5,t3=t*t*t*(1./6);
        return {position+velocity*t+acceleration*t2+jerk*t3,
            velocity+acceleration*t+jerk*(t*t*.5),acceleration+jerk*t,0};
    }
    std::optional<Aabb> bounds(double begin,double end) const {
        using namespace rgn::interval_detail;
        const Interval t{down(begin-originTime),up(end-originTime)};
        const auto t2=mul(mul(t,t),{.5,.5}),t3=mul(mul(mul(t,t),t),{1./6,1./6});
        const auto axis=[&](double p,double v,double a,double j){return translated(add(add(mul({v,v},t),mul({a,a},t2)),mul({j,j},t3)),p);};
        const auto x=axis(position.x,velocity.x,acceleration.x,jerk.x),y=axis(position.y,velocity.y,acceleration.y,jerk.y),z=axis(position.z,velocity.z,acceleration.z,jerk.z);
        if(!x.valid()||!y.valid()||!z.valid())return {};
        return Aabb::fromCorners({x.lo,y.lo,z.lo},{x.hi,y.hi,z.hi});
    }
};
struct ForceTrajectory final : MovementTrajectory {
    const ForceMotion& motion;double first,last;
    ForceTrajectory(const ForceMotion& motion,double first,double last):motion(motion),first(first),last(last){}
    double duration() const noexcept override{return last-first;}
    MovementSampleResult sample(double time) override{return {MovementStatus::ready,motion.sample(first+time)};}
    MovementBoundsResult bounds(double a,double b) override{return {MovementStatus::ready,motion.bounds(first+a,first+b)};}
};
class ForceHost final : public MovementCommandTarget {
public:
    ForceHost(MovementWorld& scene,const GroundContacts& contacts,MovementBody body,MovementState initial,ForceBodySettings settings)
        :scene_(scene),contacts_(contacts),identity_(body),body_(initial),settings_(settings) {}
    double horizontalGain{1}; // Explicit test fault injection, not product configuration.
    std::uint64_t appliedCommands{},physicsSteps{},normalContacts{};
    MovementObservation snapshot() const{return {identity_,scene_.revision(),version_,clock_,body_,owner_};}
    // Owner-thread scene publication only, after independently admitting the
    // unchanged physical body in the replacement world. No pose/time reset and
    // no active command can cross that boundary. Support IDs are world-local.
    bool canPublishScene()const noexcept{
        return !owner_&&!active_&&!stop_&&body_.velocity==Vec3{}&&version_!=std::numeric_limits<std::uint64_t>::max();
    }
    void publishedScene(MovementSupport support,ForceBodySettings settings)noexcept{
        body_.support=support;settings_=settings;receipt_.reset();++version_;
    }
    MovementObservation observe(MovementBody body,WorkContext& context) override {
        requirePhysics(body.value==identity_.value&&context.work.consume(1),"physical observation budget/body");return snapshot();
    }
    ExecutionReceipt reconcile(SourceRevision execution,std::uint64_t sequence,WorkContext& context) override {
        if(!context.work.consume(1))return {execution,sequence,ExecutionReceiptStatus::unknown,{ExecutionIssue::movementFailure,MovementStatus::workLimit},{}};
        if(receipt_&&receipt_->execution==execution&&receipt_->sequence==sequence)return *receipt_;
        return {execution,sequence,ExecutionReceiptStatus::unknown,{},{}};
    }
    ExecutionReceipt submit(const MovementCommand& command,WorkContext& context) override {
        const auto before=version_;
        try{return dispatch(command,context);}
        catch(const std::bad_alloc&){
            if(version_==before)return declined(command,{ExecutionIssue::movementFailure,MovementStatus::allocationFailure});
        }catch(...){
            if(version_==before)return declined(command,{ExecutionIssue::movementFailure,
                context.work.exhausted()?MovementStatus::workLimit:MovementStatus::callbackFailure});
        }
        // Effects occurred before failure: no rollback/no-effects claim.
        receipt_=ExecutionReceipt{command.execution(),command.sequence(),ExecutionReceiptStatus::unknown,{},{}};return *receipt_;
    }
    ExecutionReceipt dispatch(const MovementCommand& command,WorkContext& context) {
        if(receipt_&&receipt_->execution==command.execution()&&receipt_->sequence==command.sequence())return *receipt_;
        // One retained receipt, O(1) time/storage. An older command of this
        // grant has no cached outcome: report unknown WITHOUT replacing the
        // current receipt or reapplying effects. No unbounded command history.
        if((owner_==command.execution()||(receipt_&&receipt_->execution==command.execution()))
            &&command.sequence()<=lastSequence_)
            return {command.execution(),command.sequence(),ExecutionReceiptStatus::unknown,{},{}};
        if(command.before().body.value!=identity_.value)return declined(command,{ExecutionIssue::invalidInput});
        if(command.kind()==MovementCommandKind::begin)return begin(command,context);
        if(owner_!=command.execution())return declined(command,{ExecutionIssue::ownership});
        if(command.sequence()!=lastSequence_+1)return declined(command,{ExecutionIssue::invalidInput});
        lastSequence_=command.sequence(); // Ordered refusal consumes a message, not a physical effect.
        if(!context.work.consume(1))return declined(command,{ExecutionIssue::movementFailure,MovementStatus::workLimit});
        if(command.kind()==MovementCommandKind::interrupt) {
            lastSequence_=command.sequence();stop_=command;
            receipt_=ExecutionReceipt{command.execution(),command.sequence(),ExecutionReceiptStatus::unknown,{},{}};
            return *receipt_;
        }
        if(command.kind()==MovementCommandKind::transition) {
            if(!active_||elapsed_!=active_->candidate().request().duration)
                return declined(command,{ExecutionIssue::invalidInput});
            return begin(command,context,true);
        }
        if(command.kind()!=MovementCommandKind::advance)return declined(command,{ExecutionIssue::invalidInput});
        if(command.before().version!=version_)return declined(command,{ExecutionIssue::staleObservation});
        if(scene_.revision()!=command.candidate().sourceRevision()||command.model()->revision()!=command.candidate().modelRevision())
            return declined(command,{ExecutionIssue::movementFailure,MovementStatus::stale});
        if(!active_||command.begin()!=elapsed_||command.end()<=elapsed_||command.end()>active_->candidate().request().duration)
            return declined(command,{ExecutionIssue::invalidInput});
        auto end=command.end();
        if(command.phaseFinal()&&!landingTime(end))return declined(command,{ExecutionIssue::movementFailure,MovementStatus::refused});
        if(!advance(motion_,elapsed_,end,command.candidate(),context))return declined(command,lastPhysicsProblem_);
        elapsed_=command.end();lastSequence_=command.sequence();++appliedCommands;
        if(command.phaseFinal()&&!finishContact(command.candidate()))return appliedProblem(command,{ExecutionIssue::deviation});
        if(command.final()){owner_.reset();active_.reset();}
        receipt_=ExecutionReceipt{command.execution(),command.sequence(),ExecutionReceiptStatus::applied,{},snapshot()};return *receipt_;
    }
    // Host-owned physical continuation while cancellation is pending. It may
    // finish an airborne committed primitive, then brake on a supported surface.
    // No kernel grant renewal, target-position snap or instantaneous zero speed.
    void safetyTick(double step,WorkContext& context) {
        requirePhysics(stop_&&active_&&step>0,"pending physical interruption");
        requirePhysics(context.work.consume(1),"physical safety budget");
        if(!body_.support) {
            auto end=std::min(active_->candidate().request().duration,elapsed_+step);
            const bool final=end==active_->candidate().request().duration;
            if(final)requirePhysics(landingTime(end),"physical interruption landing");
            requirePhysics(advance(motion_,elapsed_,end,active_->candidate(),context),"physical interruption path");
            elapsed_=std::min(active_->candidate().request().duration,elapsed_+step);
            if(final)requirePhysics(finishContact(active_->candidate()),"physical interruption contact");
        } else if(body_.velocity.length()>0) {
            const auto speed=body_.velocity.length();const auto direction=body_.velocity.unit();requirePhysics(bool(direction),"physical braking direction");
            const auto time=std::min(step,speed/settings_.brakingAcceleration);
            ForceMotion brake{body_.position,body_.velocity,*direction*(-settings_.brakingAcceleration),{},0};
            const auto envelope=brake.bounds(0,time);requirePhysics(envelope&&contacts_.covers(*envelope),"braking support coverage");
            requirePhysics(advance(brake,0,time,active_->candidate(),context),"braking collision");
            if(time==speed/settings_.brakingAcceleration)body_.velocity={}; // Analytic zero-speed event, after finite deceleration.
        }
        if(body_.support&&body_.velocity==Vec3{}) {
            owner_.reset();++version_;
            receipt_=ExecutionReceipt{stop_->execution(),stop_->sequence(),ExecutionReceiptStatus::applied,{},snapshot()};
            stop_.reset();active_.reset();
        }
    }
    void impulse(Vec3 impulse) {body_.velocity=body_.velocity+impulse;++version_;}
    bool stopping() const noexcept{return bool(stop_);}
private:
    ExecutionReceipt declined(const MovementCommand& c,ExecutionProblem problem) {
        ExecutionReceipt result{c.execution(),c.sequence(),ExecutionReceiptStatus::declined,problem,snapshot()};
        if(!owner_||owner_==c.execution())receipt_=result;
        return result;
    }
    ExecutionReceipt appliedProblem(const MovementCommand& c,ExecutionProblem problem) {
        receipt_=ExecutionReceipt{c.execution(),c.sequence(),ExecutionReceiptStatus::applied,problem,snapshot()};return *receipt_;
    }
    std::optional<MovementSupport> support(Vec3 position,Vec3 velocity) const {
        return contacts_.contact(position,velocity);
    }
    ExecutionReceipt begin(const MovementCommand& c,WorkContext& context,bool transition=false) {
        if(transition?owner_!=c.execution():bool(owner_))return declined(c,{ExecutionIssue::ownership});
        if(!transition&&!context.work.consume(1))return declined(c,{ExecutionIssue::movementFailure,MovementStatus::workLimit});
        if((!transition&&c.sequence()!=1)||c.before().version!=version_||c.candidate().request().initial!=body_)
            return declined(c,{ExecutionIssue::staleObservation});
        if(scene_.revision()!=c.candidate().sourceRevision()||c.model()->revision()!=c.candidate().modelRevision())return declined(c,{ExecutionIssue::movementFailure,MovementStatus::stale});
        const auto nonnegative=[](double v){return std::isfinite(v)&&v>=0;};
        if(!std::isfinite(settings_.mass)||settings_.mass<=0||!nonnegative(settings_.maximumForce)||!nonnegative(settings_.maximumImpulseSpeed)
            ||!std::isfinite(settings_.brakingAcceleration)||settings_.brakingAcceleration<=0||!nonnegative(settings_.contactTimeTolerance)
            ||!nonnegative(settings_.contactPositionTolerance)||!nonnegative(settings_.impulseSpeedTolerance))return declined(c,{ExecutionIssue::invalidSettings});
        const auto a=sampleMovement(*c.model(),c.candidate(),0,scene_,settings_.samplingBytes,context.work,context.memory);
        const auto b=sampleMovement(*c.model(),c.candidate(),c.candidate().request().duration,scene_,settings_.samplingBytes,context.work,context.memory);
        if(a.status!=MovementStatus::ready||b.status!=MovementStatus::ready)return declined(c,{ExecutionIssue::movementFailure,a.status!=MovementStatus::ready?a.status:b.status});
        if(c.before().version!=version_||c.candidate().request().initial!=body_)return declined(c,{ExecutionIssue::staleObservation});
        auto f0=(a.sample.acceleration-scene_.gravity())*settings_.mass,f1=(b.sample.acceleration-scene_.gravity())*settings_.mass;
        f0.x*=horizontalGain;f0.z*=horizontalGain;f1.x*=horizontalGain;f1.z*=horizontalGain;
        if(!f0.finite()||!f1.finite()||f0.length()>settings_.maximumForce||f1.length()>settings_.maximumForce
            ||c.candidate().program().initialVelocityChange.length()>settings_.maximumImpulseSpeed
            ||c.candidate().program().terminalVelocityChange.length()>settings_.maximumImpulseSpeed)
            return declined(c,{ExecutionIssue::movementFailure,MovementStatus::unsupported});
        const auto initial=body_.velocity+c.candidate().program().initialVelocityChange;
        const auto acceleration=scene_.gravity()+f0/settings_.mass;
        const auto jerk=(f1-f0)/(settings_.mass*c.candidate().request().duration);
        // Integral coefficients come from actual force/mass/gravity and actual
        // body state; model position/velocity samples are deliberately unused.
        motion_={body_.position,initial,acceleration,jerk,0};
        body_.velocity=initial;body_.support=support(body_.position,initial);
        owner_=c.execution();active_=c;elapsed_=0;lastSequence_=c.sequence();++version_;++appliedCommands;
        receipt_=ExecutionReceipt{c.execution(),c.sequence(),ExecutionReceiptStatus::applied,{},snapshot()};return *receipt_;
    }
    bool landingTime(double& end) const {
        if(!active_||active_->candidate().program().contact!=MovementContact::takeoffAndLanding)return true;
        // This host's supports are horizontal, gravity uniform and vertical
        // control acceleration constant. Solve the actual descending contact.
        if(motion_.position.y!=contacts_.plane()||motion_.jerk.y!=0||motion_.acceleration.y>=0)return false;
        const auto contact=-2*motion_.velocity.y/motion_.acceleration.y;
        if(!std::isfinite(contact)||std::abs(contact-active_->candidate().request().duration)>settings_.contactTimeTolerance)return false;
        end=contact;return true;
    }
    bool advance(const ForceMotion& motion,double begin,double end,const MovementCandidate& candidate,WorkContext& context) {
        if(!context.work.consume(1)){lastPhysicsProblem_={ExecutionIssue::movementFailure,MovementStatus::workLimit};return false;}
        if(!std::isfinite(begin)||!std::isfinite(end)||end<begin){lastPhysicsProblem_={ExecutionIssue::invalidInput};return false;}
        ForceTrajectory actual(motion,begin,end);
        const auto checked=scene_.validate(candidate,actual,context);
        if(checked.status!=MovementStatus::ready){lastPhysicsProblem_={ExecutionIssue::movementFailure,checked.status,checked.refusal};return false;}
        const auto state=motion.sample(end);if(!state.position.finite()||!state.velocity.finite()){lastPhysicsProblem_={ExecutionIssue::movementFailure,MovementStatus::numericRange};return false;}
        body_.position=state.position;body_.velocity=state.velocity;body_.hostState=state.hostState;
        body_.support=support(body_.position,body_.velocity);
        clock_+=end-begin;++version_;++physicsSteps;return true;
    }
    bool finishContact(const MovementCandidate& candidate) {
        if(candidate.program().contact==MovementContact::takeoffAndLanding) {
            // Contact constraint projection is onto the PHYSICAL floor plane,
            // not the destination. Its impact time was solved from dynamics.
            if(std::abs(body_.position.y-contacts_.plane())>settings_.contactPositionTolerance||body_.velocity.y>0)return false;
            const auto impulse=-body_.velocity.y;
            if(impulse>settings_.maximumImpulseSpeed||std::abs(impulse-candidate.program().terminalVelocityChange.y)>settings_.impulseSpeedTolerance)return false;
            body_.position.y=contacts_.plane();body_.velocity.y=0;++normalContacts;
        } else body_.velocity=body_.velocity+candidate.program().terminalVelocityChange;
        body_.support=support(body_.position,body_.velocity);
        return !candidate.request().terminal.support||body_.support.has_value();
    }
    MovementWorld& scene_;const GroundContacts& contacts_;MovementBody identity_;MovementState body_;ForceBodySettings settings_;
    ForceMotion motion_{};std::optional<SourceRevision> owner_;
    std::optional<MovementCommand> active_,stop_;std::optional<ExecutionReceipt> receipt_;
    ExecutionProblem lastPhysicsProblem_{};
    double clock_{},elapsed_{};std::uint64_t version_{1},lastSequence_{};
};
} // namespace rgn::studio::simulation

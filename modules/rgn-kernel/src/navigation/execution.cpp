// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/execution.h>
#include <algorithm>
#include <cmath>
#include <limits>

namespace rgn {
namespace {
ExecutionProblem movement(MovementStatus status) {return {ExecutionIssue::movementFailure,status};}
bool finite(const MovementObservation& o) {return std::isfinite(o.time)&&o.state.position.finite()&&o.state.velocity.finite();}
bool terminal(ExecutionPhase phase) {return phase==ExecutionPhase::completed||phase==ExecutionPhase::interrupted||phase==ExecutionPhase::failed;}
bool transient(ExecutionIssue issue) {return issue==ExecutionIssue::outcomeUnknown||issue==ExecutionIssue::invalidReceipt;}
bool valid(const ExecutionProblem& problem) {
    switch(problem.issue) {
        case ExecutionIssue::none:return problem.movement==MovementStatus::ready&&problem.refusal==MovementRefusal::none;
        case ExecutionIssue::movementFailure:return problem.movement!=MovementStatus::ready
            &&(problem.refusal==MovementRefusal::none||problem.movement==MovementStatus::refused||problem.movement==MovementStatus::unsupported);
        case ExecutionIssue::invalidSettings:case ExecutionIssue::invalidInput:case ExecutionIssue::staleObservation:
        case ExecutionIssue::deviation:case ExecutionIssue::ownership:case ExecutionIssue::outcomeUnknown:
        case ExecutionIssue::invalidReceipt:case ExecutionIssue::declined:
            return problem.movement==MovementStatus::ready&&problem.refusal==MovementRefusal::none;
        default:return false;
    }
}
struct Leave {bool& busy;~Leave(){busy=false;}};
}
MovementExecution::MovementExecution(std::shared_ptr<const MovementModel> model,MovementCandidate candidate,
    MovementWorld& world,MovementExecutionSettings settings,SourceRevision execution,WorkBudget& work,
    std::pmr::memory_resource& upstream) noexcept
    :model_(std::move(model)),candidate_(candidate),world_(world),settings_(settings),execution_(execution),work_(work),upstream_(upstream) {}
MovementExecution::MovementExecution(std::unique_ptr<MovementSequence> movements,MovementWorld& world,
    const MovementEndpointQueries* queries,MovementExecutionSettings settings,MovementChecks checks,
    SourceRevision execution,WorkBudget& work,std::pmr::memory_resource& upstream) noexcept
    :movements_(std::move(movements)),queries_(queries),junctionChecks_(checks),world_(world),settings_(settings),
     execution_(execution),work_(work),upstream_(upstream) {
    if(movements_&&!movements_->phases().empty()) {
        model_=movements_->phases().front().model;candidate_=movements_->phases().front().candidate;
    }
}
ExecutionReport MovementExecution::report() const noexcept {
    return {phase_,authority_,problem_,phaseBegin_+elapsed_,interruptRequested_,work_.used(),peakSamplingBytes_,
        movementIndex_,elapsed_,peakPreparationBytes_};
}
bool MovementExecution::validSettings() const noexcept {
    return std::isfinite(settings_.positionTolerance)&&settings_.positionTolerance>=0
        &&std::isfinite(settings_.velocityTolerance)&&settings_.velocityTolerance>=0
        &&std::isfinite(settings_.timeTolerance)&&settings_.timeTolerance>=0
        &&std::isfinite(settings_.maximumStep)&&settings_.maximumStep>0
        &&(!junctionChecks_||(std::isfinite(junctionChecks_->positionTolerance)&&junctionChecks_->positionTolerance>=0
            &&std::isfinite(junctionChecks_->velocityTolerance)&&junctionChecks_->velocityTolerance>=0));
}
ExecutionProblem MovementExecution::coherent() const noexcept {
    if(movements_) {
        if(world_.revision()!=movements_->sourceRevision())return movement(MovementStatus::stale);
        if(movements_->queryRevision()) {
            if(!queries_)return {ExecutionIssue::invalidInput};
            if(queries_->revision()!=*movements_->queryRevision())return movement(MovementStatus::stale);
        }
        if(movements_->phases().empty())return {};
    }
    if (!model_||!candidate_) return {ExecutionIssue::invalidInput};
    if (world_.revision()!=candidate_->sourceRevision()||model_->revision()!=candidate_->modelRevision()) return movement(MovementStatus::stale);
    return {};
}
ExecutionProblem MovementExecution::admit() {
    if(admissionChecked_||!movements_)return {};
    const auto phases=movements_->phases();double begin=0;auto initial=movements_->request().initial;
    // P phases: one O(P) admission scan, O(1) extra storage. Later ticks inspect
    // only active/query/world epochs, and the next model before its admission.
    // No O(P) rescan/list copy per tick or per-phase controller/heap.
    // Endpoint preparation/sampling/host validation and allocator costs excluded.
    for(const auto& phase:phases) {
        if(!work_.consume(1))return movement(MovementStatus::workLimit);
        const auto& request=phase.candidate.request();
        if(!phase.model||request.initial!=initial||request.body.value!=movements_->request().body.value
            ||phase.begin!=begin||!std::isfinite(request.duration)||request.duration<=0
            ||!std::isfinite(phase.end)||phase.end<=begin||phase.end!=begin+request.duration)
            return {ExecutionIssue::invalidInput};
        if(phase.model->revision()!=phase.candidate.modelRevision()
            ||phase.candidate.sourceRevision()!=movements_->sourceRevision())return movement(MovementStatus::stale);
        initial=request.terminal;begin=phase.end;
    }
    if(initial!=movements_->request().terminal||begin!=movements_->duration())return {ExecutionIssue::invalidInput};
    admissionChecked_=true;return coherent();
}
ExecutionUpdate MovementExecution::fail(ExecutionProblem problem) noexcept {
    if (problem_.issue==ExecutionIssue::none||transient(problem_.issue)) problem_=problem;
    if (authority_==ExecutionAuthority::owned) {phase_=ExecutionPhase::needsInterruption;interruptRequested_=true;}
    else if (authority_==ExecutionAuthority::unknown) phase_=ExecutionPhase::awaitingReceipt;
    else phase_=ExecutionPhase::failed;
    return update(ExecutionEvent::failed);
}
ExecutionProblem MovementExecution::compare(const MovementObservation& observation,double elapsed,bool atTerminal) {
    if (const auto problem=coherent();problem.issue!=ExecutionIssue::none) return problem;
    if (observation.source!=candidate_->sourceRevision()) return movement(MovementStatus::stale);
    const auto time=startTime_+phaseBegin_+elapsed;
    if (!std::isfinite(time)) return movement(MovementStatus::numericRange);
    if (std::abs(observation.time-time)>settings_.timeTolerance) return {ExecutionIssue::deviation};
    MovementState expected=candidate_->request().terminal;
    if (!atTerminal) {
        const auto sampled=sampleMovement(*model_,*candidate_,elapsed,world_,settings_.maximumSamplingBytes,work_,upstream_);
        peakSamplingBytes_=std::max(peakSamplingBytes_,sampled.statistics.peakBytes);
        if (sampled.status!=MovementStatus::ready) return movement(sampled.status);
        expected.position=sampled.sample.position;expected.velocity=sampled.sample.velocity;expected.hostState=sampled.sample.hostState;
    }
    if ((observation.state.position-expected.position).length()>settings_.positionTolerance
        ||(observation.state.velocity-expected.velocity).length()>settings_.velocityTolerance
        ||observation.state.hostState!=expected.hostState) return {ExecutionIssue::deviation};
    if (atTerminal&&observation.state.support!=expected.support) return {ExecutionIssue::deviation};
    if (!atTerminal&&candidate_->program().contact==MovementContact::continuousSupport&&!observation.state.support) return {ExecutionIssue::deviation};
    return {};
}
ExecutionProposal MovementExecution::issue(MovementCommandKind kind,const MovementObservation& before,double end) {
    return issue(kind,before,end,model_,*candidate_);
}
ExecutionProposal MovementExecution::issue(MovementCommandKind kind,const MovementObservation& before,double end,
    std::shared_ptr<const MovementModel> model,MovementCandidate candidate) {
    if (sequence_==std::numeric_limits<std::uint64_t>::max()) return {fail(movement(MovementStatus::numericRange)),{}};
    const auto index=movementIndex_+(kind==MovementCommandKind::transition?1:0);
    const bool release=!movements_||index+1==movements_->phases().size();
    pending_=MovementCommand(execution_,++sequence_,kind,before,candidate,std::move(model),
        kind==MovementCommandKind::transition?0:elapsed_,end,release);
    authority_=ExecutionAuthority::unknown;phase_=ExecutionPhase::awaitingReceipt;
    if (kind==MovementCommandKind::interrupt) interruptIssued_=true;
    return {update(ExecutionEvent::commandReady),pending_};
}
ExecutionProposal MovementExecution::propose(const MovementObservation& observation,double requestedStep) {
    if (busy_) return {fail({ExecutionIssue::invalidInput}),{}};
    busy_=true;Leave leave{busy_};
    if (pending_) return {update(ExecutionEvent::awaitingReceipt),{}};
    if (terminal(phase_)) return {update(ExecutionEvent::none),{}};
    if (interruptRequested_&&authority_==ExecutionAuthority::owned) {
        if (interruptIssued_) return {update(ExecutionEvent::none),{}};
        // Stop intent uses the last confirmed body identity; the target resolves
        // its CURRENT state. No stale model callback or renewed navigation grant.
        return issue(MovementCommandKind::interrupt,*observed_,elapsed_);
    }
    if (!validSettings()) return {fail({ExecutionIssue::invalidSettings}),{}};
    if (const auto problem=coherent();problem.issue!=ExecutionIssue::none) return {fail(problem),{}};
    const auto body=movements_?movements_->request().body:candidate_->request().body;
    if (!finite(observation)||observation.body.value!=body.value
        ||!std::isfinite(requestedStep)||requestedStep<=0) return {fail({ExecutionIssue::invalidInput}),{}};
    if (phase_!=ExecutionPhase::ready) {
        if (!observed_||observation.version<observed_->version) return {fail({ExecutionIssue::staleObservation}),{}};
        if (observation.owner!=execution_) {authority_=ExecutionAuthority::notOwned;observed_=observation;return {fail({ExecutionIssue::ownership}),{}};}
    }
    const auto source=movements_?movements_->sourceRevision():candidate_->sourceRevision();
    if (observation.source!=source) return {fail(movement(MovementStatus::stale)),{}};
    if (!work_.consume(1)) return {fail(movement(MovementStatus::workLimit)),{}};
    if (phase_==ExecutionPhase::ready) {
        if (observation.owner) return {fail({ExecutionIssue::ownership}),{}};
        const auto initial=movements_?movements_->request().initial:candidate_->request().initial;
        if (observation.state!=initial) return {fail({ExecutionIssue::deviation}),{}};
        if (const auto problem=admit();problem.issue!=ExecutionIssue::none)return {fail(problem),{}};
        startTime_=observation.time;observed_=observation;
        if(movements_&&movements_->phases().empty()){phase_=ExecutionPhase::completed;return {update(ExecutionEvent::completed),{}};}
        return issue(MovementCommandKind::begin,observation,0);
    }
    if (const auto problem=compare(observation,elapsed_,phaseFinished_);problem.issue!=ExecutionIssue::none) return {fail(problem),{}};
    if (interruptRequested_||problem_.issue!=ExecutionIssue::none) return {update(ExecutionEvent::failed),{}};
    if(phaseFinished_) {
        const auto& next=movements_->phases()[movementIndex_+1];
        if(next.model->revision()!=next.candidate.modelRevision())return {fail(movement(MovementStatus::stale)),{}};
        auto request=next.candidate.request();request.initial=observation.state;
        const auto prepared=prepareMovement(*next.model,request,world_,*junctionChecks_,work_,upstream_);
        peakPreparationBytes_=std::max(peakPreparationBytes_,prepared.statistics.peakBytes);
        if(prepared.status!=MovementStatus::ready)return {fail({ExecutionIssue::movementFailure,prepared.status,prepared.refusal}),{}};
        if (const auto problem=coherent();problem.issue!=ExecutionIssue::none)return {fail(problem),{}};
        if(!prepared.candidate||prepared.candidate->modelRevision()!=next.candidate.modelRevision())return {fail(movement(MovementStatus::stale)),{}};
        if(interruptRequested_||problem_.issue!=ExecutionIssue::none)return {update(ExecutionEvent::failed),{}};
        observed_=observation;
        return issue(MovementCommandKind::transition,observation,0,next.model,*prepared.candidate);
    }
    const auto span=std::min(requestedStep,settings_.maximumStep);
    const auto end=std::min(candidate_->request().duration,elapsed_+span);
    if (!std::isfinite(end)||end<=elapsed_) return {fail(movement(MovementStatus::numericRange)),{}};
    observed_=observation;
    return issue(MovementCommandKind::advance,observation,end);
}
ExecutionUpdate MovementExecution::acknowledge(const ExecutionReceipt& receipt) {
    if (busy_) return fail({ExecutionIssue::invalidInput});
    busy_=true;Leave leave{busy_};
    if (!pending_||receipt.execution!=execution_||receipt.sequence!=pending_->sequence()) return update(ExecutionEvent::ignored);
    if (!valid(receipt.problem)) {
        if(problem_.issue==ExecutionIssue::none||transient(problem_.issue))problem_={ExecutionIssue::invalidReceipt};
        return update(ExecutionEvent::awaitingReceipt);
    }
    if (receipt.status==ExecutionReceiptStatus::unknown) {
        if (problem_.issue==ExecutionIssue::none) problem_={ExecutionIssue::outcomeUnknown};
        return update(ExecutionEvent::awaitingReceipt);
    }
    if ((receipt.status!=ExecutionReceiptStatus::applied&&receipt.status!=ExecutionReceiptStatus::declined)
        ||!receipt.observation||!finite(*receipt.observation)
        ||receipt.observation->body.value!=candidate_->request().body.value
        ||receipt.observation->version<pending_->before().version
        ||(receipt.status==ExecutionReceiptStatus::applied&&receipt.observation->version==pending_->before().version)
        ||receipt.observation->time<pending_->before().time) {
        if (problem_.issue==ExecutionIssue::none||transient(problem_.issue)) problem_={ExecutionIssue::invalidReceipt};
        return update(ExecutionEvent::awaitingReceipt);
    }
    const auto command=*pending_;const auto observation=*receipt.observation;
    pending_.reset();observed_=observation;
    authority_=observation.owner==execution_?ExecutionAuthority::owned:ExecutionAuthority::notOwned;
    if (transient(problem_.issue)) problem_={};
    if (receipt.status==ExecutionReceiptStatus::declined) {
        fail(receipt.problem.issue==ExecutionIssue::none?ExecutionProblem{ExecutionIssue::declined}:receipt.problem);
        return update(ExecutionEvent::declined);
    }
    if(command.kind()==MovementCommandKind::transition) {
        // Applied transition changes the active primitive even if a later check
        // reports a problem: interruption must address the motion now in effect.
        ++movementIndex_;phaseBegin_=movements_->phases()[movementIndex_].begin;
        model_=command.model();candidate_=command.candidate();elapsed_=0;phaseFinished_=false;
    }
    // Applied effects/authority are facts even when later checks fail. Never
    // claim rollback, release or stopping merely because navigation refused.
    if (receipt.problem.issue!=ExecutionIssue::none) return fail(receipt.problem);
    if (command.kind()==MovementCommandKind::interrupt) {
        if (authority_!=ExecutionAuthority::notOwned||observation.owner
            ||observation.state.velocity.length()>settings_.velocityTolerance) return fail({ExecutionIssue::invalidReceipt});
        phase_=ExecutionPhase::interrupted;return update(ExecutionEvent::interrupted);
    }
    const auto expectedOwner=command.final()?std::optional<SourceRevision>{}:std::optional<SourceRevision>{execution_};
    if (observation.owner!=expectedOwner) return fail({ExecutionIssue::ownership});
    if (!work_.consume(1)) return fail(movement(MovementStatus::workLimit));
    if (const auto problem=compare(observation,command.end(),command.phaseFinal());problem.issue!=ExecutionIssue::none) return fail(problem);
    if (problem_.issue!=ExecutionIssue::none) return update(ExecutionEvent::failed);
    elapsed_=command.end();
    if (command.final()) {phase_=ExecutionPhase::completed;return update(ExecutionEvent::completed);}
    phaseFinished_=command.phaseFinal();
    phase_=interruptRequested_?ExecutionPhase::needsInterruption:ExecutionPhase::active;
    return update(command.kind()==MovementCommandKind::begin||command.kind()==MovementCommandKind::transition?ExecutionEvent::began:ExecutionEvent::advanced);
}
ExecutionUpdate MovementExecution::requestInterruption() noexcept {
    if (terminal(phase_)||interruptRequested_) return update(ExecutionEvent::none);
    interruptRequested_=true;
    if (phase_==ExecutionPhase::ready) phase_=ExecutionPhase::interrupted;
    else if (phase_!=ExecutionPhase::awaitingReceipt) phase_=ExecutionPhase::needsInterruption;
    return update(ExecutionEvent::interruptionRequested);
}
} // namespace rgn

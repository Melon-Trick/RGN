// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "journey.h"
#include <cmath>
#include <limits>
#include <stdexcept>

namespace rgn::studio {
namespace {
constexpr std::array modelKeys{movementModels::walk,movementModels::jump,movementModels::dash};
MovementState supported(const simulation::GroundWorld& world,Vec3 position){
    const auto support=world.contact(position,{});if(!support)throw std::invalid_argument("Position outside supported development surfaces");
    return {position,{},support,0};
}
}
simulation::GroundWorld GroundJourney::world(const PreviewScene& scene,const JourneySettings& settings,MovementBody body){
    const auto& d=scene.definition();const auto plane=d.platforms.front().maximum().y+d.origin.y+d.bodyHalf.y;
    simulation::BoxBodyWorld box(body,scene.ground().mesh->revision(),settings.gravity,d.bodyHalf,true,plane,settings.maximumSubdivision);
    std::vector<simulation::Platform> surfaces;surfaces.reserve(d.platforms.size());
    for(const auto& p:d.platforms){
        if(p.maximum().y+d.origin.y+d.bodyHalf.y!=plane)throw std::invalid_argument("Development host requires coplanar horizontal platforms");
        surfaces.push_back({p.minimum().x+d.origin.x,p.maximum().x+d.origin.x,p.minimum().z+d.origin.z,p.maximum().z+d.origin.z});
    }
    for(const auto& obstacle:d.obstacles){const auto bounds=Aabb::fromCorners(obstacle.minimum()+d.origin,obstacle.maximum()+d.origin);
        if(!bounds)throw std::invalid_argument("Development obstacle range");box.obstacles.push_back(*bounds);}
    return {std::move(box),std::move(surfaces)};
}
GroundJourney::GroundJourney(const PreviewScene& scene,JourneySettings settings,MovementBody body,std::pmr::memory_resource& memory)
    :scene_(scene),settings_(settings),body_(body),memory_(memory),world_(world(scene,settings,body)),
      host_(world_,world_,body,supported(world_,scene.definition().spawn+scene.definition().origin),settings.physics){
    if(!std::isfinite(settings.physicalStep)||settings.physicalStep<=0||!std::isfinite(settings.playbackRate)||settings.playbackRate<=0
        ||!settings.maximumStepsPerFrame||!settings.searchExpansionsPerTick||!settings.previewSamplesPerAction
        ||!settings.gravity.finite()||settings.gravity.x!=0||settings.gravity.z!=0||settings.gravity.y>=0)
        throw std::invalid_argument("Invalid journey stepping/gravity settings");
    const std::array creations{createWalkModel(settings.walk,{10,1}),createJumpModel(settings.jump,{11,1}),createDashModel(settings.dash,{12,1})};
    for(std::size_t i=0;i<creations.size();++i){
        if(creations[i].status!=MovementStatus::ready||!models_.add(std::string(modelKeys[i]),creations[i].model))throw std::invalid_argument("Invalid development movement profile");
        configured_[i]=models_.find(modelKeys[i]);
    }
}
void GroundJourney::fail(const char* message){query_.reset();problem_=message;phase_=JourneyPhase::failed;playing_=false;} // Retire terminal workspace: A* teardown O(S+Q) in retained states/queue, allocator costs excluded; no credit refund.
bool GroundJourney::plan(bool reverse){
    if(host_.snapshot().owner||(execution_&&execution_->pending()))return false;
    if(attempt_==std::numeric_limits<std::uint64_t>::max()){fail("Attempt identity exhausted");return false;}
    // Explicit user action creates ONE new attempt/grants. advance/frame never
    // renew them. Destroy borrowers before replacing their source or budgets.
    query_.reset();execution_.reset();space_.reset();source_.source.reset();path_.clear();prediction_.clear();
    navigation_.emplace(settings_.navigationWork);physical_.emplace(settings_.physicalWork);
    problem_.clear();executionProblem_={};searchReport_={};accumulated_=0;playing_=false;next_=1;modelName_={};++attempt_;
    try{
        const auto initial=host_.snapshot().state;
        const auto destination=(reverse?scene_.definition().spawn:scene_.definition().goal)+scene_.definition().origin;
        const auto terminal=supported(world_,destination);
        const std::array anchors{initial,terminal};
        const std::array horizons{settings_.walk.maximumRange,settings_.jump.maximumRange,settings_.dash.maximumRange};
        std::array<GroundMovementChoice,3> choices;
        for(std::size_t i=0;i<choices.size();++i)choices[i]={configured_[i],horizons[i],std::span<const double>(&settings_.durations[i],1)};
        source_=buildGroundMovementSource(*scene_.ground().mesh,world_,choices,body_,settings_.generation,settings_.sourceLimits,
            {attempt_,1},*navigation_,memory_,anchors);
        if(source_.status!=SearchSourceStatus::ready){fail("Movement source refused");return false;}
        space_.emplace(*source_.source,world_,initial==terminal?SearchState{0}:SearchState{1},settings_.checks,SourceRevision{attempt_,2});
        SearchRegistry search;auto created=search.create(searchAlgorithms::aStar,*space_,{0},*navigation_,settings_.searchLimits,memory_);
        if(!created.query){fail("Search creation refused");return false;}
        query_=std::move(created.query);phase_=JourneyPhase::planning;return true;
    }catch(const std::exception& e){fail(e.what());return false;}
}
std::size_t GroundJourney::modelIndex(const MovementModel& model)const{
    for(std::size_t i=0;i<configured_.size();++i)if(configured_[i].get()==&model)return i;
    throw std::runtime_error("Unknown profile model");
}
void GroundJourney::found(){
    if(!searchReport_.pathSize)throw std::runtime_error("Empty found path");
    if(searchReport_.pathSize>settings_.maximumPathBytes/sizeof(SearchPathStep))throw std::length_error("Path output byte limit");
    path_.resize(searchReport_.pathSize);
    if(path_.capacity()>settings_.maximumPathBytes/sizeof(SearchPathStep))throw std::length_error("Path retained byte limit");
    if(query_->copyPath(path_)!=SearchCopyStatus::copied)throw std::runtime_error("Complete path copy refused");
    query_.reset();
    const auto actions=path_.empty()?0:path_.size()-1;
    const auto maximumSegments=settings_.maximumPreviewBytes/sizeof(PredictionSegment);
    if(actions>maximumSegments/settings_.previewSamplesPerAction)throw std::length_error("Prediction output byte limit");
    prediction_.reserve(actions*settings_.previewSamplesPerAction);
    if(prediction_.capacity()>maximumSegments)throw std::length_error("Prediction retained byte limit");
    WorkContext context{*navigation_,memory_};
    // A actions and S configured samples/action: O(A*S) display preparation and
    // bounded retained segments, plus model/validation/callback costs. Not an
    // execution or another planner; this diagnostic never drives body position.
    for(std::size_t action=1;action<path_.size();++action){
        const auto lookup=space_->describe(*path_[action].action,context);
        if(lookup.status!=SearchSourceStatus::ready||!lookup.transition)throw std::runtime_error("Prediction action stale/refused");
        const auto& t=*lookup.transition;
        const auto candidate=prepareMovement(*t.model,t.request,world_,settings_.checks,*navigation_,memory_);
        if(candidate.status!=MovementStatus::ready||!candidate.candidate)throw std::runtime_error("Prediction preparation refused");
        auto before=t.request.initial.position;
        for(std::size_t i=1;i<=settings_.previewSamplesPerAction;++i){
            const auto time=t.request.duration*(static_cast<double>(i)/settings_.previewSamplesPerAction);
            const auto sampled=sampleMovement(*t.model,*candidate.candidate,time,world_,settings_.execution.maximumSamplingBytes,*navigation_,memory_);
            if(sampled.status!=MovementStatus::ready)throw std::runtime_error("Prediction sampling refused");
            prediction_.push_back({before,sampled.sample.position,modelIndex(*t.model)});before=sampled.sample.position;
        }
    }
    phase_=path_.size()<=1?JourneyPhase::arrived:JourneyPhase::ready;
}
bool GroundJourney::prepareNext(){
    if(next_>=path_.size()){phase_=JourneyPhase::arrived;playing_=false;return false;}
    WorkContext context{*navigation_,memory_};const auto lookup=space_->describe(*path_[next_].action,context);
    if(lookup.status!=SearchSourceStatus::ready||!lookup.transition){fail("Execution action stale/refused");return false;}
    auto request=lookup.transition->request;WorkContext physical{*physical_,memory_};
    request.initial=host_.observe(body_,physical).state;
    const auto candidate=prepareMovement(*lookup.transition->model,request,world_,settings_.checks,*navigation_,memory_);
    if(candidate.status!=MovementStatus::ready||!candidate.candidate){executionProblem_={ExecutionIssue::movementFailure,candidate.status,candidate.refusal};fail("Observed junction preparation refused");return false;}
    modelName_=modelKeys[modelIndex(*lookup.transition->model)];
    execution_.emplace(lookup.transition->model,*candidate.candidate,world_,settings_.execution,SourceRevision{attempt_,next_},*navigation_,memory_);
    phase_=JourneyPhase::executing;return true;
}
void GroundJourney::synchronize(){
    const auto report=execution_->report();executionProblem_=report.problem;
    if(report.phase==ExecutionPhase::completed){execution_.reset();++next_;if(next_>=path_.size()){phase_=JourneyPhase::arrived;playing_=false;}}
    else if(report.phase==ExecutionPhase::interrupted){phase_=JourneyPhase::stopped;playing_=false;}
    else if(report.phase==ExecutionPhase::failed)fail("Movement execution failed");
    else if(report.interruptionRequested){phase_=JourneyPhase::stopping;}
}
void GroundJourney::advance(){
    if(query_){searchReport_=query_->advance(settings_.searchExpansionsPerTick);
        if(searchReport_.status==SearchStatus::found)found();
        else if(searchReport_.status!=SearchStatus::inProgress)fail("Search terminated without complete route");return;}
    if(phase_!=JourneyPhase::ready&&phase_!=JourneyPhase::executing&&phase_!=JourneyPhase::stopping)return;
    if(!execution_&&!prepareNext())return;
    WorkContext physical{*physical_,memory_};
    // At most a zero-time begin plus one physical interval, never a retry loop.
    for(unsigned command=0;command<2;++command){
        if(execution_->pending()){
            if(host_.stopping())host_.safetyTick(settings_.physicalStep,physical);
            const auto pending=*execution_->pending();execution_->acknowledge(host_.reconcile(pending.execution(),pending.sequence(),physical));
            synchronize();break;
        }
        const auto proposal=execution_->propose(host_.observe(body_,physical),settings_.physicalStep);
        if(!proposal.command){synchronize();break;}
        execution_->acknowledge(host_.submit(*proposal.command,physical));
        const auto began=proposal.command->kind()==MovementCommandKind::begin;synchronize();
        if(!began||!execution_||execution_->report().phase!=ExecutionPhase::active)break;
    }
}
void GroundJourney::step(){try{advance();}catch(const std::exception& e){fail(e.what());}}
void GroundJourney::play()noexcept{if(phase_==JourneyPhase::ready||phase_==JourneyPhase::executing||phase_==JourneyPhase::stopping)playing_=true;}
void GroundJourney::interrupt()noexcept{
    if(query_){query_->cancel();query_.reset();phase_=JourneyPhase::stopped;playing_=false;}
    else if(execution_){execution_->requestInterruption();phase_=JourneyPhase::stopping;playing_=true;}
    else if(phase_==JourneyPhase::ready){phase_=JourneyPhase::stopped;playing_=false;}
}
void GroundJourney::frame(double elapsed){
    const auto action=queued_;queued_=JourneyAction::none;
    switch(action){case JourneyAction::none:break;case JourneyAction::planForward:plan(false);break;case JourneyAction::planReverse:plan(true);break;
        case JourneyAction::play:play();break;case JourneyAction::pause:pause();break;case JourneyAction::step:pause();step();return;case JourneyAction::interrupt:interrupt();break;}
    if(phase_==JourneyPhase::planning){step();return;}
    if(!playing_)return;
    if(!std::isfinite(elapsed)||elapsed<0||!std::isfinite(accumulated_+elapsed*settings_.playbackRate)){fail("Invalid simulation clock");return;}
    accumulated_+=elapsed*settings_.playbackRate;
    for(std::size_t i=0;i<settings_.maximumStepsPerFrame&&playing_&&accumulated_>=settings_.physicalStep;++i){
        const auto before=host_.snapshot().time;step();
        // Charge only actual physical elapsed time (last intervals may be short).
        // A configured step cap bounds frame work; remaining backlog stays visible.
        accumulated_=std::max(0.,accumulated_-(host_.snapshot().time-before));
    }
}
bool GroundJourney::request(JourneyAction action)noexcept{
    if(action==JourneyAction::none||queued_!=JourneyAction::none)return false;queued_=action;return true;
}
JourneyReport GroundJourney::report()const noexcept{
    return {phase_,playing_,queued_!=JourneyAction::none,navigationUsed(),physicalUsed(),accumulated_,next_,modelName_,problem_,searchReport_.status,source_.status,executionProblem_};
}
const char* journeyPhaseName(JourneyPhase phase)noexcept{
    switch(phase){case JourneyPhase::idle:return "Au depart";case JourneyPhase::planning:return "Recherche";case JourneyPhase::ready:return "Pret";
        case JourneyPhase::executing:return "Execution";case JourneyPhase::stopping:return "Arret physique";case JourneyPhase::arrived:return "Arrivee observee";
        case JourneyPhase::stopped:return "Interrompu";case JourneyPhase::failed:return "Refus / erreur";}return "Inconnu";
}
} // namespace rgn::studio

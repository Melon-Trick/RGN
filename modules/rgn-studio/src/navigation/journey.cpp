// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "journey.h"
#include "simulation/movement_descriptions.h"
#include <cmath>
#include <limits>
#include <stdexcept>
#include <type_traits>

namespace rgn::studio {
namespace {
constexpr std::array modelKeys{simulation::demonstration::keys::walk,simulation::demonstration::keys::jump,simulation::demonstration::keys::dash};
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
GroundJourney::Profile GroundJourney::profile(const JourneySettings& settings,std::uint64_t revision){
    const auto nonnegative=[](double value){return std::isfinite(value)&&value>=0;};
    const auto positive=[&](double value){return nonnegative(value)&&value>0;};
    if(!std::isfinite(settings.physicalStep)||settings.physicalStep<=0||!std::isfinite(settings.playbackRate)||settings.playbackRate<=0
        ||!settings.maximumStepsPerFrame||!settings.searchExpansionsPerTick||!settings.previewSamplesPerAction
        ||!settings.gravity.finite()||settings.gravity.x!=0||settings.gravity.z!=0||settings.gravity.y>=0
        ||!positive(settings.generation.edgeSpacing)||!nonnegative(settings.generation.maximumProjectionDistance)
        ||!nonnegative(settings.checks.positionTolerance)||!nonnegative(settings.checks.velocityTolerance)
        ||!nonnegative(settings.execution.positionTolerance)||!nonnegative(settings.execution.velocityTolerance)
        ||!nonnegative(settings.execution.timeTolerance)||!positive(settings.execution.maximumStep)||settings.physicalStep>settings.execution.maximumStep
        ||!settings.physics.valid())
        throw std::invalid_argument("Invalid journey settings");
    for(const auto duration:settings.durations)if(!positive(duration))throw std::invalid_argument("Invalid movement duration");
    configuration(settings,{revision,revision}); // Same typed validation before admitting a draft.
    const std::array descriptions{settings.walk,settings.jump,settings.dash};
    Profile result;
    for(std::size_t i=0;i<descriptions.size();++i){
        const auto created=MovementBuilder(descriptions[i]).build({10+i,revision});
        if(created.status!=MovementStatus::ready||!result.registry.add(std::string(modelKeys[i]),created.model))throw std::invalid_argument("Invalid development movement profile");
        result.models[i]=result.registry.find(modelKeys[i]);
    }
    return result;
}
NavigationConfiguration GroundJourney::configuration(const JourneySettings& settings,SourceRevision revision){
    const NavigationSettings values{settings.strategy,settings.searchLimits,settings.checks,settings.sequenceLimits,
        settings.execution,settings.maximumPathBytes};
    auto resolved=NavigationConfigurationBuilder().common(values,revision).requestPolicy({})
        .resolve(revision,settings.maximumStrategyKeyLength);
    if(!resolved.configuration)throw std::invalid_argument("Invalid navigation configuration");
    return std::move(*resolved.configuration);
}
GroundJourney::GroundJourney(PreviewScene& scene,const GroundBuilder& builder,JourneySettings settings,MovementBody body,std::pmr::memory_resource& memory)
    :scene_(scene),builder_(builder),settings_(settings),body_(body),memory_(memory),world_(world(scene,settings,body)),
      host_(world_,world_,body,supported(world_,scene.definition().spawn+scene.definition().origin),settings.physics){
    auto configured=profile(settings,scene.ground().mesh->revision().revision);
    models_=std::move(configured.registry);configured_=std::move(configured.models);
}
struct GroundJourney::EditCandidate{
    PreviewScene scene;JourneySettings settings;simulation::GroundWorld world;Profile profile;
};
GroundJourney::~GroundJourney()=default;
void GroundJourney::retireRoute()noexcept{
    // Destroy borrowers before their world/mesh/profile. O(S+Q+A+P) teardown
    // for states, queue, prepared phases, preview; allocator costs excluded.
    // NavigationPlan retires its own search/source on completion. No refund.
    execution_.reset();plan_.reset();prediction_.clear();
}
bool GroundJourney::requestEdit(const PreviewDefinition& definition,const JourneySettings& settings){
    if(queued_!=JourneyAction::none||requestedEdit_||pendingEdit_)return false;
    // Bound the retained draft BEFORE copying external vectors. For B boxes,
    // O(B) copy/O(B) payload; later scene construction separately caps triangles,
    // Ground and retained capacities. Caller storage/allocator metadata excluded.
    const auto boxes=definition.maximumGeometryBytes/sizeof(Aabb);
    if(definition.platforms.size()>boxes||definition.obstacles.size()>boxes-definition.platforms.size()){
        editPhase_=EditPhase::refused;editIssue_=EditIssue::geometryLimit;return false;
    }
    try{requestedEdit_.emplace(EditRequest{definition,settings});}
    catch(const std::bad_alloc&){editPhase_=EditPhase::refused;editIssue_=EditIssue::allocation;return false;}
    editPhase_=EditPhase::queued;editIssue_=EditIssue::none;return true;
}
void GroundJourney::stageEdit(){
    auto request=std::move(*requestedEdit_);requestedEdit_.reset();
    const auto current=scene_.ground().mesh->revision();
    if(current.revision==std::numeric_limits<std::uint64_t>::max()){
        editPhase_=EditPhase::refused;editIssue_=EditIssue::revisionExhausted;return;
    }
    const SourceRevision revision{current.identity,current.revision+1};
    try{
        editIssue_=EditIssue::settings;auto configured=profile(request.settings,revision.revision);
        if(request.definition.bodyHalf!=scene_.definition().bodyHalf){editPhase_=EditPhase::refused;editIssue_=EditIssue::bodyShape;return;}
        editIssue_=EditIssue::buildOrDefinition;
        PreviewScene candidate(std::move(request.definition),builder_,revision,memory_);
        if(candidate.ground().mesh->revision()!=revision)throw std::invalid_argument("Builder returned another revision");
        editIssue_=EditIssue::bodyState;auto physical=world(candidate,request.settings,body_);
        if(physical.plane()!=world_.plane())throw std::invalid_argument("Changing the physical contact plane requires another host capability");
        supported(physical,candidate.definition().spawn+candidate.definition().origin);
        supported(physical,candidate.definition().goal+candidate.definition().origin);
        pendingEdit_=std::make_unique<EditCandidate>(EditCandidate{std::move(candidate),request.settings,std::move(physical),std::move(configured)});
    }catch(const std::bad_alloc&){editPhase_=EditPhase::refused;editIssue_=EditIssue::allocation;return;}
    catch(const std::exception&){editPhase_=EditPhase::refused;return;}
    editPhase_=EditPhase::waitingForStop;editIssue_=EditIssue::none;
    if(host_.snapshot().owner)interrupt(); // OLD world, commands and physical grant.
    else publishEdit();
}
void GroundJourney::publishEdit(){
    if(!pendingEdit_||host_.snapshot().owner)return;
    auto& candidate=*pendingEdit_;const auto before=host_.snapshot();
    const auto support=candidate.world.contact(before.state.position,before.state.velocity);
    auto issue=EditIssue::none;
    if(!host_.canPublishScene()||!support||before.state.hostState!=0)issue=EditIssue::bodyState;
    else{
        const auto half=candidate.scene.definition().bodyHalf;
        const auto infinity=std::numeric_limits<double>::infinity();
        const auto p=before.state.position;auto low=p-half,high=p+half;
        low={std::nextafter(low.x,-infinity),std::nextafter(low.y,-infinity),std::nextafter(low.z,-infinity)};
        high={std::nextafter(high.x,infinity),std::nextafter(high.y,infinity),std::nextafter(high.z,infinity)};
        const auto body=Aabb::fromCorners(low,high);
        if(!body)issue=EditIssue::bodyState;
        else for(const auto& obstacle:candidate.world.physics.obstacles)if(body->overlaps(obstacle)){issue=EditIssue::collision;break;}
    }
    if(issue!=EditIssue::none){pendingEdit_.reset();editPhase_=EditPhase::refused;editIssue_=issue;return;}
    // One owner-thread publication, no callbacks/allocations after admission.
    // Move payloads, never reconstruct the actuator. O(Bold+Mold) destruction,
    // O(1) moves, old borrowers retired first. Candidate build/check are separate;
    // old+candidate payload peaks are bounded by their individual public quotas.
    static_assert(std::is_nothrow_move_assignable_v<PreviewScene>);
    static_assert(std::is_nothrow_move_assignable_v<simulation::GroundWorld>);
    static_assert(std::is_nothrow_move_assignable_v<MovementRegistry>);
    retireRoute();scene_=std::move(candidate.scene);world_=std::move(candidate.world);
    models_=std::move(candidate.profile.registry);configured_=std::move(candidate.profile.models);settings_=candidate.settings;
    host_.publishedScene(*support,settings_.physics);
    pendingEdit_.reset();phase_=JourneyPhase::idle;playing_=false;accumulated_=0;next_=0;modelName_={};
    problem_.clear();executionProblem_={};navigationReport_={};
    editPhase_=EditPhase::published;editIssue_=EditIssue::none;
}
void GroundJourney::fail(const char* message){plan_.reset();problem_=message;phase_=JourneyPhase::failed;playing_=false;} // Retire planner borrowers/workspace; execution may still own real control. No credit refund or fake stop.
bool GroundJourney::plan(bool reverse){
    if(requestedEdit_||pendingEdit_||host_.snapshot().owner||(execution_&&execution_->pending()))return false;
    if(attempt_==std::numeric_limits<std::uint64_t>::max()){fail("Attempt identity exhausted");return false;}
    // Explicit user action creates ONE new attempt/grants. advance/frame never
    // renew them. Destroy borrowers before replacing their source or budgets.
    retireRoute();
    navigation_.emplace(settings_.navigationWork);physical_.emplace(settings_.physicalWork);
    problem_.clear();executionProblem_={};navigationReport_={};accumulated_=0;playing_=false;next_=1;modelName_={};++attempt_;
    try{
        const auto initial=host_.snapshot().state;
        const auto destination=(reverse?scene_.definition().spawn:scene_.definition().goal)+scene_.definition().origin;
        const auto terminal=supported(world_,destination);
        const std::array horizons{settings_.walk.limits.maximumRange,settings_.jump.limits.maximumRange,settings_.dash.limits.maximumRange};
        std::array<MovementChoice,3> choices;
        for(std::size_t i=0;i<choices.size();++i)choices[i]={configured_[i],horizons[i],std::span<const double>(&settings_.durations[i],1)};
        const auto resolved=configuration(settings_,scene_.ground().mesh->revision());SearchRegistry search;
        auto built=NavigationBuilder().body(body_,world_).configuration(resolved).search(search).movements(choices)
            .ground(*scene_.ground().mesh,world_,settings_.generation,settings_.sourceLimits)
            .build(initial,terminal,{attempt_,1},*navigation_,memory_);
        navigationReport_.problem=built.problem;
        if(!built.plan){fail("Navigation composition refused");return false;}
        plan_=std::move(built.plan);navigationReport_=plan_->report();phase_=JourneyPhase::planning;return true;
    }catch(const std::exception& e){fail(e.what());return false;}
}
std::size_t GroundJourney::modelIndex(const MovementModel& model)const{
    for(std::size_t i=0;i<configured_.size();++i)if(configured_[i].get()==&model)return i;
    throw std::runtime_error("Unknown profile model");
}
void GroundJourney::found(){
    auto sequence=plan_->takeSequence();
    if(!sequence)throw std::runtime_error("Complete prepared sequence missing");
    const auto phases=sequence->phases();
    const auto maximumSegments=settings_.maximumPreviewBytes/sizeof(PredictionSegment);
    if(phases.size()>maximumSegments/settings_.previewSamplesPerAction)throw std::length_error("Prediction output byte limit");
    prediction_.reserve(phases.size()*settings_.previewSamplesPerAction);
    if(prediction_.capacity()>maximumSegments)throw std::length_error("Prediction retained byte limit");
    // A prepared phases, S display samples/phase: O(A*S) samples and bounded
    // retained segments, plus model/callback/allocator costs. The planner already
    // validated these candidates: no second source/path/preparation pipeline.
    // Display data never drives physical position or establishes completion.
    for(const auto& phase:phases){
        auto before=phase.candidate.request().initial.position;
        for(std::size_t i=1;i<=settings_.previewSamplesPerAction;++i){
            const auto time=phase.candidate.request().duration*(static_cast<double>(i)/settings_.previewSamplesPerAction);
            const auto sampled=sampleMovement(*phase.model,phase.candidate,time,world_,settings_.execution.maximumSamplingBytes,*navigation_,memory_);
            if(sampled.status!=MovementStatus::ready)throw std::runtime_error("Prediction sampling refused");
            prediction_.push_back({before,sampled.sample.position,modelIndex(*phase.model)});before=sampled.sample.position;
        }
    }
    const auto& resolved=plan_->configuration().values();
    execution_.emplace(std::move(sequence),world_,nullptr,resolved.execution,resolved.checks,
        SourceRevision{attempt_,1},*navigation_,memory_);
    plan_.reset();phase_=JourneyPhase::ready;
}
void GroundJourney::synchronize(){
    const auto report=execution_->report();executionProblem_=report.problem;next_=report.movementIndex+1;
    if(report.phase==ExecutionPhase::completed){execution_.reset();++next_;phase_=JourneyPhase::arrived;playing_=false;}
    else if(report.phase==ExecutionPhase::interrupted){execution_.reset();phase_=JourneyPhase::stopped;playing_=false;}
    else if(report.phase==ExecutionPhase::failed)fail("Movement execution failed");
    else if(report.interruptionRequested){phase_=JourneyPhase::stopping;}
}
void GroundJourney::advance(){
    if(plan_){navigationReport_=plan_->advance(settings_.searchExpansionsPerTick);
        if(navigationReport_.phase==NavigationPhase::ready)found();
        else if(navigationReport_.phase!=NavigationPhase::planning)fail("Navigation terminated without complete prepared route");return;}
    if(phase_!=JourneyPhase::ready&&phase_!=JourneyPhase::executing&&phase_!=JourneyPhase::stopping)return;
    if(!execution_)return;
    WorkContext physical{*physical_,memory_};
    // At most a zero-time begin/transition plus one physical interval; no retry.
    for(unsigned command=0;command<2;++command){
        if(execution_->pending()){
            if(host_.stopping())host_.safetyTick(settings_.physicalStep,physical);
            const auto pending=*execution_->pending();execution_->acknowledge(host_.reconcile(pending.execution(),pending.sequence(),physical));
            synchronize();break;
        }
        const auto proposal=execution_->propose(host_.observe(body_,physical),settings_.physicalStep);
        if(!proposal.command){synchronize();break;}
        modelName_=modelKeys[modelIndex(*proposal.command->model())];
        execution_->acknowledge(host_.submit(*proposal.command,physical));
        const auto began=proposal.command->kind()==MovementCommandKind::begin||proposal.command->kind()==MovementCommandKind::transition;
        if(phase_==JourneyPhase::ready)phase_=JourneyPhase::executing;
        synchronize();
        if(!began||!execution_||execution_->report().phase!=ExecutionPhase::active)break;
    }
}
void GroundJourney::step(){try{advance();if(pendingEdit_&&!host_.snapshot().owner)publishEdit();}catch(const std::exception& e){fail(e.what());}}
void GroundJourney::play()noexcept{if(phase_==JourneyPhase::ready||phase_==JourneyPhase::executing||phase_==JourneyPhase::stopping)playing_=true;}
void GroundJourney::interrupt()noexcept{
    if(plan_){plan_->cancel();navigationReport_=plan_->report();plan_.reset();phase_=JourneyPhase::stopped;playing_=false;}
    else if(execution_){execution_->requestInterruption();phase_=JourneyPhase::stopping;playing_=true;}
    else if(phase_==JourneyPhase::ready){phase_=JourneyPhase::stopped;playing_=false;}
}
void GroundJourney::frame(double elapsed){
    if(requestedEdit_)stageEdit();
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
    if(action==JourneyAction::none||queued_!=JourneyAction::none||requestedEdit_||pendingEdit_)return false;queued_=action;return true;
}
JourneyReport GroundJourney::report()const noexcept{
    return {phase_,playing_,queued_!=JourneyAction::none||bool(requestedEdit_)||bool(pendingEdit_),navigationUsed(),physicalUsed(),accumulated_,next_,modelName_,problem_,navigationReport_.search.status,navigationReport_.problem.source,executionProblem_,navigationReport_.problem};
}
const char* journeyPhaseName(JourneyPhase phase)noexcept{
    switch(phase){case JourneyPhase::idle:return "Au depart";case JourneyPhase::planning:return "Recherche";case JourneyPhase::ready:return "Pret";
        case JourneyPhase::executing:return "Execution";case JourneyPhase::stopping:return "Arret physique";case JourneyPhase::arrived:return "Arrivee observee";
        case JourneyPhase::stopped:return "Interrompu";case JourneyPhase::failed:return "Refus / erreur";}return "Inconnu";
}
const char* editPhaseName(EditPhase phase)noexcept{
    switch(phase){case EditPhase::none:return "Aucune edition";case EditPhase::queued:return "Edition demandee";
        case EditPhase::waitingForStop:return "Edition : attente d'arret physique";case EditPhase::published:return "Edition publiee : planifier explicitement";
        case EditPhase::refused:return "Edition refusee, scene conservee";}return "Inconnu";
}
const char* editIssueName(EditIssue issue)noexcept{
    switch(issue){case EditIssue::none:return "";case EditIssue::geometryLimit:return "Quota du brouillon geometrique";
        case EditIssue::buildOrDefinition:return "Definition ou construction Ground refusee";case EditIssue::settings:return "Reglages de parcours invalides";
        case EditIssue::bodyShape:return "Changer la forme du corps n'est pas pris en charge";case EditIssue::bodyState:return "Etat physique non admissible dans le nouveau monde";
        case EditIssue::collision:return "Le corps actuel chevauche un nouvel obstacle";case EditIssue::allocation:return "Allocation du candidat refusee";
        case EditIssue::revisionExhausted:return "Identite de revision epuisee";}return "Inconnu";
}
} // namespace rgn::studio

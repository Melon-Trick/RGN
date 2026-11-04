// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/navigation.h>
#include "../support/quota_resource.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace rgn {
namespace {
struct Failure {NavigationProblem problem;};
void require(bool value,NavigationIssue issue){if(!value)throw Failure{{issue}};}
void sourceStatus(SearchSourceStatus status){if(status!=SearchSourceStatus::ready)throw Failure{{NavigationIssue::source,status}};}
struct Leave {bool& busy;~Leave(){busy=false;}};
class Plan final:public NavigationPlan {
public:
    Plan(NavigationConfiguration configuration,MovementWorld& world,MovementSequenceRequest request,SourceRevision revision,
        WorkBudget& work,std::pmr::memory_resource& upstream)
        :configuration_(std::move(configuration)),world_(world),request_(request),revision_(revision),worldRevision_(world.revision()),
         work_(work),upstream_(upstream),pathMemory_(configuration_.values().maximumPathBytes,upstream),path_(&pathMemory_) {
        report_.phase=NavigationPhase::planning;report_.search.revision=revision;report_.controlBytes=sizeof(Plan);
    }
    const NavigationConfiguration& configuration()const noexcept override{return configuration_;}
    NavigationReport report()const noexcept override{return report_;}
    bool current()const noexcept{return world_.revision()==worldRevision_&&source_->revision()==sourceRevision_;}
    void health() {
        require(!cancelled_,NavigationIssue::invalidInput);require(!fault_,NavigationIssue::invalidInput);
        require(!work_.exhausted(),NavigationIssue::workLimit);require(current(),NavigationIssue::stale);
        require(!pathMemory_.exhausted(),NavigationIssue::memoryLimit);require(!pathMemory_.allocationFailed(),NavigationIssue::allocationFailure);
    }
    void retire()noexcept {query_.reset();space_.reset();ownedSource_.reset();source_=nullptr;
        std::pmr::vector<SearchPathStep> empty(&pathMemory_);path_.swap(empty);}
    NavigationReport advance(std::uint64_t maximum)override {
        if(busy_){fault_=true;return report_;}
        busy_=true;Leave leave{busy_};if(report_.phase!=NavigationPhase::planning)return report_;
        try {
            health();report_.search=query_->advance(maximum);health();
            require(report_.search.revision==revision_,NavigationIssue::invalidInput);
            if(report_.search.status==SearchStatus::found)assemble();
            else if(report_.search.status!=SearchStatus::inProgress){report_.problem.issue=NavigationIssue::search;report_.phase=NavigationPhase::failed;}
        }catch(Failure failure){report_.problem=failure.problem;report_.phase=NavigationPhase::failed;}
        catch(const std::bad_alloc&){report_.problem.issue=pathMemory_.exhausted()?NavigationIssue::memoryLimit:NavigationIssue::allocationFailure;report_.phase=NavigationPhase::failed;}
        catch(...){report_.problem.issue=NavigationIssue::callbackFailure;report_.phase=NavigationPhase::failed;}
        report_.peakPathBytes=pathMemory_.peak();
        if(cancelled_){report_.phase=NavigationPhase::cancelled;report_.problem={};sequence_.reset();}
        if(report_.phase!=NavigationPhase::planning)retire();return report_;
    }
    void cancel()noexcept override {
        cancelled_=true;if(busy_)return;
        if(report_.phase==NavigationPhase::planning||report_.phase==NavigationPhase::ready){
            report_.phase=NavigationPhase::cancelled;sequence_.reset();retire();
        }
    }
    std::unique_ptr<MovementSequence> takeSequence()noexcept override {
        if(busy_){fault_=true;return {};}
        return report_.phase==NavigationPhase::ready?std::move(sequence_):nullptr;
    }
    std::optional<MovementExecution> execution(SourceRevision identity)override {
        if(busy_){fault_=true;return {};}
        if(report_.phase!=NavigationPhase::ready||!sequence_)return {};
        return std::optional<MovementExecution>(std::in_place,std::move(sequence_),world_,nullptr,
            configuration_.values().execution,configuration_.values().checks,identity,work_,upstream_);
    }
    void assemble() {
        const auto& settings=configuration_.values();
        require(report_.search.pathSize>0&&report_.search.pathSize<=path_.max_size(),NavigationIssue::path);
        require(report_.search.pathSize<=settings.maximumPathBytes/sizeof(SearchPathStep),NavigationIssue::memoryLimit);
        const auto count=report_.search.pathSize-1;require(count<=settings.sequence.maximumPhases,NavigationIssue::memoryLimit);
        path_.resize(report_.search.pathSize);
        const auto copied=query_->copyPath(path_);health();
        require(copied==SearchCopyStatus::copied,NavigationIssue::path);query_.reset();
        require(path_.front().state==start_&&path_.back().state==goal_&&!path_.front().action
            &&path_.front().cost==0,NavigationIssue::path);
        detail::QuotaResource scratch(settings.sequence.maximumScratchBytes,upstream_);
        try {
            std::pmr::vector<MovementPhase> phases(&scratch);phases.reserve(count);WorkContext context{work_,scratch};
            auto initial=request_.initial;
            // A selected actions: O(A) descriptions/copies, O(A) scratch phases
            // and O(A) retained path before preparation. No geometry/edge cache.
            // Reuse common validators/search; callback, allocator and candidate
            // preparation costs are additional, never assumed O(1).
            for(std::size_t index=1;index<path_.size();++index) {
                require(path_[index].action.has_value(),NavigationIssue::invalidInput);
                auto lookup=space_->describe(*path_[index].action,context);health();sourceStatus(lookup.status);
                require(bool(lookup.transition),NavigationIssue::invalidInput);const auto& edge=*lookup.transition;
                require(edge.from==path_[index-1].state&&edge.target==path_[index].state
                    &&edge.request.initial==initial&&edge.request.body.value==request_.body.value,NavigationIssue::invalidInput);
                phases.push_back({edge.model,{},edge.request.duration,edge.request.terminal});initial=edge.request.terminal;
            }
            require(initial==request_.terminal,NavigationIssue::invalidInput);
            require(!scratch.exhausted(),NavigationIssue::memoryLimit);require(!scratch.allocationFailed(),NavigationIssue::allocationFailure);
            auto limits=settings.sequence;
            // Existing phase array stays live while the sequence prepares.
            // Subtract its LIVE bytes from the same scratch cap; pass the REAL
            // upstream so retained output never points at this temporary arena.
            limits.maximumScratchBytes-=scratch.resident();
            auto prepared=MovementSequenceBuilder().phases(phases).checks(settings.checks).limits(limits)
                .prepare(request_,world_,nullptr,revision_,work_,upstream_);
            report_.sequence=prepared.statistics;
            report_.peakAssemblyBytes=std::max(scratch.peak(),scratch.resident()+prepared.statistics.peakScratchBytes);
            health();if(prepared.status!=MovementStatus::ready)throw Failure{{NavigationIssue::movement,SearchSourceStatus::ready,
                SearchCreationStatus::ready,prepared.status,prepared.refusal}};
            require(prepared.sequence&&prepared.sequence->cost()==report_.search.cost,NavigationIssue::path);
            sequence_=std::move(prepared.sequence);report_.phase=NavigationPhase::ready;
        }catch(...) {report_.peakAssemblyBytes=std::max(report_.peakAssemblyBytes,scratch.peak());
            if(scratch.exhausted())throw Failure{{NavigationIssue::memoryLimit}};
            if(scratch.allocationFailed())throw Failure{{NavigationIssue::allocationFailure}};throw;}
    }
    NavigationConfiguration configuration_;MovementWorld& world_;MovementSequenceRequest request_;
    SourceRevision revision_,worldRevision_,sourceRevision_{};SearchState start_{},goal_{};
    WorkBudget& work_;std::pmr::memory_resource& upstream_;
    detail::QuotaResource pathMemory_;std::pmr::vector<SearchPathStep> path_;
    std::unique_ptr<MovementSource> ownedSource_;MovementSource* source_{};
    std::optional<MovementSearchSpace> space_;std::unique_ptr<SearchQuery> query_;
    std::unique_ptr<MovementSequence> sequence_;NavigationReport report_{};
    bool busy_{},fault_{},cancelled_{};
};
} // namespace
NavigationBuilder& NavigationBuilder::body(MovementBody body,MovementWorld& world)noexcept{body_=body;world_=&world;return *this;}
NavigationBuilder& NavigationBuilder::configuration(const NavigationConfiguration& value)noexcept{configuration_=&value;return *this;}
NavigationBuilder& NavigationBuilder::search(const SearchRegistry& value)noexcept{search_=&value;return *this;}
NavigationBuilder& NavigationBuilder::movements(std::span<const MovementChoice> value)noexcept{choices_=value;movementsSelected_=true;return *this;}
NavigationBuilder& NavigationBuilder::ground(const GroundMesh& mesh,GroundStateSampler& sampler,GroundMovementSettings settings,GroundMovementLimits limits)noexcept{
    ground_=GroundInput{&mesh,&sampler,settings,limits};volume_.reset();source_.reset();return *this;
}
NavigationBuilder& NavigationBuilder::volume(const Volume& volume,std::span<const VolumeMovementVariant> variants,VolumeMovementLimits limits)noexcept{
    volume_=VolumeInput{&volume,variants,limits};ground_.reset();source_.reset();return *this;
}
NavigationBuilder& NavigationBuilder::source(MovementSource& source,SearchState initial,SearchState terminal)noexcept{
    source_=SourceInput{&source,initial,terminal};ground_.reset();volume_.reset();return *this;
}
NavigationBuild NavigationBuilder::build(MovementState initial,MovementState terminal,SourceRevision revision,
    WorkBudget& work,std::pmr::memory_resource& upstream)const {
    if(busy_){fault_=true;return {{NavigationIssue::invalidInput},{}};}
    busy_=true;Leave leave{busy_};
    std::optional<detail::QuotaResource> scratch;
    try {
        require(!fault_,NavigationIssue::invalidInput);
        require(body_&&world_&&configuration_&&search_&&(ground_||volume_||source_),NavigationIssue::invalidSettings);
        // An advanced source owns its transitions/models already. Separate
        // choices cannot reconfigure it; reject instead of silently ignoring
        // even an explicit empty selection. Check before any source callback.
        const auto resolvedMovements=configuration_->hasMovements();
        require(!resolvedMovements||!movementsSelected_,NavigationIssue::invalidSettings);
        require(!source_||!movementsSelected_,NavigationIssue::invalidSettings);
        require(!source_||!resolvedMovements,NavigationIssue::unsupported);
        require(initial.position.finite()&&initial.velocity.finite()&&terminal.position.finite()&&terminal.velocity.finite(),NavigationIssue::invalidInput);
        require(!work.exhausted(),NavigationIssue::workLimit);
        auto plan=std::make_unique<Plan>(*configuration_,*world_,MovementSequenceRequest{initial,terminal,*body_},revision,work,upstream);
        const auto choices=resolvedMovements?plan->configuration_.movementChoices():choices_;
        SearchState start,goal;const auto& settings=plan->configuration_.values();
        if(ground_) {
            require(movementsSelected_||resolvedMovements,NavigationIssue::invalidSettings);const std::array anchors{initial,terminal};
            auto built=buildGroundMovementSource(*ground_->mesh,*ground_->sampler,choices,*body_,ground_->settings,ground_->limits,revision,work,upstream,anchors);
            sourceStatus(built.status);require(bool(built.source),NavigationIssue::invalidInput);
            plan->report_.sourceResidentBytes=built.statistics.residentBytes;plan->report_.sourceControlBytes=built.statistics.controlBytes;
            plan->report_.sourcePeakBytes=built.statistics.peakBytes;
            plan->ownedSource_=std::move(built.source);start={0};goal=initial==terminal?SearchState{0}:SearchState{1};
        }else if(volume_) {
            require(movementsSelected_||resolvedMovements,NavigationIssue::invalidSettings);
            auto built=buildVolumeMovementSource(*volume_->volume,initial,terminal,volume_->variants,choices,*body_,volume_->limits,revision,work,upstream);
            sourceStatus(built.status);require(bool(built.source),NavigationIssue::invalidInput);
            plan->report_.sourceResidentBytes=built.statistics.residentBytes;plan->report_.sourceControlBytes=built.statistics.controlBytes;
            plan->report_.sourcePeakBytes=built.statistics.peakBytes;
            plan->ownedSource_=std::move(built.source);start=built.initialState;goal=built.goalState;
        }else {plan->source_=source_->source;start=source_->initial;goal=source_->terminal;}
        if(plan->ownedSource_)plan->source_=plan->ownedSource_.get();plan->sourceRevision_=plan->source_->revision();
        scratch.emplace(settings.sequence.maximumScratchBytes,upstream);WorkContext context{work,*scratch};
        const auto healthy=[&]{plan->health();require(!scratch->exhausted(),NavigationIssue::memoryLimit);
            require(!scratch->allocationFailed(),NavigationIssue::allocationFailure);};
        const auto from=plan->source_->state(start,context);healthy();sourceStatus(from.status);
        const auto to=plan->source_->state(goal,context);healthy();sourceStatus(to.status);
        require(from.state&&to.state&&*from.state==initial&&*to.state==terminal,NavigationIssue::invalidInput);
        plan->start_=start;plan->goal_=goal;
        plan->space_.emplace(*plan->source_,*world_,goal,settings.checks,revision);
        auto created=search_->create(settings.strategy,*plan->space_,start,work,settings.search,upstream);
        plan->health();require(!fault_,NavigationIssue::invalidInput);
        if(created.status!=SearchCreationStatus::ready)return {{NavigationIssue::strategy,SearchSourceStatus::ready,created.status},{}};
        require(bool(created.query),NavigationIssue::invalidInput);plan->query_=std::move(created.query);return {{},std::move(plan)};
    }catch(Failure failure){return {failure.problem,{}};}
    catch(const std::bad_alloc&){return {{scratch&&scratch->exhausted()?NavigationIssue::memoryLimit:NavigationIssue::allocationFailure},{}};}
    catch(...){return {{NavigationIssue::callbackFailure},{}};}
}
} // namespace rgn

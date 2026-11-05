// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/navigation.h>
#include <rgn/planning/movement_graph.h>
#include "path_preparation.h"
#include <array>

namespace rgn {
namespace {
using navigation_detail::Failure;using navigation_detail::require;using navigation_detail::sourceStatus;
struct Leave{bool& busy;~Leave(){busy=false;}};
template<class T>bool owned(const std::shared_ptr<T>& value){return value&&value.use_count()>0;}
bool terminal(ExecutionPhase p){return p==ExecutionPhase::completed||p==ExecutionPhase::interrupted||p==ExecutionPhase::failed;}
// Standard aliasing pins the native dependencies even if a registered solver
// retains a graph beyond the navigation owner. Source is destroyed FIRST.
// O(1) ownership/control; source config/state generation and host storage are
// separate. No forwarding implementation, per-agent mesh copy or inverse graph.
struct Proposals {
    std::shared_ptr<const GroundMesh> mesh;std::shared_ptr<GroundStateSampler> sampler;
    std::shared_ptr<const Volume> volume;std::unique_ptr<MovementSource> source;
};
class Session final:public NavigationSession {
public:
    Session(NavigationConfiguration config,std::shared_ptr<MovementWorld> current,MovementSequenceRequest request,
        NavigationSessionRevisions revisions,WorkBudget& work,std::pmr::memory_resource& upstream)
        :configuration_(std::move(config)),current_(std::move(current)),request_(request),revisions_(revisions),work_(&work),
         upstream_(upstream),pathMemory_(configuration_.values().maximumPathBytes,upstream),path_(&pathMemory_){
        report_.phase=NavigationSessionPhase::planning;report_.source=revisions.source;
        report_.graphControlBytes=sizeof(MovementSearchGraph);report_.controlBytes=sizeof(Session);
    }
    const NavigationConfiguration& configuration()const noexcept override{return configuration_;}
    NavigationSessionReport report()const noexcept override{return report_;}
    void refresh(){if(query_)report_.search=query_->report();if(work_)report_.planningWork=work_->used();report_.peakPathBytes=pathMemory_.peak();}
    void clearPath()noexcept{std::pmr::vector<SearchPathStep> empty(&pathMemory_);path_.swap(empty);}
    void health(){
        require(!fault_&&!cancelled_,NavigationIssue::invalidInput);require(!work_->exhausted(),NavigationIssue::workLimit);
        require(source_->revision()==revisions_.source&&graph_->revision()==revisions_.graph,NavigationIssue::stale);
        require(!pathMemory_.exhausted(),NavigationIssue::memoryLimit);require(!pathMemory_.allocationFailed(),NavigationIssue::allocationFailure);
    }
    void physical(){health();require(snapshot_->revision()==current_->revision(),NavigationIssue::stale);}
    void failed(NavigationProblem problem){report_.problem=problem;report_.phase=NavigationSessionPhase::failed;sequence_.reset();clearPath();}
    void settle(){
        if(cancelled_){
            if(query_){query_->cancel();refresh();query_.reset();work_=nullptr;}
            sequence_.reset();clearPath();report_.phase=NavigationSessionPhase::cancelled;report_.problem={};
        }
        else if(fault_)failed({NavigationIssue::invalidInput});
        refresh();
    }
    NavigationSessionReport advance(std::uint64_t maximum)override{
        if(busy_){fault_=true;return report_;}busy_=true;Leave leave{busy_};
        if(report_.phase!=NavigationSessionPhase::planning)return report_;
        try{
            health();refresh();require(report_.search.graph==revisions_.graph&&report_.search.search.revision==revisions_.request,NavigationIssue::invalidInput);
            report_.search=query_->advance(maximum);health();
            require(report_.search.graph==revisions_.graph&&report_.search.search.revision==revisions_.request,NavigationIssue::invalidInput);
            if(report_.search.search.status==SearchStatus::found)assemble();
            else if(report_.search.search.status==SearchStatus::noPath)report_.phase=NavigationSessionPhase::noPath;
            else if(report_.search.search.status!=SearchStatus::inProgress)failed({NavigationIssue::search});
        }catch(Failure failure){failed(failure.problem);}
        catch(const std::bad_alloc&){failed({pathMemory_.exhausted()?NavigationIssue::memoryLimit:NavigationIssue::allocationFailure});}
        catch(...){failed({NavigationIssue::callbackFailure});}
        settle();return report_;
    }
    void assemble(){
        physical();const auto& settings=configuration_.values();const auto search=report_.search.search;
        static_cast<void>(navigation_detail::pathTransitions(search.pathSize,settings));
        require(search.pathSize<=path_.max_size(),NavigationIssue::path);path_.resize(search.pathSize);
        const auto copied=query_->copyPath(path_);physical();require(copied==SearchCopyStatus::copied,NavigationIssue::path);
        auto prepared=navigation_detail::preparePath(path_,search,report_.initial,report_.terminal,*graph_,*current_,request_,
            revisions_.request,settings,*work_,upstream_,[this]{physical();});
        report_.sequence=prepared.statistics;report_.peakAssemblyBytes=std::max(report_.peakAssemblyBytes,prepared.peakScratchBytes);
        physical();if(prepared.problem.issue!=NavigationIssue::none)throw Failure{prepared.problem};
        sequence_=std::move(prepared.sequence);report_.phase=NavigationSessionPhase::ready;clearPath();
    }
    NavigationSessionUpdate update(std::shared_ptr<MovementWorld> snapshot,const SearchChangeSet& changes,
        SourceRevision request,WorkBudget& work)override{
        using Status=IncrementalUpdateStatus;
        if(busy_){fault_=true;return {{Status::busy,SearchStatus::invalidSource,0},false,{NavigationIssue::invalidInput}};}
        if(cancelled_||fault_)return {{Status::terminal,SearchStatus::cancelled,0},false,{}};
        if(!owned(snapshot))return {{Status::invalidUpdate,SearchStatus::invalidSource,0},false,{NavigationIssue::invalidSettings}};
        busy_=true;Leave leave{busy_};bool committed=false;std::uint64_t used{};
        try{
            auto next=std::make_shared<MovementSearchGraph>(source_,snapshot,configuration_.values().checks,changes.to());
            const auto before=query_->report();
            const auto result=query_->update(next,changes,{report_.initial,report_.terminal,request},work);
            used=result.work;
            const auto after=query_->report();
            committed=after.graph!=before.graph&&after.graph==changes.to()&&after.search.revision==request;
            if(committed){
                // Commit metadata BEFORE retiring old owners: their destructors
                // may call back. At most old+new views, no version ancestry.
                auto oldGraph=std::move(graph_);auto oldSnapshot=std::move(snapshot_);
                graph_=std::move(next);snapshot_=std::move(snapshot);revisions_.graph=changes.to();revisions_.request=request;work_=&work;
                report_.phase=NavigationSessionPhase::planning;report_.problem={};report_.sequence={};sequence_.reset();clearPath();
                oldGraph.reset();oldSnapshot.reset();health();
            }
            if(result.accepted()&&!committed){fault_=true;failed({NavigationIssue::invalidInput});}
            else if(result.status==Status::terminal)failed({NavigationIssue::search});
            settle();return {result,committed,report_.problem};
        }catch(Failure failure){failed(failure.problem);settle();
            const auto problem=cancelled_?SearchStatus::cancelled:failure.problem.issue==NavigationIssue::stale?SearchStatus::stale:
                failure.problem.issue==NavigationIssue::workLimit?SearchStatus::workLimit:SearchStatus::invalidSource;
            return {{Status::terminal,problem,used},committed,report_.problem};}
        catch(const std::bad_alloc&){return {{Status::refused,SearchStatus::allocationFailure,used},committed,{NavigationIssue::allocationFailure}};}
        catch(...){return {{Status::refused,SearchStatus::callbackFailure,used},committed,{NavigationIssue::callbackFailure}};}
    }
    void cancel()noexcept override{cancelled_=true;if(busy_)return;busy_=true;Leave leave{busy_};settle();}
    SearchCopyStatus copyPath(std::span<SearchPathStep> output)noexcept override{
        if(busy_){fault_=true;return SearchCopyStatus::notReady;}
        if(report_.phase!=NavigationSessionPhase::ready||!query_)return SearchCopyStatus::notReady;
        busy_=true;Leave leave{busy_};
        try{physical();const auto copied=query_->copyPath(output);
            if(copied==SearchCopyStatus::workLimit||copied==SearchCopyStatus::stale)failed({NavigationIssue::search});
            settle();return copied;
        }catch(Failure failure){failed(failure.problem);settle();
            return failure.problem.issue==NavigationIssue::stale?SearchCopyStatus::stale:SearchCopyStatus::notReady;}
        catch(...){failed({NavigationIssue::callbackFailure});settle();return SearchCopyStatus::notReady;}
    }
    const MovementSequence* prepared()const noexcept override{return sequence_.get();}
    NavigationAdmission admit(SourceRevision identity,WorkBudget& work)override{
        if(busy_){fault_=true;return {NavigationAdmissionStatus::refused,{NavigationIssue::invalidInput}};}
        busy_=true;Leave leave{busy_};
        if(execution_){const auto r=execution_->report();
            if(execution_->pending()||r.authority!=ExecutionAuthority::notOwned||!terminal(r.phase))
                return {NavigationAdmissionStatus::authorityUnresolved,{}};
        }
        if(report_.phase!=NavigationSessionPhase::ready||!sequence_)return {NavigationAdmissionStatus::notReady,{}};
        if(lastExecution_==identity)return {NavigationAdmissionStatus::refused,{NavigationIssue::invalidInput}};
        try{
            physical();const auto& settings=configuration_.values();
            execution_.emplace(std::move(sequence_),*current_,nullptr,settings.execution,settings.checks,identity,work,upstream_);
            lastExecution_=identity;
            if(cancelled_||fault_){execution_->requestInterruption();settle();return {NavigationAdmissionStatus::refused,{NavigationIssue::invalidInput}};}
            return {NavigationAdmissionStatus::ready,{}};
        }catch(Failure failure){failed(failure.problem);return {NavigationAdmissionStatus::refused,failure.problem};}
    }
    std::optional<ExecutionReport> execution()const noexcept override{return execution_?std::optional{execution_->report()}:std::nullopt;}
    std::optional<ExecutionProposal> propose(const MovementObservation& observation,double step)override{
        if(busy_){fault_=true;return {};}if(!execution_)return {};busy_=true;Leave leave{busy_};
        auto result=execution_->propose(observation,step);settle();return result;
    }
    std::optional<ExecutionUpdate> acknowledge(const ExecutionReceipt& receipt)override{
        if(busy_){fault_=true;return {};}if(!execution_)return {};busy_=true;Leave leave{busy_};
        auto result=execution_->acknowledge(receipt);settle();return result;
    }
    std::optional<ExecutionUpdate> requestInterruption()noexcept override{
        if(busy_){fault_=true;return {};}if(!execution_)return {};busy_=true;Leave leave{busy_};
        return execution_->requestInterruption();
    }
    const MovementCommand* pending()const noexcept override{return execution_&&execution_->pending()?&*execution_->pending():nullptr;}
    NavigationConfiguration configuration_;std::shared_ptr<MovementWorld> current_;
    std::shared_ptr<MovementSource> source_;std::shared_ptr<MovementWorld> snapshot_;
    MovementSequenceRequest request_;NavigationSessionRevisions revisions_;WorkBudget* work_;std::pmr::memory_resource& upstream_;
    detail::QuotaResource pathMemory_;std::pmr::vector<SearchPathStep> path_;
    std::shared_ptr<MovementSearchGraph> graph_;std::unique_ptr<IncrementalSearchSession> query_;
    std::unique_ptr<MovementSequence> sequence_;std::optional<MovementExecution> execution_;
    std::optional<SourceRevision> lastExecution_;NavigationSessionReport report_{};
    bool busy_{},fault_{},cancelled_{};
};
} // namespace
NavigationSessionBuild NavigationBuilder::buildSession(MovementState initial,MovementState terminal,NavigationSessionRevisions revisions,
    WorkBudget& work,std::pmr::memory_resource& upstream)const{
    if(busy_){fault_=true;return {{NavigationIssue::invalidInput},{}};}busy_=true;Leave leave{busy_};
    std::optional<detail::QuotaResource> scratch;
    try{
        require(!fault_,NavigationIssue::invalidInput);
        require(body_&&configuration_&&incremental_&&owned(worldOwner_)&&owned(snapshot_)&&(ground_||volume_||source_),NavigationIssue::invalidSettings);
        require(configuration_->values().incremental.has_value(),NavigationIssue::invalidSettings);
        const bool resolved=configuration_->hasMovements();
        require(!resolved||!movementsSelected_,NavigationIssue::invalidSettings);
        require(!source_||!movementsSelected_,NavigationIssue::invalidSettings);require(!source_||!resolved,NavigationIssue::unsupported);
        require((!ground_||(owned(meshOwner_)&&owned(samplerOwner_)))&&(!volume_||owned(volumeOwner_))&&(!source_||owned(sourceOwner_)),NavigationIssue::invalidSettings);
        require(initial.position.finite()&&initial.velocity.finite()&&terminal.position.finite()&&terminal.velocity.finite(),NavigationIssue::invalidInput);
        require(!work.exhausted(),NavigationIssue::workLimit);
        auto session=std::make_unique<Session>(*configuration_,worldOwner_,MovementSequenceRequest{initial,terminal,*body_},revisions,work,upstream);
        session->snapshot_=snapshot_;const auto choices=resolved?session->configuration_.movementChoices():choices_;
        SearchState start,goal;const auto& settings=session->configuration_.values();
        if(ground_||volume_){
            require(movementsSelected_||resolved,NavigationIssue::invalidSettings);auto root=std::make_shared<Proposals>();
            root->mesh=meshOwner_;root->sampler=samplerOwner_;root->volume=volumeOwner_;
            if(ground_){const std::array anchors{initial,terminal};
                auto built=buildGroundMovementSource(*root->mesh,*root->sampler,choices,*body_,ground_->settings,ground_->limits,revisions.source,work,upstream,anchors);
                sourceStatus(built.status);require(bool(built.source),NavigationIssue::invalidInput);
                session->report_.sourceResidentBytes=built.statistics.residentBytes;session->report_.sourcePeakBytes=built.statistics.peakBytes;
                session->report_.sourceControlBytes=built.statistics.controlBytes+sizeof(Proposals);
                root->source=std::move(built.source);start={0};goal=initial==terminal?SearchState{0}:SearchState{1};
            }else{
                auto built=buildVolumeMovementSource(*root->volume,initial,terminal,volume_->variants,choices,*body_,volume_->limits,revisions.source,work,upstream);
                sourceStatus(built.status);require(bool(built.source),NavigationIssue::invalidInput);
                session->report_.sourceResidentBytes=built.statistics.residentBytes;session->report_.sourcePeakBytes=built.statistics.peakBytes;
                session->report_.sourceControlBytes=built.statistics.controlBytes+sizeof(Proposals);
                root->source=std::move(built.source);start=built.initialState;goal=built.goalState;
            }
            session->source_=std::shared_ptr<MovementSource>(root,root->source.get());
        }else{session->source_=sourceOwner_;start=source_->initial;goal=source_->terminal;}
        require(session->source_->revision()==revisions.source,NavigationIssue::stale);
        session->report_.initial=start;session->report_.terminal=goal;
        session->graph_=std::make_shared<MovementSearchGraph>(session->source_,session->snapshot_,settings.checks,revisions.graph);
        scratch.emplace(settings.sequence.maximumScratchBytes,upstream);WorkContext context{work,*scratch};
        const auto healthy=[&]{session->health();require(!scratch->exhausted(),NavigationIssue::memoryLimit);
            require(!scratch->allocationFailed(),NavigationIssue::allocationFailure);require(!fault_,NavigationIssue::invalidInput);};
        const auto from=session->source_->state(start,context);healthy();sourceStatus(from.status);
        const auto to=session->source_->state(goal,context);healthy();sourceStatus(to.status);
        require(from.state&&to.state&&*from.state==initial&&*to.state==terminal,NavigationIssue::invalidInput);
        const auto resources=*settings.incremental;
        auto created=incremental_->create(settings.strategy,session->graph_,{start,goal,revisions.request},
            {settings.search.maximumStates,settings.search.maximumQueuedEntries,settings.search.maximumBytes,
             resources.maximumScratchBytes,resources.maximumChangedStates},work,upstream);
        healthy();if(created.status!=IncrementalCreationStatus::ready)return {{NavigationIssue::strategy},{},created.status};
        require(bool(created.session),NavigationIssue::invalidInput);session->query_=std::move(created.session);session->refresh();
        require(session->report_.search.graph==revisions.graph&&session->report_.search.search.revision==revisions.request,NavigationIssue::invalidInput);
        return {{},std::move(session)};
    }catch(Failure failure){return {failure.problem,{}};}
    catch(const std::bad_alloc&){return {{scratch&&scratch->exhausted()?NavigationIssue::memoryLimit:NavigationIssue::allocationFailure},{}};}
    catch(...){return {{NavigationIssue::callbackFailure},{}};}
}
} // namespace rgn

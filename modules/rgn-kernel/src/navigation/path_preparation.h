// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/navigation/navigation.h>
#include "../support/quota_resource.h"
#include "../support/binary_cost.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace rgn::navigation_detail {
struct Failure {NavigationProblem problem;};
inline void require(bool value,NavigationIssue issue){if(!value)throw Failure{{issue}};}
inline void sourceStatus(SearchSourceStatus status){if(status!=SearchSourceStatus::ready)throw Failure{{NavigationIssue::source,status}};}
inline std::size_t pathTransitions(std::size_t size,const NavigationSettings& settings){
    require(size>0,NavigationIssue::path);
    require(size<=settings.maximumPathBytes/sizeof(SearchPathStep),NavigationIssue::memoryLimit);
    require(size-1<=settings.sequence.maximumPhases,NavigationIssue::memoryLimit);return size-1;
}
struct PathPreparation {
    NavigationProblem problem;MovementSequenceStatistics statistics{};
    std::size_t peakScratchBytes{};std::unique_ptr<MovementSequence> sequence;
};
// One private preparation kernel for complete static/repaired paths. No search
// engine, persistent query state, callback ownership, new grant or actuation.
// The owner's guard rechecks cancellation/revisions/resources at boundaries;
// a template avoids allocating a type-erased function object for this call.
template<class Descriptions,class Guard>
PathPreparation preparePath(std::span<const SearchPathStep> path,const SearchReport& search,
    SearchState start,SearchState goal,Descriptions& space,MovementWorld& world,
    const MovementSequenceRequest& request,SourceRevision revision,const NavigationSettings& settings,
    WorkBudget& work,std::pmr::memory_resource& upstream,Guard&& guard){
    PathPreparation result;detail::QuotaResource scratch(settings.sequence.maximumScratchBytes,upstream);
    try{
        guard();const auto count=pathTransitions(path.size(),settings);
        require(search.status==SearchStatus::found&&search.revision==revision&&search.pathSize==path.size()
            &&std::isfinite(search.cost)&&search.cost>=0,NavigationIssue::path);
        require(path.front().state==start&&path.back().state==goal&&!path.front().action&&path.front().cost==0,NavigationIssue::path);
        std::pmr::vector<MovementPhase> phases(&scratch);phases.reserve(count);WorkContext context{work,scratch};
        auto initial=request.initial;
        // A selected actions: O(A) descriptions, O(A) scratch phases; borrowed
        // path/graph/source storage and callback/allocator/preparation costs
        // are separate. No geometry/edge cache or copied search workspace.
        for(std::size_t index=1;index<path.size();++index){
            require(path[index].action.has_value(),NavigationIssue::invalidInput);
            auto lookup=space.describe(*path[index].action,context);guard();sourceStatus(lookup.status);
            require(bool(lookup.transition),NavigationIssue::invalidInput);const auto& edge=*lookup.transition;
            require(edge.from==path[index-1].state&&edge.target==path[index].state
                &&edge.request.initial==initial&&edge.request.body.value==request.body.value,NavigationIssue::invalidInput);
            phases.push_back({edge.model,{},edge.request.duration,edge.request.terminal});initial=edge.request.terminal;
        }
        require(initial==request.terminal,NavigationIssue::invalidInput);
        require(!scratch.exhausted(),NavigationIssue::memoryLimit);require(!scratch.allocationFailed(),NavigationIssue::allocationFailure);
        auto limits=settings.sequence;
        // Phases coexist with preparation scratch. Subtract their LIVE bytes
        // from the same cap; retained sequence data uses the REAL upstream,
        // never this temporary quota's lifetime. No hidden scratch doubling.
        limits.maximumScratchBytes-=scratch.resident();
        auto prepared=MovementSequenceBuilder().phases(phases).checks(settings.checks).limits(limits)
            .prepare(request,world,nullptr,revision,work,upstream);
        result.statistics=prepared.statistics;
        result.peakScratchBytes=std::max(scratch.peak(),scratch.resident()+prepared.statistics.peakScratchBytes);
        guard();if(prepared.status!=MovementStatus::ready)throw Failure{{NavigationIssue::movement,SearchSourceStatus::ready,
            SearchCreationStatus::ready,prepared.status,prepared.refusal}};
        require(prepared.sequence&&prepared.sequence->cost()==search.cost&&prepared.sequence->phases().size()==count,NavigationIssue::path);
        detail::BinaryCost prefix(0);
        // O(A) charged indexed comparisons, O(1) extra scratch. Check EVERY
        // published prefix, not merely the final sum, against prepared actions.
        // Same exact additive objective, rounded once per public prefix.
        // Wide coefficients use this same scratch quota, no relaxed checks.
        for(std::size_t index=0;index<count;++index){
            require(work.consume(1),NavigationIssue::workLimit);
            const auto next=detail::BinaryCost::sum(prefix,prepared.sequence->phases()[index].candidate.program().cost,scratch);
            require(bool(next),NavigationIssue::path);prefix=*next;
            require(path[index+1].cost==prefix.rounded(),NavigationIssue::path);
        }
        guard();result.sequence=std::move(prepared.sequence);
    }catch(Failure failure){result.problem=failure.problem;}
    catch(const std::bad_alloc&){result.problem.issue=NavigationIssue::allocationFailure;}
    catch(...){result.problem.issue=NavigationIssue::callbackFailure;}
    result.peakScratchBytes=std::max(result.peakScratchBytes,scratch.peak());
    if(scratch.exhausted())result.problem={NavigationIssue::memoryLimit};
    else if(scratch.allocationFailed())result.problem={NavigationIssue::allocationFailure};
    if(result.problem.issue!=NavigationIssue::none)result.sequence.reset();return result;
}
} // namespace rgn::navigation_detail

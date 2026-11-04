// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation/journey.h"
#include <cstdio>
#include <set>
#include <stdexcept>
#include <string_view>

namespace {
using namespace rgn;using namespace rgn::studio;
void require(bool value,const char* text){if(!value)throw std::runtime_error(text);}
struct CountedMemory final:std::pmr::memory_resource {
    std::size_t live{};
    void* do_allocate(std::size_t bytes,std::size_t alignment)override{auto p=std::pmr::new_delete_resource()->allocate(bytes,alignment);live+=bytes;return p;}
    void do_deallocate(void* p,std::size_t bytes,std::size_t alignment)override{std::pmr::new_delete_resource()->deallocate(p,bytes,alignment);live-=bytes;}
    bool do_is_equal(const std::pmr::memory_resource& other)const noexcept override{return this==&other;}
};
PreviewScene scene(PreviewDefinition d=defaultPreview()){
    RecastGroundBuilder builder;return {std::move(d),builder,{1,1},*std::pmr::new_delete_resource()};
}
void ready(GroundJourney& journey){
    for(unsigned i=0;i<10000&&journey.phase()==JourneyPhase::planning;++i)journey.step();
    if(journey.phase()!=JourneyPhase::ready&&journey.phase()!=JourneyPhase::arrived){
        const auto r=journey.report();std::fprintf(stderr,"not ready: %.*s source=%d search=%d\n",int(r.problem.size()),r.problem.data(),int(r.source),int(r.search));}
    require(journey.phase()==JourneyPhase::ready||journey.phase()==JourneyPhase::arrived,"complete route ready");
}
void finish(GroundJourney& journey){
    for(unsigned i=0;i<10000;++i){const auto phase=journey.phase();
        if(phase==JourneyPhase::arrived||phase==JourneyPhase::stopped||phase==JourneyPhase::failed)return;journey.step();}
    throw std::runtime_error("development journey test iteration limit");
}
void journeys(){
    for(bool reordered:{false,true}){
        auto d=defaultPreview();d.origin={1000,0,-1000};if(reordered)std::reverse(d.platforms.begin(),d.platforms.end());
        auto geometry=scene(d);auto config=defaultJourneySettings();GroundJourney journey(geometry,config,{1},*std::pmr::new_delete_resource());
        require(journey.view().observation.state.position==d.spawn+d.origin,"exact initial host position");
        for(bool reverse:{false,true}){
            const auto before=journey.view().observation;require(journey.plan(reverse),"explicit plan accepted");ready(journey);
            require(journey.view().observation.state==before.state,"planning/preview does not snap or move body");
            std::set<std::size_t> kinds;for(const auto& s:journey.view().prediction)kinds.insert(s.model);
            require(kinds==std::set<std::size_t>{0,1,2},"shared search selected walk jump dash");
            finish(journey);const auto actual=journey.view().observation;
            if(journey.phase()!=JourneyPhase::arrived)std::fprintf(stderr,"execution failed: %.*s cause=%d movement=%d\n",int(journey.problem().size()),journey.problem().data(),int(journey.executionProblem().issue),int(journey.executionProblem().movement));
            require(journey.phase()==JourneyPhase::arrived&&!actual.owner,"arrival observed and control released");
            require((actual.state.position-((reverse?d.spawn:d.goal)+d.origin)).length()<=config.execution.positionTolerance,"exact configured destination");
            require(actual.time>before.time&&journey.physicalUsed()>0,"real physical time/work");
            std::printf("studio journey reordered=%d reverse=%d time=%.9g nav=%llu host=%llu segments=%zu\n",reordered,reverse,actual.time,
                static_cast<unsigned long long>(journey.navigationUsed()),static_cast<unsigned long long>(journey.physicalUsed()),journey.view().prediction.size());
        }
    }
}
void controls(){
    auto geometry=scene();GroundJourney journey(geometry,defaultJourneySettings(),{1},*std::pmr::new_delete_resource());
    IJourneyControl& commands=journey;require(commands.request(JourneyAction::planForward)&&!commands.request(JourneyAction::play),"single bounded intent slot");
    const auto original=commands.view().observation;journey.frame(0);ready(journey);
    require(commands.view().observation.state==original.state,"intent plan preserves physical state");
    require(commands.request(JourneyAction::step),"step intent");journey.frame(0);
    const auto stepped=commands.view().observation;require(stepped.time>original.time&&stepped.owner,"one physical step owns movement");
    require(!journey.plan(true)&&commands.view().observation.state==stepped.state,"no replan/reset of owned moving body");
    journey.pause();const auto work=journey.navigationUsed();journey.frame(10);
    require(commands.view().observation.time==stepped.time&&journey.navigationUsed()==work,"pause freezes development world and retains owner");
    require(commands.request(JourneyAction::interrupt),"interrupt intent");journey.frame(0);
    require(journey.phase()==JourneyPhase::stopping&&commands.view().observation.owner,"interrupt does not release immediately");
    finish(journey);require(journey.phase()==JourneyPhase::stopped&&!commands.view().observation.owner,"finite physical interruption");
    require(commands.view().observation.state.velocity==Vec3{},"actual stopped velocity");
}
void simulationClock(){
    auto geometry=scene();auto settings=defaultJourneySettings();settings.maximumStepsPerFrame=2;
    GroundJourney journey(geometry,settings,{1},*std::pmr::new_delete_resource());require(journey.plan(),"clock plan");ready(journey);
    journey.play();journey.frame(1);const auto first=journey.view().observation;
    require(first.time>0&&first.time<=2*settings.physicalStep&&journey.backlogSeconds()>.8,"frame work bounded without dropping backlog");
    journey.pause();journey.frame(20);require(journey.view().observation.time==first.time,"paused elapsed not integrated");
    journey.interrupt();finish(journey);require(!journey.view().observation.owner,"clock test safely stopped");
    settings.physicalStep=.07;settings.execution.maximumStep=.07;
    GroundJourney fractional(geometry,settings,{1},*std::pmr::new_delete_resource());require(fractional.plan(),"fractional clock plan");ready(fractional);fractional.play();
    for(unsigned i=0;i<10000&&fractional.phase()!=JourneyPhase::arrived&&fractional.phase()!=JourneyPhase::failed;++i){
        fractional.frame(.023);require(fractional.backlogSeconds()>=0&&std::isfinite(fractional.backlogSeconds()),"short final intervals retain nonnegative backlog");
    }
    require(fractional.phase()==JourneyPhase::arrived&&!fractional.view().observation.owner,"nondividing physical/render steps complete observed route");
}
void profiles(){
    auto geometry=scene();auto settings=defaultJourneySettings();settings.dash.maximumRange=4;
    CountedMemory sourceOnlyMemory,terminatedMemory;
    auto disabledSearch=settings;disabledSearch.searchLimits={0,0,0};
    GroundJourney sourceOnly(geometry,disabledSearch,{1},sourceOnlyMemory);sourceOnly.plan();finish(sourceOnly);
    require(sourceOnly.phase()==JourneyPhase::failed,"disabled search retains only source");
    GroundJourney restricted(geometry,settings,{1},terminatedMemory);require(restricted.plan(),"restricted source builds");
    finish(restricted);require(restricted.phase()==JourneyPhase::failed&&restricted.report().search==SearchStatus::noPath,"finite profile cannot bridge wide gap");
    require(restricted.view().observation.time==0&&!restricted.view().observation.owner,"no path has no effects");
    require(terminatedMemory.live==sourceOnlyMemory.live,"terminal search workspace released while shared source remains");
    settings=defaultJourneySettings();settings.physicalStep=0;bool refused=false;
    try{GroundJourney invalid(geometry,settings,{1},*std::pmr::new_delete_resource());}catch(const std::invalid_argument&){refused=true;}require(refused,"invalid step configuration refused");
}
void resources(){
    auto geometry=scene();auto settings=defaultJourneySettings();settings.navigationWork=0;
    GroundJourney empty(geometry,settings,{1},*std::pmr::new_delete_resource());require(!empty.plan()&&empty.navigationUsed()==0&&!empty.view().observation.owner,"no automatic grant growth");
    settings=defaultJourneySettings();settings.sourceLimits.maximumStates=1;GroundJourney anchorLimit(geometry,settings,{1},*std::pmr::new_delete_resource());
    require(!anchorLimit.plan()&&anchorLimit.report().source==SearchSourceStatus::stateLimit,"exact anchors quota refuses whole source");
    settings=defaultJourneySettings();settings.maximumPreviewBytes=0;GroundJourney display(geometry,settings,{1},*std::pmr::new_delete_resource());
    require(display.plan(),"display cap plan");finish(display);require(display.phase()==JourneyPhase::failed&&display.view().observation.time==0,"prediction cap has no physical effects");
    settings=defaultJourneySettings();GroundJourney baseline(geometry,settings,{1},*std::pmr::new_delete_resource());require(baseline.plan(),"baseline plan");ready(baseline);
    settings.navigationWork=baseline.navigationUsed()+500;
    GroundJourney bounded(geometry,settings,{1},*std::pmr::new_delete_resource());require(bounded.plan(),"bounded plan");ready(bounded);finish(bounded);
    require(bounded.phase()==JourneyPhase::stopped&&!bounded.view().observation.owner&&bounded.view().observation.time>0,"exhausted navigation still completes physical stop");
    require(bounded.executionProblem().movement==MovementStatus::workLimit&&bounded.navigationUsed()<=settings.navigationWork,"stop retains budget cause and does not refund");
}
}
int main(int argc,char** argv){try{
    require(argc==2,"studio journey category");const std::string_view category=argv[1];
    if(category=="journeys")journeys();else if(category=="controls")controls();else if(category=="clock")simulationClock();else if(category=="profiles")profiles();else if(category=="resources")resources();else throw std::runtime_error("unknown journey category");
    std::printf("studio journey %s: passed\n",argv[1]);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"studio journey: %s\n",e.what());return 1;}}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/navigation.h>
#include <rgn/movement/movement_builder.h>
#include <rgn/planning/incremental_search.h>
#include "../src/navigation/path_preparation.h"
#include "support/ground_scene.h"
#include "support/volume_scene.h"
#include <charconv>
#include <cstdio>
#include <string_view>

namespace {
using namespace rgn;using namespace rgn::studio::simulation;
namespace demo=rgn::studio::simulation::demonstration;
constexpr std::uint64_t credits=100000000;
constexpr NavigationOverridePolicy allow{true,true,true,true,true,true};
void require(bool value,const char* text){if(!value)throw std::runtime_error(text);}
NavigationSettings settings(){return {std::string(searchAlgorithms::aStar),{10000,20000,4<<20},{1<<20,1e-7,1e-7},
    {256,4<<20,1<<20},{1e-6,1e-6,1e-6,.125,1<<16},1<<20};}
NavigationConfiguration resolved(const NavigationSettings& value){auto built=NavigationConfigurationBuilder().common(value,{40,1}).requestPolicy(allow).resolve({41,1},256);
    require(built.configuration.has_value(),"configuration resolved");return std::move(*built.configuration);}
void configuration(){
    auto common=settings();NavigationOverrides profile,request;profile.search=SearchLimits{12,24,4096};profile.execution=MovementExecutionSettings{.1,.2,.3,.25,8192};
    request.search=SearchLimits{4,8,2048};request.maximumPathBytes=0;
    auto builder=NavigationConfigurationBuilder().common(common,{1,1}).profile(profile,{2,1}).request(request,{3,1}).requestPolicy(allow);
    auto result=builder.resolve({4,1},256);require(result.status==ConfigurationStatus::ready&&result.configuration,"all layers resolve");
    const auto& c=*result.configuration;require(c.values().search.maximumStates==4&&c.values().maximumPathBytes==0,"order and explicit zero");
    require(c.origins().search==ConfigurationOrigin::request&&c.origins().execution==ConfigurationOrigin::profile&&c.origins().checks==ConfigurationOrigin::common,"section provenance");
    require(c.provenance().common==SourceRevision{1,1}&&c.provenance().profile==SourceRevision{2,1}&&c.provenance().request==SourceRevision{3,1},"all source revisions");
    common.strategy="changed";profile.execution->maximumStep=9;request.search=SearchLimits{99,99,99};
    require(c.values().strategy==searchAlgorithms::aStar&&c.values().execution.maximumStep==.25&&c.values().search.maximumStates==4,"owned frozen values");
    require(NavigationConfigurationBuilder().resolve({0,0},256).status==ConfigurationStatus::invalidSettings,"required common/policy");
    common=settings();NavigationOverrides equal;equal.maximumPathBytes=common.maximumPathBytes;
    require(NavigationConfigurationBuilder().common(common,{1,1}).request(equal,{2,1}).requestPolicy({}).resolve({3,1},256).status==ConfigurationStatus::forbiddenOverride,"forbidden even equal");
    require(NavigationConfigurationBuilder().common(common,{1,1}).requestPolicy(allow).resolve({2,1},0).status==ConfigurationStatus::keyLimit,"explicit key bound");
    common.execution.maximumStep=0;
    require(builder.resolve({4,2},256).status==ConfigurationStatus::invalidSettings,"invalid common not masked by valid later layer");
}
struct Line final:MovementSource {
    SourceRevision version{10,1};std::array<MovementState,3> states{{{{0,0,0},{},{},0},{{2,0,0},{},{},0},{{4,0,0},{},{},0}}};
    std::shared_ptr<const MovementModel> model=MovementBuilder(demo::dashing({20,40,20,10},{1,0,0})).build({11,1}).model;
    std::function<void(WorkContext&)> callback,stateCallback;
    SourceRevision revision()const noexcept override{return version;}
    MovementNodeResult state(SearchState id,WorkContext& c)override{
        if(stateCallback)stateCallback(c);
        if(!c.work.consume(1))return {SearchSourceStatus::workLimit,{}};
        return id.value<states.size()?MovementNodeResult{SearchSourceStatus::ready,states[id.value]}:MovementNodeResult{SearchSourceStatus::invalid,{}};
    }
    MovementLookup describe(SearchAction id,WorkContext& c)override{
        if(!c.work.consume(1))return {SearchSourceStatus::workLimit,{}};
        if(id.value>=2)return {SearchSourceStatus::invalid,{}};
        return {SearchSourceStatus::ready,MovementTransition{{id.value},{id.value+1},id,model,{states[id.value],states[id.value+1],{1},2}}};
    }
    SearchSourceStatus expand(SearchState id,MovementTransitionSink& sink,WorkContext& c)override{
        if(callback)callback(c);if(id.value>=2)return SearchSourceStatus::ready;auto edge=describe({id.value},c);
        if(edge.status!=SearchSourceStatus::ready)return edge.status;
        return sink.offer(*edge.transition)?SearchSourceStatus::ready:SearchSourceStatus::invalid;
    }
};
struct Fixture {
    rgn_tests::TrackingResource memory;rgn_tests::BoxWorld world;Line line;SearchRegistry registry;
    NavigationConfiguration config=resolved(settings());
    NavigationBuilder builder(){return NavigationBuilder().body({1},world).configuration(config).search(registry).source(line,{0},{2});}
    NavigationBuild build(WorkBudget& work){return builder().build(line.states.front(),line.states.back(),{12,1},work,memory);}
};
struct Corrupt final:SearchQuery {
    std::unique_ptr<SearchQuery> inner;unsigned mode;
    Corrupt(std::unique_ptr<SearchQuery> inner,unsigned mode):inner(std::move(inner)),mode(mode){}
    SearchReport changed(SearchReport report)const{if(mode==0)++report.revision.revision;if(mode==2)report.cost+=1;return report;}
    SearchReport advance(std::uint64_t n)override{return changed(inner->advance(n));}
    SearchReport report()const noexcept override{return changed(inner->report());}
    void cancel()noexcept override{inner->cancel();}
    SearchCopyStatus copyPath(std::span<SearchPathStep> output)noexcept override{
        const auto copied=inner->copyPath(output);if(copied==SearchCopyStatus::copied){
            if(mode==1)output.front().state={99};if(mode==3&&output.size()>2)output[1].cost+=1;}
        return copied;
    }
};
void ready(NavigationPlan& plan){for(unsigned i=0;i<10000&&plan.report().phase==NavigationPhase::planning;++i)plan.advance(64);
    if(plan.report().phase!=NavigationPhase::ready)std::fprintf(stderr,"navigation failed issue=%d source=%d search=%d movement=%d refusal=%d\n",int(plan.report().problem.issue),int(plan.report().problem.source),int(plan.report().search.status),int(plan.report().problem.movement),int(plan.report().problem.refusal));
    require(plan.report().phase==NavigationPhase::ready,"whole path prepared");}
void selection(){
    for(bool sourceFirst:{false,true})for(bool populated:{false,true}){
        Fixture invalid;WorkBudget budget(credits);unsigned calls{};
        invalid.line.stateCallback=[&](auto&){++calls;};
        const std::array<double,1> durations{2};
        const auto other=MovementBuilder(demo::dashing({20,40,20,10},{9,0,0})).build({88,1}).model;
        const std::array<MovementChoice,1> supplied{{{other,20,durations}}};
        const auto choices=populated?std::span<const MovementChoice>(supplied):std::span<const MovementChoice>{};
        NavigationBuilder mixed;mixed.body({1},invalid.world).configuration(invalid.config).search(invalid.registry);
        if(sourceFirst)mixed.source(invalid.line,{0},{2}).movements(choices);
        else mixed.movements(choices).source(invalid.line,{0},{2});
        const auto built=mixed.build(invalid.line.states.front(),invalid.line.states.back(),{89,1},budget,invalid.memory);
        require(!built.plan&&built.problem.issue==NavigationIssue::invalidSettings,"advanced source cannot silently ignore explicit empty/foreign movement choices");
        require(calls==0&&budget.used()==0&&invalid.memory.allocations==0,"ambiguous inputs rejected before source callbacks, credits or payload allocations");
    }
    Fixture f;WorkBudget work(credits);auto values=settings();values.strategy="host.missing";f.config=resolved(values);
    auto unknown=f.build(work);require(!unknown.plan&&unknown.problem.issue==NavigationIssue::strategy&&unknown.problem.strategy==SearchCreationStatus::unknownStrategy,"no strategy fallback");
    values.strategy="host.empty";f.config=resolved(values);require(f.registry.add("host.empty",[](auto&,auto,auto&,auto,auto&)->std::unique_ptr<SearchQuery>{return {};}),"custom factory");
    require(f.build(work).problem.strategy==SearchCreationStatus::invalidFactory,"invalid extension not success");
    f.config=resolved(settings());auto built=f.build(work);require(bool(built.plan),"common source composition");ready(*built.plan);
    auto sequence=built.plan->takeSequence();require(sequence&&sequence->phases().size()==2&&sequence->cost()==4,"real registry search and prepared transitions");
    require(sequence->phases()[0].candidate.request().terminal==sequence->phases()[1].candidate.request().initial,"full canonical junction");
    require(!built.plan->takeSequence()&&!built.plan->execution({20,1}),"one owned output transfer");built.plan.reset();
    require(sequence->phases()[0].model==f.line.model,"result survives plan, shared profile model retained");
    values=settings();values.strategy=searchAlgorithms::dijkstra;f.config=resolved(values);
    auto dijkstra=f.build(work);require(bool(dijkstra.plan),"resolved Dijkstra selection reaches registry");ready(*dijkstra.plan);
    auto selected=dijkstra.plan->takeSequence();require(selected&&selected->cost()==sequence->cost()&&selected->phases().size()==2,"Dijkstra prepares the same valid source cost without fallback");
    for(unsigned mode=0;mode<4;++mode){Fixture invalid;auto values=settings();values.strategy="host.corrupt";invalid.config=resolved(values);
        require(invalid.registry.add("host.corrupt",[&invalid,mode](auto& source,auto start,auto& work,auto limits,auto& memory)->std::unique_ptr<SearchQuery>{
            auto native=invalid.registry.create(searchAlgorithms::aStar,source,start,work,limits,memory);return std::make_unique<Corrupt>(std::move(native.query),mode);}),"extension fixture registration");
        WorkBudget budget(credits);auto built=invalid.build(budget);require(bool(built.plan),"factory constructed");
        for(unsigned i=0;i<100&&built.plan->report().phase==NavigationPhase::planning;++i)built.plan->advance(64);
        require(built.plan->report().phase==NavigationPhase::failed&&!built.plan->takeSequence(),"wrong revision/root/final or intermediate cost never becomes an executable result");}
}
// Test-only three-state topology. Stable IDs/actions are defined explicitly;
// incoming enumeration reuses ORIGINAL physical proposals, never reversed
// movement. This fixture is not a production Ground/Volume revision adapter.
struct PhysicalLineGraph final:RevisableSearchGraph {
    SourceRevision version;mutable Line source;mutable rgn_tests::BoxWorld world;
    mutable std::optional<MovementSearchSpace> space;
    PhysicalLineGraph(std::uint64_t epoch,const Line& base,bool blocked):version{80,epoch},source(base){
        source.version={10,epoch};world.version={7,epoch};
        if(blocked)world.obstacles.push_back(*Aabb::fromCorners({.8,-1,-1},{1.2,1,1}));
        space.emplace(source,world,SearchState{2},settings().checks,SourceRevision{81,epoch});
    }
    SourceRevision revision()const noexcept override{return version;}
    SearchPresence presence(SearchState state,WorkContext& context)const override{
        if(state.value>=source.states.size())return {SearchSourceStatus::ready,false};
        const auto result=source.state(state,context);return {result.status,bool(result.state)};
    }
    SearchBound estimate(SearchState,SearchState,WorkContext&)const override{return {SearchSourceStatus::ready,0};}
    SearchSourceStatus arcs(SearchState state,SearchAdjacency direction,SearchArcSink& sink,WorkContext& context)const override{
        if(direction==SearchAdjacency::incoming&&state.value==0)return SearchSourceStatus::ready;
        const auto from=direction==SearchAdjacency::outgoing?state:SearchState{state.value-1};
        struct Forward final:SearchTransitionSink {
            SearchState from;SearchArcSink& sink;
            Forward(SearchState f,SearchArcSink& s):from(f),sink(s){}
            bool offer(const SearchTransition& edge)override{return sink.offer({from,edge.target,edge.action,edge.cost,edge.priority});}
        } forward{from,sink};
        return space->expand(from,forward,context);
    }
    SearchSourceStatus exhaustionStatus()const noexcept override{return space->exhaustionStatus();}
};
void repairedPreparation(){
    rgn_tests::TrackingResource memory;Line base;IncrementalSearchRegistry registry;
    auto graph=std::make_shared<PhysicalLineGraph>(1,base,false);auto work=std::make_unique<WorkBudget>(credits);
    auto made=registry.create(searchAlgorithms::lpaStar,graph,{{0},{2},{81,1}},{64,64,1<<20,1<<20,3},*work,memory);
    require(bool(made.session),"physical fixture LPA* session");
    const auto finish=[&]{for(unsigned i=0;i<1000;++i){const auto report=made.session->advance(1);
        if(report.search.status!=SearchStatus::inProgress)return report;}throw std::runtime_error("physical repair did not finish");};
    const auto prepare=[&](const auto& view,const SearchReport& search){
        std::vector<SearchPathStep> path(search.pathSize);require(made.session->copyPath(path)==SearchCopyStatus::copied,"repaired whole path copied");
        return navigation_detail::preparePath(path,search,{0},{2},*view->space,view->world,
            MovementSequenceRequest{base.states.front(),base.states.back(),{1}},search.revision,settings(),*work,memory,[&]{
                navigation_detail::require(!work->exhausted(),NavigationIssue::workLimit);
                navigation_detail::require(view->revision()==made.session->report().graph,NavigationIssue::stale);
            });
    };
    const auto initial=finish();require(initial.search.status==SearchStatus::found,"initial physically valid graph");
    auto prepared=prepare(graph,initial.search);require(prepared.sequence&&prepared.sequence->phases().size()==2
        &&prepared.sequence->cost()==4,"same physical assembler prepares LPA* actions");
    const auto update=[&](bool blocked){auto next=std::make_shared<PhysicalLineGraph>(graph->version.revision+1,base,blocked);
        WorkBudget producer(1000);const std::array<SearchState,3> dirty{{{0},{1},{2}}};
        auto batch=SearchChangeSetBuilder().states(dirty).build(graph->version,next->version,{3,4096},producer,memory);
        auto nextWork=std::make_unique<WorkBudget>(credits);require(batch.changes&&made.session->update(next,*batch.changes,
            {{0},{2},{81,next->version.revision}},*nextWork).accepted(),"explicit complete physical fixture update");
        work=std::move(nextWork);graph=next;return finish();};
    require(update(true).search.status==SearchStatus::noPath,"collision removes a forward physical edge, including incoming view");
    const auto rejectedWorld=graph; // Borrowed world outlives its authority.
    WorkBudget authority(credits);MovementExecution obsolete(std::move(prepared.sequence),rejectedWorld->world,nullptr,
        settings().execution,settings().checks,{82,1},authority,memory);
    const auto refused=obsolete.propose({{1},graph->world.revision(),1,0,base.states.front(),{}},.125);
    require(!refused.command&&refused.update.report.problem.movement==MovementStatus::stale,"old prepared route cannot be admitted in revised world");
    const auto repaired=update(false);require(repaired.search.status==SearchStatus::found&&repaired.episode==3,"same session repairs reconnected physical edge");
    auto current=prepare(graph,repaired.search);require(current.sequence&&current.sequence->sourceRevision()==graph->world.revision(),"repaired result physically revalidated in new world");
    MovementExecution executable(std::move(current.sequence),graph->world,nullptr,settings().execution,settings().checks,{82,2},authority,memory);
    const auto admitted=executable.propose({{1},graph->world.revision(),1,0,base.states.front(),{}},.125);
    require(admitted.command&&admitted.command->kind()==MovementCommandKind::begin,"existing authority admits revalidated repaired proposal");
    // Proposal only: no host application or physical stop is inferred here.
}
struct Counts{std::uint64_t navigation,physics,steps;};
Counts apply(NavigationPlan& plan,ForceHost& host,WorkBudget& work,std::pmr::memory_resource& memory,
    std::optional<double> stopAt={},std::function<void()> edit={},bool maintain=false){
    ready(plan);auto execution=plan.execution({99,1});require(bool(execution),"same execution authority from builder");
    WorkBudget physics(credits);WorkContext context{physics,memory};
    const auto expected=stopAt?ExecutionPhase::interrupted:ExecutionPhase::completed;bool requested=false;
    for(unsigned tick=0;tick<10000&&execution->report().phase!=expected;++tick){
        if(execution->pending()){
            if(host.stopping())host.safetyTick(.125,context);
            const auto& pending=*execution->pending();execution->acknowledge(host.reconcile(pending.execution(),pending.sequence(),context));continue;
        }
        if(stopAt&&!requested&&host.snapshot().time>=*stopAt){
            if(edit){edit();const auto stale=execution->propose(host.observe({1},context),.125);
                require(!stale.command&&stale.update.report.problem.movement==MovementStatus::stale,"Volume edit requests physical interruption");}
            else execution->requestInterruption();requested=true;
        }
        auto p=execution->propose(host.observe({1},context),.125);require(bool(p.command),"builder execution command");
        auto receipt=host.submit(*p.command,context);require(receipt.status==ExecutionReceiptStatus::applied||
            (p.command->kind()==MovementCommandKind::interrupt&&receipt.status==ExecutionReceiptStatus::unknown),"builder forces applied or physical stop pending");execution->acknowledge(receipt);
    }
    require(execution->report().phase==expected&&!host.snapshot().owner,"builder observed arrival/interruption");
    if(stopAt)require(requested&&host.snapshot().state.velocity==Vec3{},"requested stop actually occurred");
    if(maintain){const auto actual=host.snapshot();for(unsigned step=0;step<8;++step)host.idleTick(.125,context);
        require(host.snapshot().state==actual.state&&host.snapshot().time>actual.time,"actual Volume arrival/stop remains stable under the SAME physical grant");}
    return {work.used(),physics.used(),host.physicsSteps};
}
Counts groundUsing(std::string_view strategy){
    rgn_tests::GroundScene scene;WorkBudget work(credits);auto values=settings();values.strategy=strategy;auto config=resolved(values);SearchRegistry registry;
    MovementState initial{{1,0,0},{},MovementSupport{1},0},terminal{{7,0,0},{},MovementSupport{2},0};
    auto built=NavigationBuilder().body({1},scene.host).configuration(config).search(registry).movements(scene.choices)
        .ground(*scene.mesh,scene.host,{.75,1},{1000,1<<22}).build(initial,terminal,{50,1},work,scene.memory);
    require(bool(built.plan),"Ground provider composed");ForceHost host(scene.host,scene.host,{1},initial,{2,1000,20,20,1e-7,1e-7,1e-7,1<<16,ForceConstraint::support,1e-7});
    auto count=apply(*built.plan,host,work,scene.memory);require((host.snapshot().state.position-terminal.position).length()<=1e-6,"Ground terminal from forces");return count;
}
Counts ground(){return groundUsing(searchAlgorithms::aStar);}
struct NoContacts final:GroundContacts {double plane()const noexcept override{return -100;}
    std::optional<MovementSupport> contact(Vec3,Vec3)const override{return {};}
    bool covers(const Aabb&)const override{return false;}};
Counts volumeCase(std::optional<double> stopAt,bool edited,std::string_view strategy=searchAlgorithms::aStar){
    rgn_tests::TrackingResource memory;rgn_tests::BoxVolumeGeometry geometry;geometry.solids={rgn_tests::box({7,0,0},{9,12,12})};
    WorkBudget work(credits);SparseVolumeBuilder provider;auto built=provider.build(geometry,{rgn_tests::box({0,0,0},{16,16,16}),{}, {60,1}},VolumeSettings(3),{1<<20,1<<22,1<<20},work,memory);
    require(bool(built.volume),"Volume provider");rgn_tests::BoxWorld world;world.field={0,-10,0};world.half={.2,.2,.2};world.obstacles=geometry.solids;
    auto model=MovementBuilder(demo::flying({100,100,100,10},{1,0,0},100)).build({61,1}).model;
    const std::array<double,1> times{2};const std::array<MovementChoice,1> choices{{{model,100,times}}};const std::array<VolumeMovementVariant,1> variants{{{{},0}}};
    auto values=settings();values.strategy=strategy;auto config=resolved(values);SearchRegistry registry;MovementState initial{{2,4,4},{},{},0},terminal{{14,4,4},{},{},0};
    auto planned=NavigationBuilder().body({1},world).configuration(config).search(registry).movements(choices)
        .volume(*built.volume,variants,{1<<20,1<<20,1024}).build(initial,terminal,{62,1},work,memory);
    require(bool(planned.plan),"Volume movement provider composed");NoContacts contacts;ForceHost host(world,contacts,{1},initial,{2,1000,20,20,1e-7,1e-7,1e-7,1<<16,ForceConstraint::freeSpace,1e-7});
    std::function<void()> edit;if(edited)edit=[&world]{world.obstacles.push_back(*Aabb::fromCorners({100,100,100},{101,101,101}));++world.version.revision;};
    auto count=apply(*planned.plan,host,work,memory,stopAt,edit,true);
    if(!stopAt)require((host.snapshot().state.position-terminal.position).length()<=1e-6,"Volume physical detour, no point teleport");
    else require((host.snapshot().state.position-terminal.position).length()>1,"interruption does not claim the destination");
    return count;
}
Counts volume(){return volumeCase({},false);}
void journeys(){for(const auto strategy:{searchAlgorithms::aStar,searchAlgorithms::dijkstra}){const auto a=groundUsing(strategy),b=volumeCase({},false,strategy);
    std::printf("navigation %.*s ground work=%llu physics=%llu steps=%llu; volume work=%llu physics=%llu steps=%llu\n",static_cast<int>(strategy.size()),strategy.data(),
    static_cast<unsigned long long>(a.navigation),static_cast<unsigned long long>(a.physics),static_cast<unsigned long long>(a.steps),
    static_cast<unsigned long long>(b.navigation),static_cast<unsigned long long>(b.physics),static_cast<unsigned long long>(b.steps));}
    for(double time:{.25,4.25,10.25})volumeCase(time,time==4.25);}
void validity(){
    {Fixture f;WorkBudget work(credits);auto built=f.build(work);++f.world.version.revision;built.plan->advance(1);
        require(built.plan->report().problem.issue==NavigationIssue::stale&&!built.plan->takeSequence(),"world invalidation never publishes");}
    {Fixture f;WorkBudget work(credits);auto built=f.build(work);++f.line.version.revision;built.plan->advance(1);require(built.plan->report().problem.issue==NavigationIssue::stale,"source invalidation");}
    {Fixture f;WorkBudget work(credits);auto built=f.build(work);const auto before=work.used();built.plan->cancel();
        require(built.plan->advance(1).phase==NavigationPhase::cancelled&&work.used()==before&&!built.plan->execution({1,1}),"cancel never actuates or renews work");}
    {Fixture f;WorkBudget work(credits);auto built=f.build(work);f.line.callback=[&](auto&){built.plan->advance(1);};built.plan->advance(64);
        require(built.plan->report().problem.issue==NavigationIssue::invalidInput&&!built.plan->takeSequence(),"ignored reentrance latched without deleting a live callback");}
    {Fixture f;WorkBudget work(credits);auto changed=f.line.states.back();changed.velocity.x=1;
        require(f.builder().build(f.line.states.front(),changed,{12,1},work,f.memory).problem.issue==NavigationIssue::invalidInput,"exact complete source anchors");}
}
struct Measure {std::uint64_t work;std::size_t allocations,path,assembly,retained,control;};
Measure measured(){Fixture f;WorkBudget work(credits);auto built=f.build(work);ready(*built.plan);const auto r=built.plan->report();
    require(r.peakPathBytes<=f.config.values().maximumPathBytes&&r.peakAssemblyBytes<=f.config.values().sequence.maximumScratchBytes
        &&r.sequence.residentBytes<=f.config.values().sequence.maximumRetainedBytes,"all component memory caps observable and respected");
    require(f.memory.live==r.sequence.residentBytes,"planning workspace and source borrowers retired before ready");
    return {work.used(),f.memory.allocations,r.peakPathBytes,r.peakAssemblyBytes,r.sequence.residentBytes,r.controlBytes};}
void resources(){
    const auto needed=measured();
    {Fixture f;WorkBudget work(needed.work);auto built=f.build(work);ready(*built.plan);require(work.used()==needed.work,"exact cumulative composition grant");}
    {Fixture f;WorkBudget work(needed.work-1);auto built=f.build(work);require(bool(built.plan),"one-less builds before exhaustion");
        for(unsigned i=0;i<100&&built.plan->report().phase==NavigationPhase::planning;++i)built.plan->advance(64);
        require(built.plan->report().phase==NavigationPhase::failed&&!built.plan->takeSequence(),"no partial sequence when one credit short");}
    for(unsigned cap=0;cap<3;++cap){Fixture f;auto values=settings();if(cap==0)values.maximumPathBytes=0;if(cap==1)values.sequence.maximumScratchBytes=0;if(cap==2)values.sequence.maximumRetainedBytes=0;
        f.config=resolved(values);WorkBudget work(credits);auto built=f.build(work);require(bool(built.plan),"source state access needs no scratch");
        for(unsigned i=0;i<100&&built.plan->report().phase==NavigationPhase::planning;++i)built.plan->advance(64);
        require(built.plan->report().phase==NavigationPhase::failed&&!built.plan->takeSequence(),"path/assembly/result caps do not silently grow");built.plan.reset();require(f.memory.live==0,"failed attempt releases workspace");}
    for(std::size_t index=0;index<needed.allocations;++index){Fixture f;f.memory.successfulLimit=index;WorkBudget work(credits);auto built=f.build(work);
        if(built.plan){for(unsigned i=0;i<100&&built.plan->report().phase==NavigationPhase::planning;++i)built.plan->advance(64);
            require(built.plan->report().phase==NavigationPhase::failed&&!built.plan->takeSequence(),"allocation failure never retries");}
        built.plan.reset();require(f.memory.live==0,"every allocator failure releases borrowers and owners");}
    {Fixture f;WorkBudget work(credits);f.line.stateCallback=[](auto& context){try{std::pmr::vector<int> temporary(&context.memory);temporary.resize(2<<20);}catch(const std::bad_alloc&) {}};
        auto built=f.build(work);require(!built.plan&&built.problem.issue==NavigationIssue::memoryLimit&&f.memory.live==0,"source cannot hide exhausted temporary memory during admission");}
    std::printf("navigation composed work=%llu allocations=%zu configuration_bytes=%zu path=%zu assembly=%zu retained=%zu control=%zu\n",
        static_cast<unsigned long long>(needed.work),needed.allocations,sizeof(NavigationConfiguration),needed.path,needed.assembly,needed.retained,needed.control);
}
void profile(unsigned count){require(count>0,"positive independent trials");std::uint64_t nav{},physics{},steps{};
    for(unsigned i=0;i<count;++i)for(auto run:{ground,volume}){const auto c=run();nav+=c.navigation;physics+=c.physics;steps+=c.steps;}
    std::printf("navigation profile pairs=%u navigation=%llu physics=%llu steps=%llu\n",count,static_cast<unsigned long long>(nav),static_cast<unsigned long long>(physics),static_cast<unsigned long long>(steps));}
}
int main(int argc,char** argv){try{require(argc>=2,"navigation category");const std::string_view category=argv[1];
    if(category=="profile"){require(argc==3,"profile repetitions");unsigned count{};const std::string_view text=argv[2];const auto parsed=std::from_chars(text.data(),text.data()+text.size(),count);
        require(parsed.ec==std::errc{}&&parsed.ptr==text.data()+text.size(),"profile count syntax");profile(count);return 0;}
    require(argc==2,"one category");if(category=="configuration")configuration();else if(category=="selection")selection();else if(category=="journeys")journeys();else if(category=="validity")validity();else if(category=="resources")resources();else if(category=="repaired-preparation")repairedPreparation();else throw std::runtime_error("unknown category");
    std::printf("navigation %s: passed\n",argv[1]);return 0;
}catch(const std::exception& error){std::fprintf(stderr,"navigation: %s\n",error.what());return 1;}}

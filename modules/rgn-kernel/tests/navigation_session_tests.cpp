// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/navigation.h>
#include <rgn/movement/movement_builder.h>
#include "support/box_world.h"
#include "support/volume_scene.h"
#include "support/tracking_resource.h"
#include "simulation/force_host.h"
#include <array>
#include <charconv>
#include <cstdio>
#include <vector>

namespace {
using namespace rgn;using namespace rgn::studio::simulation;
constexpr std::uint64_t credits=100000000;
void require(bool condition,const char* message){if(!condition)throw std::runtime_error(message);}
struct Sampler final:GroundStateSampler {
    std::function<void()> callback;
    SourceRevision version{10,1};SourceRevision revision()const noexcept override{return version;}
    SearchSourceStatus sample(const GroundMesh& mesh,std::uint32_t,Vec3 local,GroundStateSink& sink,WorkContext&)override{
        if(callback)callback();
        const auto p=mesh.frame().toWorld(local);if(!p)return SearchSourceStatus::numericRange;
        // This host's body reference/contact plane is y=0, independent of the
        // Recast rasterized surface offset. Same mapping as the real test host.
        return sink.offer({{p->x,0,p->z},{},MovementSupport{1},0})?SearchSourceStatus::ready:SearchSourceStatus::invalid;
    }
};
struct Contacts final:GroundContacts {
    bool flight;explicit Contacts(bool value):flight(value){}
    double plane()const noexcept override{return flight?-100:0;}
    std::optional<MovementSupport> contact(Vec3,Vec3)const override{return flight?std::nullopt:std::optional{MovementSupport{1}};}
    bool covers(const Aabb&)const override{return !flight;}
};
struct RetiringWorld final:MovementWorld {
    std::shared_ptr<MovementWorld> world;std::function<void()> onDestroy;
    explicit RetiringWorld(std::shared_ptr<MovementWorld> value):world(std::move(value)){}
    ~RetiringWorld(){if(onDestroy)onDestroy();}
    SourceRevision revision()const noexcept override{return world->revision();}
    Vec3 gravity()const noexcept override{return world->gravity();}
    MovementBodyCheck validate(const MovementCandidate& c,MovementTrajectory& t,WorkContext& w)override{return world->validate(c,t,w);}
};
NavigationSettings settings(){return {std::string(searchAlgorithms::lpaStar),{128,128,1<<23},{1<<20,1e-7,1e-7},
    {128,1<<22,1<<20},{1e-6,1e-6,1e-6,.125,1<<16},1<<20,NavigationIncrementalResources{1<<20,128}};}
NavigationConfiguration resolve(const NavigationSettings& values){
    auto result=NavigationConfigurationBuilder().common(values,{60,1}).requestPolicy({}).resolve({61,1},256);
    require(bool(result.configuration),"fixture navigation configuration");return std::move(*result.configuration);
}
struct Fixture {
    std::shared_ptr<rgn_tests::TrackingResource> storage=std::make_shared<rgn_tests::TrackingResource>();
    rgn_tests::TrackingResource& memory=*storage;
    bool flight,detour;std::shared_ptr<Sampler> sampler=std::make_shared<Sampler>();
    std::shared_ptr<GroundMesh> mesh;std::shared_ptr<Volume> volume;
    std::shared_ptr<rgn_tests::BoxWorld> current,snapshot;
    NavigationConfiguration config=resolve(settings());IncrementalSearchRegistry registry;
    MovementState initial,terminal;
    std::array<double,2> durations{2,3};std::array<MovementChoice,1> choices;
    std::array<VolumeMovementVariant,1> variants{{{{},0}}};std::vector<SearchState> changed;
    explicit Fixture(bool flying=true,bool around=false):flight(flying),detour(around),initial{{1,flight?2.:0.,1},{},flight?std::nullopt:std::optional{MovementSupport{1}},0},
        terminal{{7,flight?2.:0.,1},{},initial.support,0}{
        auto made=MovementBuilder().kinematics({100,100,100,10},flight?MovementMetric::spatial:MovementMetric::gravityPlane)
            .objective({1,0,0}).contacts(flight?MovementContact::endpointSupport:MovementContact::continuousSupport,
                flight?EndpointSupport::forbidden:EndpointSupport::required).velocityTransfer({}).controlAcceleration(100).build({20,1});
        require(bool(made.model),"host declarative movement");choices[0]={made.model,100,durations};
        WorkBudget build(credits);
        if(flight){rgn_tests::BoxVolumeGeometry geometry;if(detour)geometry.solids.push_back(obstacle());
            auto result=SparseVolumeBuilder().build(geometry,{rgn_tests::box({0,0,0},{8,8,8}),{}, {31,1}},VolumeSettings(2),{1<<20,1<<22,1024},build,memory);
            require(bool(result.volume),"native Volume fixture");volume=std::move(result.volume);changed={{0},{1}};
            struct Collect final:VolumeCellSink {std::vector<SearchState>& ids;explicit Collect(std::vector<SearchState>& ids):ids(ids){}
                bool offer(const VolumeCell& c)override{if(c.region==VolumeRegion::free)ids.push_back({2+std::uint64_t(c.id.value)});return true;}} sink(changed);
            WorkContext context{build,memory};require(volume->visit(volume->bounds(),sink,1<<20,context).status==VolumeStatus::ready,"complete native Volume identity batch");
        }else{
            const std::array<Triangle,2> floor{{{{0,0,0},{0,0,8},{8,0,8}},{{0,0,0},{8,0,8},{8,0,0}}}};
            auto result=RecastGroundBuilder().build({floor,{{},GroundUpAxis::positiveY},rgn_tests::box({-1,-1,-1},{9,3,9}),{21,1}},
                {.5,.25,1,.2,.5,45,1.3F,12,0,0,6,.0001},{1<<22,1<<20,1024},build,memory);
            require(bool(result.mesh),"native Ground fixture");mesh=std::move(result.mesh);
            // Conservative complete superset under the native source's public
            // maximumStates=128. IDs beyond its directory are explicitly absent.
            for(std::uint64_t i=0;i<128;++i)changed.push_back({i});
        }
        current=world(1,false);snapshot=world(1,false);
    }
    std::shared_ptr<rgn_tests::BoxWorld> world(std::uint64_t epoch,bool blocked)const{
        auto value=std::make_shared<rgn_tests::BoxWorld>();value->version={7,epoch};value->half={.1,.1,.1};
        value->field=flight?Vec3{}:Vec3{0,-10,0};
        if(detour)value->obstacles.push_back(obstacle());
        if(blocked)value->obstacles.push_back(rgn_tests::box({3,-1,-1},{5,9,9}));return value;
    }
    static Aabb obstacle(){return rgn_tests::box({3,-.5,-.5},{5,5,4});}
    void publish(std::uint64_t epoch,bool blocked){auto next=world(epoch,blocked);current->version=next->version;current->obstacles=next->obstacles;}
    NavigationBuilder builder(){auto b=NavigationBuilder().body({1},current).planning(snapshot).configuration(config).search(registry).movements(choices);
        if(flight)b.volume(volume,variants,{1<<20,1<<20,1024});else b.ground(mesh,sampler,{8,1},{128,1<<20});return b;}
    NavigationSessionBuild build(WorkBudget& work){return builder().buildSession(initial,terminal,{{22,1},{40,1},{41,1}},work,memory);}
    SearchChangeSet changes(SourceRevision from,SourceRevision to){WorkBudget producer(credits);
        auto result=SearchChangeSetBuilder().states(changed).build(from,to,{128,1<<20},producer,memory);
        require(bool(result.changes),"explicit complete shared change set");return std::move(*result.changes);}
};
NavigationSessionReport finish(NavigationSession& session){
    for(unsigned i=0;i<10000;++i){auto r=session.advance(64);if(r.phase!=NavigationSessionPhase::planning)return r;}
    throw std::runtime_error("session did not settle within fixture bound");
}
void ready(NavigationSession& session){const auto r=finish(session);
    if(r.phase!=NavigationSessionPhase::ready)std::fprintf(stderr,"session phase=%d issue=%d search=%d source=%d movement=%d\n",
        int(r.phase),int(r.problem.issue),int(r.search.search.status),int(r.problem.source),int(r.problem.movement));
    require(r.phase==NavigationSessionPhase::ready,"native session produces physically prepared route");}
ForceBodySettings forceSettings(bool flight){return {2,1000,20,20,1e-7,1e-7,1e-7,1<<16,
    flight?ForceConstraint::freeSpace:ForceConstraint::support,1e-7};}
void run(NavigationSession& session,ForceHost& host,WorkContext& context,ExecutionPhase terminal){
    for(unsigned i=0;i<10000&&session.execution()->phase!=terminal;++i){
        if(const auto* pending=session.pending()){
            if(host.stopping())host.safetyTick(.125,context);
            session.acknowledge(host.reconcile(pending->execution(),pending->sequence(),context));continue;
        }
        auto result=session.propose(host.observe({1},context),.125);require(result&&result->command,"delegated execution command");
        session.acknowledge(host.submit(*result->command,context));
    }
    require(session.execution()->phase==terminal&&!host.snapshot().owner,"observed completion/release through existing authority");
}
void native(std::string_view strategy=searchAlgorithms::lpaStar){for(bool detour:{false,true})for(bool flight:{false,true}){
    Fixture f(flight,detour);auto options=settings();options.strategy=strategy;f.config=resolve(options);
    WorkBudget initial(credits);auto made=f.build(initial);require(bool(made.session),"high-level native session built");ready(*made.session);
    auto blocked=f.world(2,true);auto batch=f.changes({40,1},{40,2});WorkBudget repair(credits);f.publish(2,true);
    require(made.session->update(blocked,batch,{41,2},repair).accepted(),"native world update committed");
    require(finish(*made.session).phase==NavigationSessionPhase::noPath,"complete wall yields noPath, not failed or fake route");
    auto opened=f.world(3,false);auto next=f.changes({40,2},{40,3});WorkBudget reopen(credits);f.publish(3,false);
    require(made.session->update(opened,next,{41,3},reopen).accepted(),"native reopening reuses same session/source");ready(*made.session);
    const auto r=made.session->report();require(r.search.episode==3&&r.source==SourceRevision{22,1}&&r.search.graph==SourceRevision{40,3},"stable source and explicit graph/request episodes");
    std::vector<SearchPathStep> path(r.search.search.pathSize);
    require(made.session->copyPath(path)==SearchCopyStatus::copied&&path.front().state==r.initial&&path.back().state==r.terminal
        &&path.back().cost==r.search.search.cost&&made.session->prepared()
        &&made.session->prepared()->request().initial==f.initial&&made.session->prepared()->request().terminal==f.terminal,
        "revision-stamped path and physical proposal inspectable before actuation");
    if(detour)require(path.size()>2&&made.session->prepared()->phases().size()>1,"obstacle forces a real multi-phase native detour");
    const auto preparedWork=reopen.used();
    Contacts contacts(flight);ForceHost host(*f.current,contacts,{1},f.initial,forceSettings(flight));
    WorkBudget authority(credits),physics(credits);WorkContext context{physics,f.memory};
    require(made.session->admit({42,1},authority).status==NavigationAdmissionStatus::ready,"explicit authority creation");
    run(*made.session,host,context,ExecutionPhase::completed);
    require((host.snapshot().state.position-f.terminal.position).length()<=1e-6&&host.physicsSteps>0,"actual body reaches native destination");
    require(reopen.used()==preparedWork&&authority.used()>0&&physics.used()>0,"planning/execution/physics have distinct grants");
    std::printf("session %s %s episode=%llu planning=%llu execution=%llu physics=%llu steps=%llu\n",flight?"Volume":"Ground",detour?"detour":"direct",
        static_cast<unsigned long long>(r.search.episode),static_cast<unsigned long long>(reopen.used()),
        static_cast<unsigned long long>(authority.used()),static_cast<unsigned long long>(physics.used()),static_cast<unsigned long long>(host.physicsSteps));
}}
void selection(){
    Fixture f;WorkBudget work(credits);auto values=settings();values.incremental.reset();f.config=resolve(values);
    require(f.build(work).problem.issue==NavigationIssue::invalidSettings&&work.used()==0,"missing incremental section rejected before generation");
    for(auto key:{searchAlgorithms::aStar,searchAlgorithms::dijkstra,std::string_view{"rgn.dstar"}}){
        values=settings();values.strategy=key;f.config=resolve(values);auto made=f.build(work);
        require(!made.session&&made.strategy==IncrementalCreationStatus::unknownStrategy,"incremental registry never aliases absent/static strategy");
    }
    values=settings();NavigationOverrides profile,request;profile.search=SearchLimits{0,128,1<<23};request.search=values.search;
    auto configured=NavigationConfigurationBuilder().common(values,{60,1}).profile(profile,{60,2}).request(request,{60,3})
        .requestPolicy({false,true,false,false,false,false,false}).resolve({61,2},256);
    require(bool(configured.configuration),"profile/request search limits resolved");f.config=std::move(*configured.configuration);
    auto made=f.build(work);require(bool(made.session),"resolved requested limits, not disabled profile limits, reach solver");ready(*made.session);
    require(made.session->configuration().origins().search==ConfigurationOrigin::request,"session owns same effective configuration provenance");
    SearchRegistry ordinary;require(!f.builder().search(ordinary).buildSession(f.initial,f.terminal,{{22,1},{40,1},{41,1}},work,f.memory).session,"last registry setter selects actual family");
    for(bool flight:{false,true}){Fixture profile(flight);WorkBudget setup(credits),planning(credits);
        const std::array<MovementCatalogueInput,1> entries{{{"host.custom",profile.choices[0].model->revision(),profile.choices[0].model,{100,profile.durations}}}};
        auto catalogue=MovementCatalogueBuilder().entries(entries).build({70,1},{4,128,16,1<<20},setup,profile.memory);
        require(bool(catalogue.catalogue),"host movement catalogue for native session");const std::array<std::string_view,1> selected{"host.custom"};
        auto values=settings();auto config=NavigationConfigurationBuilder().common(values,{60,1}).requestPolicy({})
            .movements(*catalogue.catalogue,selected,{71,1}).movementRequestPolicy({true,false,false})
            .resolve({61,1},{256,{4,128,16,1<<20}},setup,profile.memory);
        require(bool(config.configuration),"explicit native profile resolved");
        auto builder=NavigationBuilder().body({1},profile.current).planning(profile.snapshot).configuration(*config.configuration).search(profile.registry);
        if(flight)builder.volume(profile.volume,profile.variants,{1<<20,1<<20,1024});else builder.ground(profile.mesh,profile.sampler,{8,1},{128,1<<20});
        auto session=builder.buildSession(profile.initial,profile.terminal,{{22,1},{40,1},{41,1}},planning,profile.memory);
        require(bool(session.session),"same profile supplies generated movements without a parallel explicit list");
        auto mixed=builder.movements({}).buildSession(profile.initial,profile.terminal,{{22,1},{40,1},{41,1}},planning,profile.memory);
        require(!mixed.session&&mixed.problem.issue==NavigationIssue::invalidSettings,"profile and explicit choices cannot compete");
        MovementRequestOverrides disable{std::span<const std::string_view>{},{}};
        auto empty=NavigationConfigurationBuilder().base(*config.configuration).movementRequest(disable,{72,1})
            .resolve({61,2},{256,{4,128,16,1<<20}},setup,profile.memory);
        require(bool(empty.configuration),"explicit empty request selection");
        auto disabled=NavigationBuilder().body({1},profile.current).planning(profile.snapshot).configuration(*empty.configuration).search(profile.registry);
        if(flight)disabled.volume(profile.volume,profile.variants,{1<<20,1<<20,1024});else disabled.ground(profile.mesh,profile.sampler,{8,1},{128,1<<20});
        WorkBudget noMoves(credits);auto none=disabled.buildSession(profile.initial,profile.terminal,{{23,1},{44,1},{45,1}},noMoves,profile.memory);
        require(none.session&&finish(*none.session).phase==NavigationSessionPhase::noPath,"empty profile is noPath, no implicit common activation");
        config.configuration.reset();catalogue.catalogue.reset();profile.durations={0,0};profile.choices[0].model.reset();
        ready(*session.session);require(session.session->configuration().hasMovements(),"session retains profile table and copied durations beyond setup");
    }
}
void ownership(){
    WorkBudget work(credits);std::unique_ptr<NavigationSession> session;std::shared_ptr<rgn_tests::TrackingResource> memory;
    std::weak_ptr<GroundMesh> mesh;std::weak_ptr<Sampler> sampler;std::weak_ptr<rgn_tests::BoxWorld> current,snapshot;
    {Fixture f(false);memory=f.storage;mesh=f.mesh;sampler=f.sampler;current=f.current;snapshot=f.snapshot;
        auto made=f.build(work);require(bool(made.session),"owned native source built");session=std::move(made.session);}
    require(!mesh.expired()&&!sampler.expired()&&!current.expired()&&!snapshot.expired(),"session pins inputs beyond builder/config/registry");
    ready(*session);session.reset();require(mesh.expired()&&sampler.expired()&&current.expired()&&snapshot.expired()&&memory->live==0,"native owners released before external PMR");
    struct AdvancedRoot{std::shared_ptr<Fixture> inputs;std::unique_ptr<MovementSource> source;};
    WorkBudget generation(credits),advancedWork(credits);auto root=std::make_shared<AdvancedRoot>();root->inputs=std::make_shared<Fixture>(false);
    auto& inputs=*root->inputs;const std::array anchors{inputs.initial,inputs.terminal};
    auto generated=buildGroundMovementSource(*inputs.mesh,*inputs.sampler,inputs.choices,{1},{8,1},{128,1<<20},{22,1},generation,inputs.memory,anchors);
    require(bool(generated.source),"advanced source uses same native generator");root->source=std::move(generated.source);
    std::shared_ptr<MovementSource> canonical(root,root->source.get());std::weak_ptr<Fixture> retained=root->inputs;
    auto advanced=NavigationBuilder().body({1},inputs.current).planning(inputs.snapshot).configuration(inputs.config).search(inputs.registry)
        .source(canonical,{0},{1}).buildSession(inputs.initial,inputs.terminal,{{22,1},{40,1},{41,1}},advancedWork,inputs.memory);
    require(bool(advanced.session),"advanced owner/source anchors compose through same session");canonical.reset();root.reset();
    ready(*advanced.session);require(!retained.expired(),"advanced alias pins source dependencies");advanced.session.reset();require(retained.expired(),"advanced root ultimately released");
    Fixture f;WorkBudget first(credits),second(credits);auto a=f.build(first),b=f.build(second);require(a.session&&b.session,"two sessions share inputs");
    ready(*a.session);ready(*b.session);const auto untouched=second.used();auto batch=f.changes({40,1},{40,2});WorkBudget repair(credits);
    require(a.session->update(f.world(2,true),batch,{41,2},repair).accepted(),"one session updates independently");
    require(finish(*a.session).phase==NavigationSessionPhase::noPath&&b.session->report().search.graph==SourceRevision{40,1}
        &&second.used()==untouched,"other session workspace/result/grant unchanged");
    a.session->cancel();require(b.session->report().phase==NavigationSessionPhase::ready,"cancellation is local, no coordination claimed");
    Fixture mutableView;WorkBudget old(credits),fresh(credits);auto stale=mutableView.build(old);ready(*stale.session);
    ++mutableView.snapshot->version.revision;auto changed=mutableView.changes({40,1},{40,2});
    const auto rejected=stale.session->update(mutableView.world(2,false),changed,{41,2},fresh);
    require(!rejected.accepted()&&rejected.search.status==IncrementalUpdateStatus::terminal
        &&stale.session->report().search.search.status==SearchStatus::stale&&!stale.session->prepared(),
        "owning a mutable host does not reconstruct its lost snapshot");
    auto borrowed=f.builder().body({1},*f.current);require(!borrowed.buildSession(f.initial,f.terminal,{{22,1},{40,1},{41,1}},first,f.memory).session,"borrowed current world is not an owner");
    std::shared_ptr<MovementWorld> emptyAlias(std::shared_ptr<MovementWorld>{},f.current.get());
    require(!f.builder().body({1},emptyAlias).buildSession(f.initial,f.terminal,{{22,1},{40,1},{41,1}},first,f.memory).session,"nonnull alias without owner refused");
    SearchRegistry staticRegistry;
    require(f.builder().search(staticRegistry).body({1},emptyAlias).build(f.initial,f.terminal,{90,1},first,f.memory).problem.issue==NavigationIssue::invalidSettings,
        "static owned overload also rejects a nonnull alias without ownership");
    Fixture retirement;WorkBudget episode(credits),replacement(credits);bool retired=false;
    auto frozen=std::make_shared<RetiringWorld>(retirement.snapshot);
    auto transaction=retirement.builder().planning(frozen).buildSession(retirement.initial,retirement.terminal,{{22,1},{40,1},{41,1}},episode,retirement.memory);
    require(bool(transaction.session),"retirement callback fixture");ready(*transaction.session);
    frozen->onDestroy=[owner=transaction.session.get(),&retired]{retired=true;owner->cancel();};frozen.reset();
    auto delta=retirement.changes({40,1},{40,2});
    const auto committed=transaction.session->update(retirement.world(2,false),delta,{41,2},replacement);
    require(retired&&committed.accepted()&&committed.search.problem==SearchStatus::cancelled&&committed.problem.issue==NavigationIssue::none
        &&committed.search.work==replacement.used()&&replacement.used()>0
        &&transaction.session->report().search.graph==SourceRevision{40,2}
        &&transaction.session->report().phase==NavigationSessionPhase::cancelled&&!transaction.session->prepared(),
        "destructor cancellation AFTER commit cannot claim rollback to old graph/grant");
    WorkBudget stat(credits);std::unique_ptr<NavigationPlan> plan;std::shared_ptr<rgn_tests::TrackingResource> statMemory;
    {Fixture own(false);statMemory=own.storage;SearchRegistry registry;auto v=settings();v.strategy=searchAlgorithms::aStar;own.config=resolve(v);
        auto built=own.builder().search(registry).build(own.initial,own.terminal,{90,1},stat,own.memory);require(bool(built.plan),"owned overload also supports static plan");plan=std::move(built.plan);}
    for(unsigned i=0;i<10000&&plan->report().phase==NavigationPhase::planning;++i)plan->advance(64);
    require(plan->report().phase==NavigationPhase::ready,"static owned plan survives input handles");plan.reset();require(statMemory->live==0,"static ownership releases payload");
}
void authority(){
    Fixture f;auto planning=std::make_unique<WorkBudget>(credits);WorkBudget authority(credits),physics(credits);auto made=f.build(*planning);require(bool(made.session),"authority fixture");auto& s=*made.session;ready(s);
    Contacts contacts(true);ForceHost host(*f.current,contacts,{1},f.initial,forceSettings(true));WorkContext context{physics,f.memory};
    require(s.admit({42,1},authority).status==NavigationAdmissionStatus::ready,"authority explicitly created");
    auto begin=s.propose(host.observe({1},context),.125);require(begin&&begin->command,"begin proposal");s.acknowledge(host.submit(*begin->command,context));
    auto moving=s.propose(host.observe({1},context),.125);require(moving&&moving->command,"advance proposal");
    const auto receipt=host.submit(*moving->command,context);require(receipt.status==ExecutionReceiptStatus::applied&&host.snapshot().state.velocity!=Vec3{},"actual effects before delayed receipt");
    const auto pending=*s.pending();const auto authorityWork=authority.used();auto batch=f.changes({40,1},{40,2});auto repair=std::make_unique<WorkBudget>(credits);f.publish(2,true);
    require(s.update(f.world(2,true),batch,{41,2},*repair).accepted(),"planning repair with outstanding physical receipt");
    require(finish(s).phase==NavigationSessionPhase::noPath&&s.pending()->sequence()==pending.sequence()&&authority.used()==authorityWork,"repair leaves outstanding command/grant intact");
    s.acknowledge({pending.execution(),pending.sequence(),ExecutionReceiptStatus::unknown,{},{}});
    require(s.admit({42,2},*repair).status==NavigationAdmissionStatus::authorityUnresolved,"unknown receipt prevents replacement");
    s.cancel();planning.reset();repair.reset();require(s.pending()&&host.snapshot().owner&&s.execution()->phase==ExecutionPhase::awaitingReceipt,"cancel planning is not a physical stop");
    s.acknowledge(receipt);require(s.execution()->authority==ExecutionAuthority::owned,"applied stale receipt records real ownership");
    require(authority.consume(authority.limit()-authority.used())&&!authority.consume(1),"exhaust old execution grant deliberately");
    s.requestInterruption();run(s,host,context,ExecutionPhase::interrupted);
    require(authority.exhausted()&&host.snapshot().state.velocity==Vec3{},"actual stop uses host physics, no renewed execution grant");
    // A prepared V1 route cannot be admitted against live V2, before any effects.
    Fixture stale;WorkBudget old(credits),admit(credits);auto rejected=stale.build(old);ready(*rejected.session);stale.publish(2,false);
    require(rejected.session->admit({43,1},admit).status==NavigationAdmissionStatus::refused
        &&rejected.session->report().problem.issue==NavigationIssue::stale&&!rejected.session->execution(),"stale preparation refused without authority");
    WorkBudget fresh(credits);auto next=stale.changes({40,1},{40,2});
    require(rejected.session->update(stale.world(2,false),next,{41,2},fresh).accepted(),"explicit repair remains possible after stale physical admission refusal");
    ready(*rejected.session);
    Contacts support(true);ForceHost unmoved(*stale.current,support,{1},stale.initial,forceSettings(true));WorkContext live{physics,stale.memory};
    require(rejected.session->admit({43,2},admit).status==NavigationAdmissionStatus::ready,"fresh prepared route admitted under explicit grant");
    auto command=rejected.session->propose(unmoved.observe({1},live),.125);require(command&&command->command,"fresh begin");
    rejected.session->acknowledge(unmoved.submit(*command->command,live));
    WorkBudget again(credits);auto stable=stale.changes({40,2},{40,3});stale.publish(3,false);
    require(rejected.session->update(stale.world(3,false),stable,{41,3},again).accepted(),"repair while authority owns body");ready(*rejected.session);
    require(rejected.session->admit({43,3},again).status==NavigationAdmissionStatus::authorityUnresolved,
        "even a prepared new route cannot replace an owned authority");
    rejected.session->requestInterruption();run(*rejected.session,unmoved,live,ExecutionPhase::interrupted);
    WorkBudget newAuthority(credits);
    require(rejected.session->admit({43,2},newAuthority).status==NavigationAdmissionStatus::refused,"immediate execution identity reuse refused");
    require(rejected.session->admit({43,3},newAuthority).status==NavigationAdmissionStatus::ready,"resolved stop permits distinct new authority");
    run(*rejected.session,unmoved,live,ExecutionPhase::completed);
}
void resources(){
    Fixture reference;WorkBudget grant(credits);auto result=reference.build(grant);require(bool(result.session),"resource reference");ready(*result.session);
    const auto used=grant.used(),allocations=reference.memory.allocations;const auto r=result.session->report();
    require(r.search.search.statistics.peakBytes<=reference.config.values().search.maximumBytes
        &&r.search.peakScratchBytes<=reference.config.values().incremental->maximumScratchBytes
        &&r.peakPathBytes<=reference.config.values().maximumPathBytes,"resolved resource caps reach actual owners");
    for(auto limit:{used,used-1}){Fixture f;WorkBudget work(limit);auto made=f.build(work);
        if(limit==used){require(bool(made.session),"exact grant builds");ready(*made.session);require(work.used()==limit,"exact cumulative planning grant");}
        else {require(!made.session||finish(*made.session).phase==NavigationSessionPhase::failed,"one less credit never publishes sequence");}}
    for(unsigned cap=0;cap<5;++cap){Fixture f;auto v=settings();if(cap==0)v.search.maximumStates=0;if(cap==1)v.search.maximumQueuedEntries=0;
        if(cap==2)v.search.maximumBytes=0;if(cap==3)v.maximumPathBytes=0;
        if(cap==4){v.incremental->maximumScratchBytes=0;f.snapshot->hook=[](auto&,auto&,WorkContext& context)->std::optional<MovementBodyCheck>{
            try{std::pmr::vector<int> scratch(&context.memory);scratch.resize(1);}catch(const std::bad_alloc&){}return {};};}
        f.config=resolve(v);WorkBudget work(credits);auto made=f.build(work);
        require(!made.session||finish(*made.session).phase==NavigationSessionPhase::failed,"configured zero caps do not grow");}
    Fixture f;auto v=settings();v.incremental->maximumChangedStates=0;f.config=resolve(v);WorkBudget old(credits),update(credits);auto made=f.build(old);ready(*made.session);
    auto batch=f.changes({40,1},{40,2});const auto refused=made.session->update(f.world(2,true),batch,{41,2},update);
    require(!refused.accepted()&&refused.search.problem==SearchStatus::stateLimit&&made.session->report().phase==NavigationSessionPhase::ready
        &&made.session->report().search.graph==SourceRevision{40,1}&&update.used()==0,"preflight refusal preserves old data and grant, no implicit growth");
    const auto restart=made.session->update(f.world(2,false),batch,{99,1},update);
    require(!restart.accepted()&&restart.search.status==IncrementalUpdateStatus::requiresRestart
        &&made.session->report().phase==NavigationSessionPhase::ready,"new request domain requires explicit restart");
    Fixture reentrant;WorkBudget episode(credits);auto nested=reentrant.build(episode);require(bool(nested.session),"reentrant fixture");
    reentrant.snapshot->hook=[&](auto&,auto&,auto&)->std::optional<MovementBodyCheck>{nested.session->advance(1);return {};};
    require(finish(*nested.session).phase==NavigationSessionPhase::failed&&!nested.session->prepared()&&!nested.session->execution(),
        "ignored reentrance cannot publish prepared result or authority");
    Fixture changing(false);auto builder=changing.builder();SearchRegistry ordinary;
    changing.sampler->callback=[&]{builder.search(ordinary);};WorkBudget generation(credits);
    auto invalid=builder.buildSession(changing.initial,changing.terminal,{{22,1},{40,1},{41,1}},generation,changing.memory);
    require(!invalid.session&&invalid.problem.issue==NavigationIssue::invalidInput,"callback cannot replace registry/inputs during builder composition");
    // Allocation injection is PMR payload only; standard shared controls are
    // separately owned. Provider construction is excluded by taking a baseline.
    Fixture probe;const auto before=probe.memory.allocations;WorkBudget work(credits);auto built=probe.build(work);ready(*built.session);
    const auto count=probe.memory.allocations-before;
    for(std::size_t index=0;index<count;++index){Fixture fault;const auto baseline=fault.memory.live;
        fault.memory.successfulLimit=fault.memory.allocations+index;WorkBudget budget(credits);auto rejected=fault.build(budget);
        require(!rejected.session||finish(*rejected.session).phase==NavigationSessionPhase::failed,"PMR refusal never becomes success");
        rejected.session.reset();require(fault.memory.live==baseline,"failed session releases all new payload without retry");}
    std::printf("session resources work=%llu pmr_allocations=%zu total_reference_allocations=%zu retained=%zu control=%zu\n",
        static_cast<unsigned long long>(used),count,allocations,r.search.search.statistics.residentBytes,r.controlBytes);
}
}
int main(int argc,char** argv){try{require(argc>=2,"one session category");const std::string_view category=argv[1];
    if(category=="profile"||category=="profile-dstar"){require(argc==3,"explicit profile repetitions");unsigned count{};const std::string_view value=argv[2];
        const auto parsed=std::from_chars(value.data(),value.data()+value.size(),count);
        require(parsed.ec==std::errc{}&&parsed.ptr==value.data()+value.size()&&count>0,"positive profile count");
        for(unsigned i=0;i<count;++i)native(category=="profile-dstar"?searchAlgorithms::dStarLite:searchAlgorithms::lpaStar);return 0;}
    require(argc==2,"one session category");
    if(category=="native")native();else if(category=="native-dstar")native(searchAlgorithms::dStarLite);else if(category=="selection")selection();else if(category=="ownership")ownership();
    else if(category=="authority")authority();else if(category=="resources")resources();else throw std::runtime_error("unknown category");
    std::printf("navigation session %s: passed\n",argv[1]);return 0;
}catch(const std::exception& error){std::fprintf(stderr,"navigation session: %s\n",error.what());return 1;}}

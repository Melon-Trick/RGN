// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/planning/ground_movement.h>
#include <rgn/planning/search_registry.h>
#include <rgn/movement/movement_models.h>
#include "support/box_world.h"
#include "support/tracking_resource.h"
#include <array>
#include <cstdio>
#include <set>
#include <string_view>

namespace {
using namespace rgn;
void require(bool condition,const char* message) {if (!condition) throw std::runtime_error(message);}
struct Platform {double x0,x1,z0,z1;};
struct Host final : GroundStateSampler,MovementWorld {
    rgn_tests::BoxWorld physics;
    std::vector<Platform> platforms{{0,4,-2,2},{5,8,-2,2},{13,17,-2,2}};
    std::function<void(WorkContext&)> onSample;
    SearchSourceStatus sampling{SearchSourceStatus::ready};
    bool variants{},ignoreStop{};
    Host() {physics.obstacles.push_back(*Aabb::fromCorners({4.1,-.5,-3},{4.9,1.5,3}));}
    SourceRevision revision() const noexcept override {return physics.version;}
    Vec3 gravity() const noexcept override {return physics.field;}
    SearchSourceStatus sample(const GroundMesh& mesh,std::uint32_t,Vec3 point,GroundStateSink& sink,WorkContext& context) override {
        if (onSample) onSample(context);
        if (!context.work.consume(1)) return SearchSourceStatus::workLimit;
        const auto world=mesh.frame().toWorld(point);if (!world) return SearchSourceStatus::numericRange;
        for (std::size_t i=0;i<platforms.size();++i) {
            if (!context.work.consume(1)) return SearchSourceStatus::workLimit;
            const auto& p=platforms[i];
            if (world->x<p.x0||world->x>p.x1||world->z<p.z0||world->z>p.z1) continue;
            MovementState state{{world->x,0,world->z},{},MovementSupport{i+1},0};
            if (!sink.offer(state)&&!ignoreStop) return SearchSourceStatus::invalid;
            if (variants) {state.velocity={1,0,0};if (!sink.offer(state)&&!ignoreStop) return SearchSourceStatus::invalid;}
        }
        return sampling;
    }
    MovementBodyCheck validate(const MovementCandidate& candidate,MovementTrajectory& path,WorkContext& context) override {
        // The same geometric host owns support identities and collision checking.
        auto endpoints=candidate.request();
        for (const auto* state : {&endpoints.initial,&endpoints.terminal}) {
            if (!state->support||state->support->value==0||state->support->value>platforms.size())
                return physics.answer(MovementStatus::refused,MovementRefusal::support);
            const auto& p=platforms[state->support->value-1];
            if (state->position.y!=0||state->position.x<p.x0||state->position.x>p.x1||state->position.z<p.z0||state->position.z>p.z1)
                return physics.answer(MovementStatus::refused,MovementRefusal::support);
        }
        // BoxWorld has one infinite support plane; this host additionally checks
        // finite support coverage. No continuous walking over a missing floor.
        if (candidate.program().contact==MovementContact::continuousSupport) {
            const auto bound=path.bounds(0,path.duration());
            if (bound.status!=MovementStatus::ready) return physics.answer(bound.status);
            bool supported=false;
            for (const auto& p:platforms) {
                if (!context.work.consume(1)) return physics.answer(MovementStatus::workLimit);
                const auto low=bound.bounds->minimum(),high=bound.bounds->maximum();
                if (low.x>=p.x0 && high.x<=p.x1 && low.z>=p.z0 && high.z<=p.z1) supported=true;
            }
            if (!supported) return physics.answer(MovementStatus::refused,MovementRefusal::support);
        }
        // This owner checked its finite supports above; reuse the same full
        // body/capability/envelope implementation, without its infinite-plane IDs.
        return physics.validateBody(candidate,path,context);
    }
};

struct Fixture {
    rgn_tests::TrackingResource memory;
    Host host;
    std::unique_ptr<GroundMesh> mesh;
    std::array<double,1> walkTimes{1},jumpTimes{1.5},dashTimes{1};
    std::array<GroundMovementChoice,3> choices;
    double scale;Vec3 origin;
    Fixture(double scale=1,Vec3 origin={},bool reordered=false) : choices{{
        {createWalkModel({8*scale,40*scale,2*scale,5,.5,0,0},{10,1}).model,2*scale,walkTimes},
        {createJumpModel({12*scale,50*scale,3*scale,12*scale,12*scale,5,1,3,2},{11,1}).model,3*scale,jumpTimes},
        {createDashModel({30*scale,100*scale,7*scale,5,1,7,1},{12,1}).model,7*scale,dashTimes}}},scale(scale),origin(origin) {
        host.physics.half=host.physics.half*scale;host.physics.field=host.physics.field*scale;
        for (auto& obstacle:host.physics.obstacles) obstacle=*Aabb::fromCorners(obstacle.minimum()*scale+origin,obstacle.maximum()*scale+origin);
        for (auto& p:host.platforms) {p={p.x0*scale+origin.x,p.x1*scale+origin.x,p.z0*scale+origin.z,p.z1*scale+origin.z};}
        std::vector<Triangle> geometry;
        for (const auto& p:host.platforms) {
            geometry.push_back({{p.x0,-.5*scale,p.z0},{p.x0,-.5*scale,p.z1},{p.x1,-.5*scale,p.z1}});
            geometry.push_back({{p.x0,-.5*scale,p.z0},{p.x1,-.5*scale,p.z1},{p.x1,-.5*scale,p.z0}});
        }
        if (reordered) std::reverse(geometry.begin(),geometry.end());
        WorkBudget work(20000000);RecastGroundBuilder builder;
        auto build=builder.build({geometry,{origin,GroundUpAxis::positiveY},*Aabb::fromCorners(Vec3{-1,-1,-3}*scale,Vec3{18,5,3}*scale),{20,1}},
            {.25*scale,.125*scale,scale,.2*scale,.25*scale,45,1.3F,12,0,0,6,.00001*scale},{1<<24,1<<22,1<<20},work,memory);
        require(build.status==GroundBuildStatus::built&&bool(build.mesh),"fixture Ground build");mesh=std::move(build.mesh);
    }
    GroundMovementBuild build(WorkBudget& work,GroundMovementLimits limits={1000,1<<22},GroundMovementSettings settings={.75,1}) {
        return buildGroundMovementSource(*mesh,host,choices,{1},settings,limits,{30,1},work,memory);
    }
};
SearchReport finish(SearchQuery& query) {SearchReport report;do {report=query.advance(4);} while(report.status==SearchStatus::inProgress);return report;}
std::unique_ptr<SearchQuery> query(SearchSpace& space,SearchState start,WorkBudget& work,std::pmr::memory_resource& memory) {
    SearchRegistry registry;auto result=registry.create(searchAlgorithms::aStar,space,start,work,{2000,20000,1<<24},memory);
    require(bool(result.query),"query creation");return std::move(result.query);
}
SearchState nearest(std::span<const MovementState> states,Vec3 desired) {
    require(!states.empty(),"nonempty lattice");std::size_t best=0;double distance=std::numeric_limits<double>::infinity();
    for (std::size_t i=0;i<states.size();++i) if (const auto d=(states[i].position-desired).length();d<distance) {best=i;distance=d;}
    return {best};
}
struct Collect final : MovementTransitionSink {
    std::vector<MovementTransition> transitions;
    bool offer(const MovementTransition& transition) override {transitions.push_back(transition);return true;}
};
void lattice() {
    Fixture f;WorkBudget work(1000000);f.host.variants=true;auto build=f.build(work);
    require(build.status==SearchSourceStatus::ready&&build.source,"lattice generated");
    const auto states=build.source->states();require(states.size()>f.mesh->polygons().size()*2,"edge geometry generated");
    require(build.statistics.residentBytes>0&&build.statistics.choices==3,"shared retained lattice");
    bool separate=false;
    for (std::size_t i=1;i<states.size();++i) if (states[i].position==states[i-1].position&&states[i].velocity!=states[i-1].velocity) separate=true;
    require(separate,"same position distinct velocity states");
    WorkContext context{work,f.memory};Collect collected;
    require(build.source->expand({0},collected,context)==SearchSourceStatus::ready&&!collected.transitions.empty(),"implicit enumeration");
    for (const auto& transition:collected.transitions) {
        auto decoded=build.source->describe(transition.action,context);
        require(decoded.status==SearchSourceStatus::ready&&decoded.transition&&decoded.transition->request.initial==transition.request.initial
            &&decoded.transition->request.terminal==transition.request.terminal&&decoded.transition->model==transition.model,"reproducible action");
        require(transition.request.initial==states[transition.from.value]&&transition.request.terminal==states[transition.target.value],"canonical endpoints");
    }
    require(build.source->describe({std::numeric_limits<std::uint64_t>::max()},context).status==SearchSourceStatus::invalid,"unknown action");
    require(build.source->state({states.size()},context).status==SearchSourceStatus::invalid,"unknown state");
    const auto count=states.size();build.source.reset();f.host.variants=false;
    auto coarser=f.build(work,{1000,1<<22},{2,1});
    require(coarser.status==SearchSourceStatus::ready&&coarser.source->states().size()<count/2,"public sample spacing");
}

void composition() {
    Fixture f;WorkBudget work(30000000);auto build=f.build(work);
    require(build.status==SearchSourceStatus::ready,"source creation");
    const auto states=build.source->states();const auto start=nearest(states,{1,0,0}),goal=nearest(states,{16,0,0});
    MovementSearchSpace space(*build.source,f.host,goal,{1<<20,1e-7,1e-7},{50,1});
    const auto sharedBytes=f.memory.live;
    auto search=query(space,start,work,f.memory);const auto report=finish(*search);
    std::printf("journey source-states=%zu status=%d cost=%.17g path=%zu proposals=%llu accepted=%llu refused=%llu work=%llu peak=%zu\n",states.size(),int(report.status),report.cost,report.pathSize,
        static_cast<unsigned long long>(space.statistics().proposed),static_cast<unsigned long long>(space.statistics().accepted),
        static_cast<unsigned long long>(space.statistics().refused),static_cast<unsigned long long>(work.used()),report.statistics.peakBytes);
    require(report.status==SearchStatus::found,"mixed route found");
    std::vector<SearchPathStep> path(report.pathSize);
    require(search->copyPath(path)==SearchCopyStatus::copied,"path copied");
    std::set<std::uint64_t> kinds;double cost=0;WorkContext context{work,f.memory};
    for (std::size_t i=1;i<path.size();++i) {
        const auto lookup=space.describe(*path[i].action,context);require(lookup.status==SearchSourceStatus::ready&&lookup.transition,"path action decoded");
        require(lookup.transition->from==path[i-1].state&&lookup.transition->target==path[i].state,"path action state identity");
        const auto& t=*lookup.transition;
        const auto candidate=prepareMovement(*t.model,t.request,f.host,{1<<20,1e-7,1e-7},work,f.memory);
        require(candidate.status==MovementStatus::ready,"chosen movement revalidated");
        kinds.insert(t.model->revision().identity);cost+=candidate.candidate->program().cost;
    }
    require(kinds==std::set<std::uint64_t>{10,11,12},"walk jump dash selected by geometry and costs");
    require(cost==report.cost,"route objective preserved");
    require(report.revision==SourceRevision{50,1},"attempt includes goal/check provenance");
    search.reset();require(f.memory.live==sharedBytes,"no retained per-edge candidate cache");
    // Direction changes neither geometry nor capabilities; reverse remains reachable.
    MovementSearchSpace reverse(*build.source,f.host,start,{1<<20,1e-7,1e-7},{50,2});
    auto backwards=query(reverse,goal,work,f.memory);require(finish(*backwards).status==SearchStatus::found,"reverse route");
    // Editing a gap wider than the public dash range is not solved by hidden fallback.
    auto narrower=f.choices;narrower[2].maximumDistance=3;
    auto changed=buildGroundMovementSource(*f.mesh,f.host,narrower,{1},{.75,1},{1000,1<<22},{31,1},work,f.memory);
    require(changed.status==SearchSourceStatus::ready,"changed profile source");
    MovementSearchSpace limited(*changed.source,f.host,nearest(changed.source->states(),{16,0,0}),{1<<20,1e-7,1e-7},{50,3});
    auto blocked=query(limited,nearest(changed.source->states(),{1,0,0}),work,f.memory);
    require(finish(*blocked).status==SearchStatus::noPath,"finite graph exhausted without gap link");
    for (double scale:{.5,2.}) {
        Fixture varied(scale,{1000,0,-1000},true);WorkBudget budget(30000000);
        auto generated=varied.build(budget,{1000,1<<22},{.75*scale,scale});
        require(generated.status==SearchSourceStatus::ready,"scaled/reordered Ground generation");
        const auto a=nearest(generated.source->states(),Vec3{1,0,0}*scale+varied.origin);
        const auto b=nearest(generated.source->states(),Vec3{16,0,0}*scale+varied.origin);
        MovementSearchSpace mapped(*generated.source,varied.host,b,{1<<20,1e-7,1e-7},{51,1});
        auto run=query(mapped,a,budget,varied.memory);const auto outcome=finish(*run);
        std::printf("journey translated scale=%.1f states=%zu cost=%.17g path=%zu work=%llu peak=%zu\n",scale,generated.source->states().size(),outcome.cost,outcome.pathSize,static_cast<unsigned long long>(budget.used()),outcome.statistics.peakBytes);
        require(outcome.status==SearchStatus::found,"scaled/translated/reordered route");
        std::vector<SearchPathStep> output(run->report().pathSize);require(run->copyPath(output)==SearchCopyStatus::copied,"varied path");
        std::set<std::uint64_t> models;WorkContext ctx{budget,varied.memory};
        for (std::size_t i=1;i<output.size();++i) {
            auto action=mapped.describe(*output[i].action,ctx);require(action.status==SearchSourceStatus::ready,"varied decode");
            const auto& t=*action.transition;
            require(prepareMovement(*t.model,t.request,varied.host,{1<<20,1e-7,1e-7},budget,varied.memory).status==MovementStatus::ready,"varied physical validation");
            models.insert(t.model->revision().identity);
        }
        require(models==std::set<std::uint64_t>{10,11,12},"same movement families after transform");
    }
}
void validity() {
    Fixture f;WorkBudget work(1000000);auto build=f.build(work);require(bool(build.source),"valid fixture");
    MovementSearchSpace space(*build.source,f.host,{1},{1<<20,1e-7,1e-7},{50,4});
    ++f.host.physics.version.revision;
    auto search=query(space,{0},work,f.memory);require(finish(*search).status==SearchStatus::stale,"stale adapter");
    MovementSearchSpace already(*build.source,f.host,{1},{1<<20,1e-7,1e-7},{50,5});
    auto late=query(already,{0},work,f.memory);require(finish(*late).status==SearchStatus::stale,"stale source before query");
    f.host.onSample=[&](WorkContext&){++f.host.physics.version.revision;};
    auto changing=f.build(work);require(changing.status==SearchSourceStatus::stale&&!changing.source,"sampler revision changed");
    f.host.onSample={};f.host.sampling=SearchSourceStatus::missingData;
    auto missing=f.build(work);require(missing.status==SearchSourceStatus::missingData&&!missing.source,"missing sampling data");
    f.host.sampling=SearchSourceStatus::ready;
    auto invalid=f.build(work,{1000,1<<22},{0,1});require(invalid.status==SearchSourceStatus::invalid&&!invalid.source,"invalid spacing");
    invalid=f.build(work,{1000,1<<22},{.75,0});require(invalid.status==SearchSourceStatus::invalid&&!invalid.source,"projection limit");
}
void resources() {
    Fixture f;const auto meshBytes=f.memory.live;WorkBudget work(1000000);auto build=f.build(work);
    require(build.status==SearchSourceStatus::ready,"measured construction");
    const auto measured=build.statistics.work,peak=build.statistics.peakBytes;
    require(f.memory.live==meshBytes+build.statistics.residentBytes&&peak<=1<<22,"retained accounting");
    build.source.reset();require(f.memory.live==meshBytes,"source released");
    WorkBudget shortWork(measured-1);auto shortBuild=f.build(shortWork);
    require(shortBuild.status==SearchSourceStatus::workLimit&&!shortBuild.source&&f.memory.live==meshBytes,"construction work limit");
    auto empty=f.build(work,{0,1<<22});require(empty.status==SearchSourceStatus::stateLimit&&!empty.source&&f.memory.live==meshBytes,"state cap");
    auto noMemory=f.build(work,{1000,0});require(noMemory.status==SearchSourceStatus::memoryLimit&&!noMemory.source&&f.memory.live==meshBytes,"memory cap");
    f.memory.refuse=true;auto refused=f.build(work);f.memory.refuse=false;
    require(refused.status==SearchSourceStatus::allocationFailure&&!refused.source&&f.memory.live==meshBytes,"upstream allocation refusal");
    f.host.ignoreStop=true;empty=f.build(work,{0,1<<22});f.host.ignoreStop=false;
    require(empty.status==SearchSourceStatus::stateLimit&&!empty.source,"ignored state sink failure");
    f.host.onSample=[](WorkContext& context){std::pmr::vector<int> scratch(&context.memory);scratch.resize(16);throw std::runtime_error("host error");};
    auto exception=f.build(work);f.host.onSample={};
    require(exception.status==SearchSourceStatus::callbackFailure&&!exception.source&&f.memory.live==meshBytes,"exception cleanup");
    WorkBudget exact(measured);auto exactBuild=f.build(exact);require(exactBuild.status==SearchSourceStatus::ready,"exact construction credits");
    require(f.build(exact).status==SearchSourceStatus::workLimit,"work not refunded by release");
}

struct LinearSource final : MovementSource {
    std::array<MovementState,3> nodes{{{{0,0,0},{},MovementSupport{1},0},{{0,0,0},{1,0,0},MovementSupport{1},0},{{1,0,0},{},MovementSupport{1},0}}};
    std::shared_ptr<const MovementModel> model=createDashModel({100,100,10,5,1,0,0},{40,1}).model;
    SourceRevision revision() const noexcept override {return {41,1};}
    MovementNodeResult state(SearchState s,WorkContext&) override {
        return s.value<nodes.size()?MovementNodeResult{SearchSourceStatus::ready,nodes[s.value]}:MovementNodeResult{SearchSourceStatus::invalid,{}};
    }
    SearchSourceStatus expand(SearchState s,MovementTransitionSink& sink,WorkContext& context) override {
        if (s.value>=nodes.size()) return SearchSourceStatus::invalid;
        if (s.value<2) {auto proposal=describe({s.value},context);if (!sink.offer(*proposal.transition)) return SearchSourceStatus::invalid;}
        return SearchSourceStatus::ready;
    }
    MovementLookup describe(SearchAction action,WorkContext&) override {
        if (action.value>=2) return {SearchSourceStatus::invalid,{}};
        return {SearchSourceStatus::ready,MovementTransition{{action.value},{action.value+1},action,model,{nodes[action.value],nodes[action.value+1],{1},1}}};
    }
};
void extensions() {
    LinearSource source;rgn_tests::BoxWorld world;WorkBudget work(100000);
    MovementSearchSpace space(source,world,{2},{1<<20,1e-8,1e-8},{50,6});
    auto search=query(space,{0},work,*std::pmr::new_delete_resource());
    require(finish(*search).status==SearchStatus::found&&search->report().pathSize==3,"non-Ground source and dynamic states");
    MovementSearchSpace unknown(source,world,{99},{1<<20,1e-8,1e-8},{50,7});
    auto invalid=query(unknown,{0},work,*std::pmr::new_delete_resource());require(finish(*invalid).status==SearchStatus::invalidSource,"unknown goal");
    // Even an obstacle far from the route makes this host request scratch. The
    // preparation quota is distinct from A*'s larger callback byte allowance.
    world.obstacles.push_back(*Aabb::fromCorners({20,20,20},{21,21,21}));
    MovementSearchSpace bounded(source,world,{2},{0,1e-8,1e-8},{50,8});
    auto limited=query(bounded,{0},work,*std::pmr::new_delete_resource());
    require(finish(*limited).status==SearchStatus::memoryLimit,"nested quota preserved rather than noPath");
    world.hook=[&](const auto&,auto&,auto&)->std::optional<MovementBodyCheck>{return MovementBodyCheck{
        MovementStatus::ready,MovementRefusal::none,MovementCoverage::endpoints,world.version};};
    MovementSearchSpace partial(source,world,{2},{1<<20,1e-8,1e-8},{50,9});
    auto incomplete=query(partial,{0},work,*std::pmr::new_delete_resource());
    require(finish(*incomplete).status==SearchStatus::unsupported,"partial body coverage not noPath");
}
}
int main(int argc,char** argv) {
    try {
        require(argc==2,"one journey category required");const std::string_view category=argv[1];
        if (category=="lattice") lattice();else if (category=="composition") composition();
        else if (category=="validity") validity();else if (category=="resources") resources();
        else if (category=="extensions") extensions();else throw std::runtime_error("unknown category");
        std::printf("journey %s: passed\n",argv[1]);return 0;
    } catch(const std::exception& error) {std::fprintf(stderr,"journey: %s\n",error.what());return 1;}
}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/planning/ground_movement.h>
#include <rgn/movement/movement_models.h>
#include "box_world.h"
#include "tracking_resource.h"
#include <array>

namespace rgn_tests {
using namespace rgn;
inline void sceneRequire(bool condition,const char* message) {if (!condition) throw std::runtime_error(message);}
struct Platform {double x0,x1,z0,z1;};
struct GroundSceneHost final : GroundStateSampler,MovementWorld {
    rgn_tests::BoxWorld physics;
    std::vector<Platform> platforms{{0,4,-2,2},{5,8,-2,2},{13,17,-2,2}};
    std::function<void(WorkContext&)> onSample;
    SearchSourceStatus sampling{SearchSourceStatus::ready};
    bool variants{},ignoreStop{};
    GroundSceneHost() {physics.obstacles.push_back(*Aabb::fromCorners({4.1,-.5,-3},{4.9,1.5,3}));}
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
            struct Interval {double a,b;unsigned depth;};
            std::pmr::vector<Interval> pending(&context.memory);pending.push_back({0,path.duration(),0});
            while(!pending.empty()) {
                if(!context.work.consume(1))return physics.answer(MovementStatus::workLimit);
                const auto interval=pending.back();pending.pop_back();
                const auto bound=path.bounds(interval.a,interval.b);
                if(bound.status!=MovementStatus::ready)return physics.answer(bound.status);
                bool supported=false;
                for (const auto& p:platforms) {
                    if(!context.work.consume(1))return physics.answer(MovementStatus::workLimit);
                    const auto low=bound.bounds->minimum(),high=bound.bounds->maximum();
                    if(low.y==0&&high.y==0&&low.x>=p.x0&&high.x<=p.x1&&low.z>=p.z0&&high.z<=p.z1)supported=true;
                }
                if(supported)continue;
                const auto middle=interval.a+(interval.b-interval.a)/2;
                const auto sample=path.sample(middle);
                if(sample.status!=MovementStatus::ready)return physics.answer(sample.status);
                bool contact=false;
                for(const auto& p:platforms) {
                    if(!context.work.consume(1))return physics.answer(MovementStatus::workLimit);
                    const auto pos=sample.sample.position;
                    if(pos.y==0&&pos.x>=p.x0&&pos.x<=p.x1&&pos.z>=p.z0&&pos.z<=p.z1)contact=true;
                }
                if(!contact)return physics.answer(MovementStatus::refused,MovementRefusal::support);
                // Fixture subdivision cap is uncertainty, not a missing-floor witness.
                if(interval.depth==20||middle==interval.a||middle==interval.b)return physics.answer(MovementStatus::unsupported,MovementRefusal::coverage);
                pending.push_back({middle,interval.b,interval.depth+1});pending.push_back({interval.a,middle,interval.depth+1});
            }
        }
        // This owner checked its finite supports above; reuse the same full
        // body/capability/envelope implementation, without its infinite-plane IDs.
        return physics.validateBody(candidate,path,context);
    }
};

struct GroundScene {
    rgn_tests::TrackingResource memory;
    GroundSceneHost host;
    std::unique_ptr<GroundMesh> mesh;
    std::array<double,1> walkTimes{1},jumpTimes{1.5},dashTimes{1};
    std::array<GroundMovementChoice,3> choices;
    double scale;Vec3 origin;
    GroundScene(double scale=1,Vec3 origin={},bool reordered=false) : choices{{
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
        sceneRequire(build.status==GroundBuildStatus::built&&bool(build.mesh),"fixture Ground build");mesh=std::move(build.mesh);
    }
    GroundMovementBuild build(WorkBudget& work,GroundMovementLimits limits={1000,1<<22},GroundMovementSettings settings={.75,1}) {
        return buildGroundMovementSource(*mesh,host,choices,{1},settings,limits,{30,1},work,memory);
    }
};
} // namespace rgn_tests

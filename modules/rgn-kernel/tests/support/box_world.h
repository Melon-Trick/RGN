// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/movement/movement.h>
#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <stdexcept>
#include <vector>

namespace rgn_tests {
using namespace rgn;
inline void worldRequire(bool condition,const char* message) {if (!condition) throw std::runtime_error(message);}
// Test host only: reference position is the box's centre; floor contacts keep
// its centre on y=0 (the support plane is at -half-height). These fixtures do
// not implement production Ground opportunity generation or actual execution.
struct BoxWorld final : MovementWorld {
    SourceRevision version{7,1};
    Vec3 field{0,-10,0};
    Vec3 half{.2,.5,.2};
    bool kicks{true};
    std::vector<Aabb> obstacles;
    std::function<std::optional<MovementBodyCheck>(const MovementCandidate&,MovementTrajectory&,WorkContext&)> hook;
    SourceRevision revision() const noexcept override { return version; }
    Vec3 gravity() const noexcept override { return field; }
    MovementBodyCheck answer(MovementStatus status, MovementRefusal reason=MovementRefusal::none) {
        return {status,reason,MovementCoverage::wholeMovement,version};
    }
    MovementBodyCheck validate(const MovementCandidate& c, MovementTrajectory& path, WorkContext& context) override {
        if (hook) if (auto result=hook(c,path,context)) return *result;
        for (const auto* s : {&c.request().initial,&c.request().terminal})
            if (s->support && s->support->value!=1) return answer(MovementStatus::refused,MovementRefusal::support);
        return validateBody(c,path,context);
    }
    // Shared collision/capability checker. A composed fixture world supplies
    // and verifies its own support identities before invoking this method.
    MovementBodyCheck validateBody(const MovementCandidate& c, MovementTrajectory& path, WorkContext& context) {
        if (c.request().body.value!=1 || c.request().initial.hostState!=0 || c.request().terminal.hostState!=0)
            return answer(MovementStatus::unsupported,MovementRefusal::capability);
        if (!kicks && (c.program().initialVelocityChange!=Vec3{} || c.program().terminalVelocityChange!=Vec3{}))
            return answer(MovementStatus::unsupported,MovementRefusal::capability);
        const auto whole=path.bounds(0,path.duration());
        if (whole.status!=MovementStatus::ready) return answer(whole.status);
        if (c.program().contact==MovementContact::continuousSupport
            && (whole.bounds->minimum().y!=0 || whole.bounds->maximum().y!=0))
            return answer(MovementStatus::refused,MovementRefusal::support);
        if (obstacles.empty()) return answer(MovementStatus::ready);
        struct Interval {double a,b;unsigned depth;};
        std::pmr::vector<Interval> pending(&context.memory);
        pending.push_back({0,path.duration(),0});
        while (!pending.empty()) {
            if (!context.work.consume(1)) return answer(MovementStatus::workLimit);
            const auto interval=pending.back();pending.pop_back();
            const auto bound=path.bounds(interval.a,interval.b);
            if (bound.status!=MovementStatus::ready) return answer(bound.status);
            auto low=bound.bounds->minimum()-half,high=bound.bounds->maximum()+half;
            // Outward expansion includes rounding in the host's box Minkowski sum.
            const auto infinity=std::numeric_limits<double>::infinity();
            low={std::nextafter(low.x,-infinity),std::nextafter(low.y,-infinity),std::nextafter(low.z,-infinity)};
            high={std::nextafter(high.x,infinity),std::nextafter(high.y,infinity),std::nextafter(high.z,infinity)};
            const auto swept=Aabb::fromCorners(low,high);
            worldRequire(bool(swept),"fixture envelope representable");
            if (std::none_of(obstacles.begin(),obstacles.end(),[&](const auto& box){return swept->overlaps(box);})) continue;
            const auto middle=interval.a+(interval.b-interval.a)/2;
            const auto sample=path.sample(middle);
            if (sample.status!=MovementStatus::ready) return answer(sample.status);
            const auto body=Aabb::fromCorners(sample.sample.position-half,sample.sample.position+half);
            worldRequire(bool(body),"fixture body representable");
            if (std::any_of(obstacles.begin(),obstacles.end(),[&](const auto& box){return body->overlaps(box);}))
                return answer(MovementStatus::refused,MovementRefusal::collision);
            // Fixture-owned subdivision limit; reaching it is NOT a free path.
            if (interval.depth==20 || middle==interval.a || middle==interval.b)
                return answer(MovementStatus::unsupported,MovementRefusal::coverage);
            pending.push_back({middle,interval.b,interval.depth+1});
            pending.push_back({interval.a,middle,interval.depth+1});
        }
        return answer(MovementStatus::ready);
    }
};

} // namespace rgn_tests

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "cubic_motion.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace rgn::movement_detail {
static_assert(std::numeric_limits<double>::is_iec559 && std::numeric_limits<double>::radix==2);
namespace {
// Three-level cubic evaluation and interval enclosure use fixed arrays: O(1)
// time and auxiliary space, no dynamic allocation. Bounds include rounded
// arithmetic (IEC 559 binary doubles, no fast-math); no geometric epsilon is
// invented. Broad intervals may need host subdivision under its public budget.
double down(double x){return std::nextafter(x,-std::numeric_limits<double>::infinity());}
double up(double x){return std::nextafter(x,std::numeric_limits<double>::infinity());}
struct I {double lo,hi;bool valid()const{return std::isfinite(lo)&&std::isfinite(hi)&&lo<=hi;}};
I invalid(){return {std::numeric_limits<double>::quiet_NaN(),std::numeric_limits<double>::quiet_NaN()};}
I add(I a,I b){if(!a.valid()||!b.valid())return invalid();return {down(a.lo+b.lo),up(a.hi+b.hi)};}
I translated(I value,double origin){
    if(origin==0)return value;
    if(value.lo==0&&value.hi==0)return {origin,origin}; // Exact addition identity.
    return add(value,{origin,origin});
}
I mul(I a,I b){
    if(!a.valid()||!b.valid())return invalid();
    const std::array p{a.lo*b.lo,a.lo*b.hi,a.hi*b.lo,a.hi*b.hi};
    if(!std::all_of(p.begin(),p.end(),[](double v){return std::isfinite(v);}))return invalid();
    return {down(*std::min_element(p.begin(),p.end())),up(*std::max_element(p.begin(),p.end()))};
}
double blend(double a,double b,double t){
    if(t==0||a==b)return a;if(t==1)return b;
    // Bounded convex interpolation is the curve's numerical definition.
    return std::clamp(a*(1-t)+b*t,std::min(a,b),std::max(a,b));
}
Vec3 blend(Vec3 a,Vec3 b,double t){return {blend(a.x,b.x,t),blend(a.y,b.y,t),blend(a.z,b.z,t)};}
I blend(I a,I b,I t){
    if(a.lo==a.hi&&a.lo==b.lo&&b.lo==b.hi)return a;
    const auto raw=add(mul(a,{down(1-t.hi),up(1-t.lo)}),mul(b,t));
    if(!raw.valid())return invalid();
    // Scalar evaluation clamps to its endpoint hull, hence this intersection
    // also encloses floating evaluations rather than endpoint samples alone.
    return {std::max(raw.lo,std::min(a.lo,b.lo)),std::min(raw.hi,std::max(a.hi,b.hi))};
}
double component(Vec3 p,int axis){return axis==0?p.x:axis==1?p.y:p.z;}
template<std::size_t N> Vec3 evaluate(std::array<Vec3,N> points,double t){
    for(std::size_t n=N-1;n>0;--n)for(std::size_t i=0;i<n;++i)points[i]=blend(points[i],points[i+1],t);
    return points[0];
}
std::array<Vec3,3> velocities(const Cubic& c,double duration){
    return {(c[1]-c[0])*(3/duration),(c[2]-c[1])*(3/duration),(c[3]-c[2])*(3/duration)};
}
template<std::size_t N> double boxNorm(std::array<Vec3,N> values,Vec3 projection){
    Vec3 largest{};
    for(auto value:values){
        if(projection!=Vec3{})value=value-projection*dot(value,projection);
        if(!value.finite())return std::numeric_limits<double>::infinity();
        largest={std::max(largest.x,std::abs(value.x)),std::max(largest.y,std::abs(value.y)),std::max(largest.z,std::abs(value.z))};
    }
    if(largest==Vec3{})return 0;
    const auto x=up(largest.x*largest.x),y=up(largest.y*largest.y),z=up(largest.z*largest.z);
    return up(std::sqrt(up(up(x+y)+z)));
}
bool nonnegative(double value){return std::isfinite(value)&&value>=0;}
}
std::optional<Cubic> controls(const MovementRequest& r,const MovementProgram& p) noexcept {
    const auto initial=r.initial.velocity+p.initialVelocityChange;
    const auto terminal=r.terminal.velocity-p.terminalVelocityChange;
    // Four controls in three dimensions are fixed size: O(1) time/auxiliary
    // space, no allocation or additional retained candidate data. Reconstruct
    // them in the request's local origin; both sampling and interval bounds use
    // this same numerical curve, with one final position addition. Otherwise
    // interval dependency repeats the absolute world offset at every blend and
    // destroys refinement at distant sites (not a physical collision). This
    // tightens constants/conditioning, not asymptotic complexity. Bounds retain
    // outward rounding; endpoints and velocity checks retain public tolerances.
    // Callback, host subdivision, allocation and reclamation costs are excluded.
    // Comparable Debug measurements/flames: docs/evidence/ground-movements.zip.
    const auto delta=r.terminal.position-r.initial.position;
    Cubic result{Vec3{},initial*(r.duration/3),delta-terminal*(r.duration/3),delta};
    if(!std::all_of(result.begin(),result.end(),[](Vec3 v){return v.finite();}))return std::nullopt;
    return result;
}
MovementSampleResult sampleCubic(const MovementCandidate& candidate,double time,WorkContext& context){
    if(!context.work.consume(1))return {MovementStatus::workLimit,{}};
    const auto& r=candidate.request();
    if(!std::isfinite(time)||time<0||time>r.duration)return {MovementStatus::invalidInput,{}};
    const auto c=controls(r,candidate.program());if(!c)return {MovementStatus::numericRange,{}};
    const auto v=velocities(*c,r.duration);
    const std::array a{(v[1]-v[0])*(2/r.duration),(v[2]-v[1])*(2/r.duration)};
    const auto t=time/r.duration;
    const auto position=time==0?r.initial.position:time==r.duration?r.terminal.position:r.initial.position+evaluate(*c,t);
    return {MovementStatus::ready,{position,evaluate(v,t),evaluate(a,t),r.initial.hostState}};
}
MovementBoundsResult boundCubic(const MovementCandidate& candidate,double begin,double end,WorkContext& context){
    if(!context.work.consume(1))return {MovementStatus::workLimit,{}};
    const auto& r=candidate.request();
    if(!std::isfinite(begin)||!std::isfinite(end)||begin<0||end<begin||end>r.duration)return {MovementStatus::invalidInput,{}};
    const auto c=controls(r,candidate.program());if(!c)return {MovementStatus::numericRange,{}};
    const I t{std::max(0.,down(begin/r.duration)),std::min(1.,up(end/r.duration))};
    Vec3 low,high;
    for(int axis=0;axis<3;++axis){
        std::array<I,4> points;
        for(std::size_t i=0;i<points.size();++i)points[i]={component((*c)[i],axis),component((*c)[i],axis)};
        for(int n=3;n>0;--n)for(int i=0;i<n;++i)points[i]=blend(points[i],points[i+1],t);
        const auto world=translated(points[0],component(r.initial.position,axis));
        if(!world.valid())return {MovementStatus::numericRange,{}};
        if(axis==0){low.x=world.lo;high.x=world.hi;}
        else if(axis==1){low.y=world.lo;high.y=world.hi;}
        else{low.z=world.lo;high.z=world.hi;}
    }
    auto result=Aabb::fromCorners(low,high);
    // Endpoint samples return their declared doubles exactly, including when
    // subtracting far-apart coordinates rounded the stored relative delta.
    if(result&&begin==0)result=result->merged(*Aabb::fromCorners(r.initial.position,r.initial.position));
    if(result&&end==r.duration)result=result->merged(*Aabb::fromCorners(r.terminal.position,r.terminal.position));
    return {MovementStatus::ready,result};
}
double velocityBound(const Cubic& c,double duration,Vec3 projection) noexcept{return boxNorm(velocities(c,duration),projection);}
double accelerationBound(const Cubic& c,double duration,Vec3 projection) noexcept{
    const auto v=velocities(c,duration);
    return boxNorm(std::array{(v[1]-v[0])*(2/duration),(v[2]-v[1])*(2/duration)},projection);
}
bool valid(const TranslationSettings& s) noexcept{
    return nonnegative(s.maximumSpeed)&&nonnegative(s.maximumAcceleration)&&nonnegative(s.maximumRange)
        &&std::isfinite(s.maximumDuration)&&s.maximumDuration>0&&nonnegative(s.costPerSecond)&&nonnegative(s.fixedCost);
}
bool valid(const JumpSettings& s) noexcept{
    return nonnegative(s.maximumHorizontalSpeed)&&nonnegative(s.maximumHorizontalAcceleration)&&nonnegative(s.maximumRange)
        &&nonnegative(s.maximumLaunchSpeed)&&nonnegative(s.maximumLandingSpeed)&&std::isfinite(s.maximumDuration)
        &&s.maximumDuration>0&&nonnegative(s.costPerSecond)&&nonnegative(s.fixedCost);
}
} // namespace rgn::movement_detail

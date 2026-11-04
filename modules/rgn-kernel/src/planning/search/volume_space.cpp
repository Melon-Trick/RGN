// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/planning/volume_search.h>
#include <algorithm>
#include <array>
#include <cfenv>
#include <cmath>
#include <limits>

namespace rgn {
namespace {
using Status=SearchSourceStatus;
struct Failure{Status status;};
void require(bool condition,Status status){if(!condition)throw Failure{status};}
Status mapped(VolumeStatus status){
    switch(status){case VolumeStatus::ready:return Status::ready;
        case VolumeStatus::workLimit:return Status::workLimit;
        case VolumeStatus::cellLimit:return Status::stateLimit;
        case VolumeStatus::temporaryMemoryLimit:case VolumeStatus::retainedMemoryLimit:return Status::memoryLimit;
        case VolumeStatus::allocationFailure:return Status::allocationFailure;
        case VolumeStatus::numericRange:return Status::numericRange;
        case VolumeStatus::stale:return Status::stale;
        case VolumeStatus::missingData:return Status::missingData;
        case VolumeStatus::unsupported:return Status::unsupported;
        case VolumeStatus::resourceFailure:case VolumeStatus::callbackFailure:return Status::callbackFailure;
        default:return Status::invalid;}
}
template<class F>Status attempt(WorkContext& context,F&& operation){
    auto status=Status::ready;
    try{operation();}catch(Failure e){status=e.status;}
    catch(const std::bad_alloc&){status=Status::allocationFailure;}
    catch(...){status=Status::callbackFailure;}
    return context.work.exhausted()?Status::workLimit:status;
}
bool same(const Aabb& a,const Aabb& b){return a.minimum()==b.minimum()&&a.maximum()==b.maximum();}
void valid(const Volume& volume,const VolumeCell& cell){
    const auto low=cell.bounds.minimum(),high=cell.bounds.maximum();const auto domain=volume.bounds();
    require(cell.leaf&&low.x<high.x&&low.y<high.y&&low.z<high.z
        &&domain.classify(low)==PointRelation::inside&&domain.classify(high)==PointRelation::inside
        &&static_cast<unsigned>(cell.region)<=static_cast<unsigned>(VolumeRegion::mixedUnknown),Status::invalid);
}
void requireFree(VolumeRegion region){
    if(region==VolumeRegion::unknown||region==VolumeRegion::mixedUnknown)throw Failure{Status::missingData};
    if(region==VolumeRegion::mixed)throw Failure{Status::unsupported};
    require(region==VolumeRegion::free,Status::invalid);
}
std::array<double,3> components(Vec3 value){return {value.x,value.y,value.z};}
Vec3 vector(const std::array<double,3>& value){return {value[0],value[1],value[2]};}
bool adjacent(const Aabb& from,const Aabb& target,unsigned axis,bool positive){
    const auto a=components(from.minimum()),b=components(from.maximum()),c=components(target.minimum()),d=components(target.maximum());
    if((positive?b[axis]:a[axis])!=(positive?c[axis]:d[axis]))return false;
    for(unsigned other=0;other<3;++other)if(other!=axis&&std::max(a[other],c[other])>=std::min(b[other],d[other]))return false;
    return true;
}
SearchState state(VolumeCellId cell){return {static_cast<std::uint64_t>(cell.value)+2};}
} // namespace
SourceRevision VolumeSearchSpace::revision()const noexcept{
    return volume_.revision()==volumeRevision_?revision_:SourceRevision{revision_.identity,revision_.revision^1};
}
SearchSourceStatus VolumeSearchSpace::exhaustionStatus()const noexcept{
    if(volume_.revision()!=volumeRevision_)return Status::stale;
    return volume_.fullyKnown()?Status::ready:Status::missingData;
}
void VolumeSearchSpace::guard(WorkContext& context)const{
    require(!context.work.exhausted(),Status::workLimit);require(volume_.revision()==volumeRevision_,Status::stale);
    require(std::fegetround()==FE_TONEAREST,Status::numericRange);
    require(start_.finite()&&goal_.finite(),Status::invalid);
}
void VolumeSearchSpace::prepare(WorkContext& context){
    guard(context);require(context.work.consume(1),Status::workLimit);
    if(anchors_)return;
    const auto from=volume_.locate(start_,context);guard(context);require(from.status==VolumeStatus::ready,mapped(from.status));
    require(bool(from.cell),Status::invalid);valid(volume_,*from.cell);requireFree(from.cell->region);
    require(from.cell->bounds.classify(start_)==PointRelation::inside,Status::invalid);
    const auto to=volume_.locate(goal_,context);guard(context);require(to.status==VolumeStatus::ready,mapped(to.status));
    require(bool(to.cell),Status::invalid);valid(volume_,*to.cell);requireFree(to.cell->region);
    require(to.cell->bounds.classify(goal_)==PointRelation::inside,Status::invalid);
    if(from.cell->id==to.cell->id)require(same(from.cell->bounds,to.cell->bounds),Status::invalid);
    // Fixed-problem proofs only: first O(Dstart+Dgoal) work, then O(1) reuse
    // under the SAME immutable revision. O(1) retained cells, no per-query map.
    anchors_.emplace(Anchors{*from.cell,*to.cell});
}
VolumeSearchSpace::Resolved VolumeSearchSpace::resolve(SearchState identity,WorkContext& context){
    prepare(context);
    if(identity.value==0)return {anchors_->from,start_};
    if(identity.value==1)return {anchors_->to,goal_};
    require(identity.value-2<=std::numeric_limits<std::uint32_t>::max(),Status::invalid);
    const VolumeCellId cell{static_cast<std::uint32_t>(identity.value-2)};
    const auto result=volume_.cell(cell,maximumScratch_,context);guard(context);require(result.status==VolumeStatus::ready,mapped(result.status));
    require(result.cell&&result.cell->id==cell,Status::invalid);valid(volume_,*result.cell);requireFree(result.cell->region);
    return {*result.cell,result.cell->bounds.center()};
}
VolumeSearchPosition VolumeSearchSpace::position(SearchState identity,WorkContext& context){
    std::optional<Vec3> result;const auto status=attempt(context,[&]{result=resolve(identity,context).position;guard(context);});
    return {status,status==Status::ready?result:std::nullopt};
}
SearchEvaluation VolumeSearchSpace::evaluate(SearchState identity,WorkContext& context){
    const auto resolved=position(identity,context);
    return {resolved.status,identity.value==1||(identity.value==0&&start_==goal_),0};
}
void VolumeSearchSpace::emit(SearchState target,Vec3 position,Vec3 from,SearchTransitionSink& sink,WorkContext& context){
    require(context.work.consume(1),Status::workLimit);const auto cost=(position-from).length();require(std::isfinite(cost),Status::numericRange);
    const auto accepted=sink.offer({target,{target.value},cost,0});guard(context);require(accepted,Status::invalid);
}
SearchSourceStatus VolumeSearchSpace::expand(SearchState identity,SearchTransitionSink& output,WorkContext& context){
    return enumerate(identity,output,context,true);
}
SearchSourceStatus VolumeSearchSpace::connections(SearchState identity,SearchTransitionSink& output,WorkContext& context){
    return enumerate(identity,output,context,false);
}
SearchSourceStatus VolumeSearchSpace::enumerate(SearchState identity,SearchTransitionSink& output,WorkContext& context,bool directShortcut){
    return attempt(context,[&]{
        const auto current=resolve(identity,context);
        if(identity.value==1||(directShortcut&&identity.value==0&&start_==goal_))return;
        if(identity.value==0){
            if(anchors_->from.id==anchors_->to.id){
                emit(goalState(),goal_,start_,output,context);if(directShortcut)return;
            }
            emit(state(anchors_->from.id),anchors_->from.bounds.center(),start_,output,context);
            return;
        }
        if(current.cell.id==anchors_->to.id)emit(goalState(),goal_,current.position,output,context);
        struct Neighbors final:VolumeCellSink{
            VolumeSearchSpace& owner;const Resolved& from;SearchTransitionSink& output;WorkContext& context;
            unsigned axis;bool positive;Status failure{Status::ready};
            Neighbors(VolumeSearchSpace& owner,const Resolved& from,SearchTransitionSink& output,WorkContext& context,unsigned axis,bool positive)
                :owner(owner),from(from),output(output),context(context),axis(axis),positive(positive){}
            bool offer(const VolumeCell& target)override{
                if(failure!=Status::ready)return false;
                failure=attempt(context,[&]{
                    owner.guard(context);valid(owner.volume_,target);
                    if(target.id==from.cell.id){require(same(target.bounds,from.cell.bounds),Status::invalid);return;}
                    if(target.region!=VolumeRegion::free||!adjacent(from.cell.bounds,target.bounds,axis,positive))return;
                    owner.emit(state(target.id),target.bounds.center(),from.position,output,context);
                });
                return failure==Status::ready;
            }
        };
        // Six fixed faces: O(D + sum Vface) domain work, O(D) bounded temporary
        // traversal + O(1) owner/cache, no retained edges or world copy. Unequal
        // leaf sizes allowed; strictly positive tangential overlap excludes
        // corners/edges. Sink/A* adjacency scratch and allocator costs separate.
        for(unsigned axis=0;axis<3;++axis)for(bool positive:{false,true}){
            auto low=components(current.cell.bounds.minimum()),high=components(current.cell.bounds.maximum());
            low[axis]=high[axis]=positive?high[axis]:low[axis];
            const auto face=Aabb::fromCorners(vector(low),vector(high));require(bool(face),Status::numericRange);
            Neighbors sink{*this,current,output,context,axis,positive};
            const auto visited=volume_.visit(*face,sink,maximumScratch_,context);guard(context);
            require(sink.failure==Status::ready,sink.failure);require(visited.status==VolumeStatus::ready,mapped(visited.status));
        }
    });
}
} // namespace rgn

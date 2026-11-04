// Original RGN code; see modules/LICENSE.
#include "preview.h"
#include "box_geometry.h"
#include <stdexcept>
#include <string>

namespace rgn::studio {
PreviewScene::PreviewScene(PreviewDefinition definition,const GroundBuilder& builder,SourceRevision revision,std::pmr::memory_resource& memory)
    :definition_(std::move(definition)),bounds_(definition_.localBounds),ground_{GroundBuildStatus::invalidInput,{},{}} {
    const auto& d=definition_;
    if(!d.origin.finite()||!d.bodyHalf.finite()||d.bodyHalf.x<=0||d.bodyHalf.y<=0||d.bodyHalf.z<=0
        ||!d.spawn.finite()||!d.goal.finite()||d.platforms.empty())throw std::invalid_argument("Invalid preview definition");
    const auto count=d.platforms.size()+d.obstacles.size();
    const auto boxesCapacity=d.platforms.capacity()+d.obstacles.capacity();
    constexpr auto bytesPerBox=12*sizeof(Triangle)+sizeof(Aabb);
    if(count<d.platforms.size()||boxesCapacity<d.platforms.capacity()||boxesCapacity>d.maximumGeometryBytes/sizeof(Aabb)
        ||count>d.maximumGeometryBytes/bytesPerBox)throw std::length_error("Scene geometry byte limit");
    triangles_.reserve(count*12);
    if(triangles_.capacity()>(d.maximumGeometryBytes-boxesCapacity*sizeof(Aabb))/sizeof(Triangle))throw std::length_error("Scene retained geometry limit");
    WorkBudget work(d.maximumBuildWork);
    for(const auto* boxes:{&d.platforms,&d.obstacles})for(const auto& box:*boxes){
        if(!work.consume(1))throw std::runtime_error("Scene geometry work limit");
        if(d.localBounds.classify(box.minimum())==PointRelation::outside||d.localBounds.classify(box.maximum())==PointRelation::outside)
            throw std::invalid_argument("Box outside preview bounds");
        forBoxTriangle(box,d.origin,[&](Triangle triangle){triangles_.push_back(triangle);});
    }
    auto localBounds=d.platforms.front();
    for(const auto* boxes:{&d.platforms,&d.obstacles})for(const auto& box:*boxes)localBounds=localBounds.merged(box);
    const auto body=Aabb::fromCorners(d.spawn-d.bodyHalf,d.spawn+d.bodyHalf);
    if(!body)throw std::invalid_argument("Invalid preview body");localBounds=localBounds.merged(*body);
    const auto worldBounds=Aabb::fromCorners(localBounds.minimum()+d.origin,localBounds.maximum()+d.origin);
    if(!worldBounds)throw std::invalid_argument("Invalid preview world bounds");bounds_=*worldBounds;
    ground_=builder.build({triangles_,{d.origin,GroundUpAxis::positiveY},d.localBounds,revision},d.ground,d.groundLimits,work,memory);
    if(ground_.status!=GroundBuildStatus::built||!ground_.mesh)throw std::runtime_error("Ground preview build refused: "+std::to_string(static_cast<int>(ground_.status)));
}
} // namespace rgn::studio

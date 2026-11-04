// Original RGN code; see modules/LICENSE.
#pragma once
#include <rgn/world/ground.h>
#include <vector>

namespace rgn::studio {
struct PreviewDefinition {
    Vec3 origin,bodyHalf,spawn,goal;
    std::vector<Aabb> platforms,obstacles;
    GroundSettings ground;
    GroundBuildLimits groundLimits;
    Aabb localBounds;
    std::size_t maximumGeometryBytes;
    std::uint64_t maximumBuildWork;
};
PreviewDefinition defaultPreview();
// Development scene; geometry is owned once, never per render frame/agent.
// Geometry cap covers vector payload, excluding allocator metadata/control.
class PreviewScene {
public:
    PreviewScene(PreviewDefinition,const GroundBuilder&,SourceRevision,std::pmr::memory_resource&);
    const PreviewDefinition& definition() const noexcept{return definition_;}
    const GroundBuildResult& ground() const noexcept{return ground_;}
    std::span<const Triangle> triangles() const noexcept{return triangles_;}
    const Aabb& bounds() const noexcept{return bounds_;}
private:
    PreviewDefinition definition_;std::vector<Triangle> triangles_;
    Aabb bounds_;GroundBuildResult ground_;
};
} // namespace rgn::studio

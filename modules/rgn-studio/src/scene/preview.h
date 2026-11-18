// Original RGN code; see modules/LICENSE.
#pragma once
#include "simulation/body_boxes.h"
#include <rgn/world/ground.h>
#include <rgn/world/volume.h>
#include <vector>

namespace rgn::studio {
enum class SceneDomain {
    ground,
    volume,
    mixed
};
enum class ExternalNeighborScene {
    none,
    passage,
    conflict,
    detour,
    transitionDetour,
    signalLoss
};
enum class LocalSteeringScene {
    none,
    retarget,
    signalLoss,
    revoked
};
struct VolumeConfiguration {
    VolumeSettings settings;
    VolumeBuildLimits limits;
    std::optional<Aabb> bounds{};
};
struct SceneBuilders {
    const GroundBuilder& ground;
    const VolumeBuilder& volume;
};
enum class PreviewNavigation {
    wholeScene,
    regional
};
struct PreviewDefinition {
    Vec3 origin;
    simulation::BodyBoxes body;
    Vec3 spawn, goal;
    std::vector<Aabb> platforms, obstacles;
    GroundSettings ground;
    GroundBuildLimits groundLimits;
    Aabb localBounds;
    std::size_t maximumGeometryBytes;
    std::uint64_t maximumBuildWork;
    SceneDomain domain;
    std::optional<VolumeConfiguration> volume;
};
PreviewDefinition defaultPreview();
PreviewDefinition defaultVolumePreview();
PreviewDefinition defaultMixedPreview();
PreviewDefinition defaultExternalPreview(ExternalNeighborScene);
// Bound the retained draft before copying its geometry.
bool fitsSceneGeometry(const PreviewDefinition&) noexcept;
struct PreviewGround {
    GroundBuildStatus status;
    std::shared_ptr<const GroundMesh> mesh;
    GroundBuildStatistics statistics;
};
struct PreviewVolume {
    VolumeStatus status;
    std::shared_ptr<const Volume> volume;
    VolumeBuildStatistics statistics;
};
// Development scene; geometry is owned once, never per render frame/agent.
// Geometry cap covers vector payload, excluding allocator metadata/control.
class PreviewScene {
public:
    PreviewScene(PreviewDefinition,
                 SceneBuilders,
                 SourceRevision,
                 std::pmr::memory_resource&,
                 PreviewNavigation = PreviewNavigation::wholeScene);
    PreviewScene(PreviewScene&&) noexcept = default;
    PreviewScene& operator=(PreviewScene&&) noexcept = default;
    const PreviewDefinition& definition() const noexcept {
        return definition_;
    }
    const PreviewGround& ground() const noexcept {
        return ground_;
    }
    const PreviewVolume& volume() const noexcept {
        return volume_;
    }
    SourceRevision revision() const noexcept {
        return revision_;
    }
    std::span<const Triangle> triangles() const noexcept {
        return triangles_;
    }
    const Aabb& bounds() const noexcept {
        return bounds_;
    }

private:
    PreviewDefinition definition_;
    std::vector<Triangle> triangles_;
    Aabb bounds_;
    SourceRevision revision_;
    PreviewGround ground_;
    PreviewVolume volume_;
};
} // namespace rgn::studio

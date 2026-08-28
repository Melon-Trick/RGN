#pragma once

#include <BeyondTheStars/Navigation/NavigationData.h>

#include <functional>
#include <vector>

namespace beyond_the_stars {

class GeometryProvider {
public:
    virtual ~GeometryProvider() = default;
    virtual void forEachTriangle(const std::function<void(const Triangle&)>& visitor) const = 0;
};

class TriangleSoup final : public GeometryProvider {
public:
    TriangleSoup() = default;
    explicit TriangleSoup(std::vector<Triangle> triangles) : triangles_(std::move(triangles)) {}
    void add(Triangle triangle) { triangles_.push_back(triangle); }
    [[nodiscard]] const std::vector<Triangle>& triangles() const noexcept { return triangles_; }
    void forEachTriangle(const std::function<void(const Triangle&)>& visitor) const override;

private:
    std::vector<Triangle> triangles_;
};

class NavigationDataGenerator final {
public:
    [[nodiscard]] BuildResult generate(Aabb bounds, const GeometryProvider& geometry,
                                       BuildSettings settings = {}) const {
        return Volume::build(bounds, geometry, settings);
    }
    [[nodiscard]] BuildResult generateEmpty(Aabb bounds, BuildSettings settings = {}) const {
        return Volume::empty(bounds, settings);
    }

    struct StagedBuildResult {
        BuildResult lowResolution;
        BuildResult fullResolution;

        [[nodiscard]] explicit operator bool() const noexcept {
            return static_cast<bool>(lowResolution) &&
                   static_cast<bool>(fullResolution);
        }
    };

    [[nodiscard]] StagedBuildResult generateStaged(
        Aabb bounds, const GeometryProvider& geometry,
        BuildSettings fullResolutionSettings = {},
        float lowResolutionScale = 4.0F) const;
};

} // namespace beyond_the_stars

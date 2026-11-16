// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../../main/cpp/transport/geometry/resources.h"
#include <rgn/world/ground.h>
#include <rgn/world/planar_controls.h>
#include <array>
#include <cmath>
#include <cstring>
#include <iostream>
#include <limits>
#include <source_location>
#include <stdexcept>
#include <string_view>
namespace {
void require(bool value, std::source_location location = std::source_location::current()) {
    if (!value)
        throw std::runtime_error("geometry value line " + std::to_string(location.line()));
}
bool equal(RgnVec3 a, rgn::Vec3 b) {
    return a.x == b.x && a.y == b.y && a.z == b.z;
}
RgnVectorResult vec(uint32_t op, RgnVec3 a, RgnVec3 b = {}, double scalar = 0) {
    RgnVectorResult out{};
    require(rgnVectorEvaluate(op, a, b, scalar, &out) == rgnReady);
    return out;
}
void vectors() {
    const RgnVec3 a{3, 4, 0}, b{-2, 1, 7};
    require(vec(rgnVecFinite, a).value && vec(rgnVecLength, a).scalar == 5);
    require(equal(vec(rgnVecUnit, a).vector, {.6, .8, 0}));
    require(!vec(rgnVecUnit, {}).hasValue);
    require(equal(vec(rgnVecAdd, a, b).vector, {1, 5, 7}));
    require(equal(vec(rgnVecSubtract, a, b).vector, {5, 3, -7}));
    require(equal(vec(rgnVecMultiply, a, {}, 2).vector, {6, 8, 0}));
    require(equal(vec(rgnVecDivide, a, {}, 2).vector, {1.5, 2, 0}));
    require(vec(rgnVecDot, a, b).scalar == -2);
    require(equal(vec(rgnVecCross, a, b).vector, {28, -21, 11}));
    require(vec(rgnVecEqual, {}, {-0., 0, 0}).value);
    const auto maximum = std::numeric_limits<double>::max();
    const auto nan = std::numeric_limits<double>::quiet_NaN();
    require(std::isinf(vec(rgnVecLength, {maximum, maximum, 0}).scalar));
    const auto unit = vec(rgnVecUnit, {maximum, maximum, 0});
    require(unit.hasValue && std::isfinite(unit.vector.x) && unit.vector.x > .7);
    require(equal(vec(rgnVecUnit, {std::numeric_limits<double>::denorm_min(), 0, 0}).vector,
                  {1, 0, 0}));
    require(!vec(rgnVecFinite, {nan, 0, 0}).value && !vec(rgnVecUnit, {nan, 0, 0}).hasValue);
    require(!vec(rgnVecEqual, {nan, 0, 0}, {nan, 0, 0}).value);
    require(std::isinf(vec(rgnVecDivide, a).vector.x));
}
RgnBoundsResult box(uint32_t op,
                    const RgnBounds* a,
                    const RgnBounds* b = nullptr,
                    const RgnTriangle* triangle = nullptr,
                    RgnVec3 point = {}) {
    RgnBoundsResult out{};
    require(rgnBoundsEvaluate(op, a, b, triangle, point, &out) == rgnReady);
    return out;
}
void bounds() {
    const RgnBounds a{{0, 0, 0}, {2, 4, 6}}, touching{{2, 1, 1}, {3, 2, 2}},
        far{{3, 0, 0}, {4, 1, 1}}, reversed{{1, 0, 0}, {0, 1, 1}}, degenerate{};
    require(box(rgnBoxCorners, &a).hasValue && box(rgnBoxCorners, &degenerate).hasValue);
    require(!box(rgnBoxCorners, &reversed).hasValue);
    require(equal(box(rgnBoxCenter, &a).point, {1, 2, 3}));
    require(box(rgnBoxClassify, &a, nullptr, nullptr, {2, 4, 6}).value == rgnPointInside);
    require(box(rgnBoxClassify, &a, nullptr, nullptr, {3, 4, 6}).value == rgnPointOutside);
    require(
        box(rgnBoxClassify, &a, nullptr, nullptr, {std::numeric_limits<double>::quiet_NaN(), 0, 0})
            .value
        == rgnPointInvalid);
    require(box(rgnBoxOverlaps, &a, &touching).value && !box(rgnBoxOverlaps, &a, &far).value);
    require(equal(box(rgnBoxMerged, &a, &touching).bounds.maximum, {3, 4, 6}));
    const RgnTriangle triangle{{-3, 1, 0}, {4, -2, 1}, {0, 0, 6}};
    require(equal(box(rgnBoxTriangle, nullptr, nullptr, &triangle).bounds.minimum, {-3, -2, 0}));
    const double m = std::numeric_limits<double>::max();
    const RgnBounds large{{m / 2, 0, 0}, {m, 0, 0}};
    require(std::isfinite(box(rgnBoxCenter, &large).point.x));
}
void frames() {
    const std::array axes{rgn::GroundUpAxis::positiveX,
                          rgn::GroundUpAxis::positiveY,
                          rgn::GroundUpAxis::positiveZ,
                          rgn::GroundUpAxis::negativeX,
                          rgn::GroundUpAxis::negativeY,
                          rgn::GroundUpAxis::negativeZ};
    for (uint32_t i = 0; i < axes.size(); ++i) {
        const rgn::GroundFrame native{{1000000000000., -20, 40}, axes[i]};
        RgnVectorResult world{}, local{};
        require(rgnGroundFrameApply(
                    {native.origin.x, native.origin.y, native.origin.z}, i, {1, 2, 3}, 0, &world)
                    == rgnReady
                && world.hasValue);
        require(equal(world.vector, *native.toWorld({1, 2, 3})));
        require(rgnGroundFrameApply(
                    {native.origin.x, native.origin.y, native.origin.z}, i, world.vector, 1, &local)
                    == rgnReady
                && equal(local.vector, {1, 2, 3}));
    }
    RgnGroundMeshSettings settings{.5, .25, 1, .2, .5, 1e-5, 45, 1.3F, 12, 0, 0, 6};
    uint32_t valid{};
    require(rgnGroundSettingsValid(&settings, &valid) == rgnReady && valid);
    settings.bodyHeight = 0;
    require(rgnGroundSettingsValid(&settings, &valid) == rgnReady && !valid);
    RgnPlanarControlInput planar{};
    planar.up = {0, 1, 0};
    planar.minimumPlanarFraction = .1;
    planar.tieTolerance = .01;
    require(rgnPlanarSettingsValid(&planar, &valid) == rgnReady && valid);
    planar.up = {};
    require(rgnPlanarSettingsValid(&planar, &valid) == rgnReady && !valid);
    for (const auto axis :
         std::array<rgn::PlanarControlAxes, 4>{{{1, 1}, {-1, 0}, {3, -4}, {0, 0}}}) {
        RgnVec3 out{};
        require(rgnPlanarFrameDirection({0, 0, 1}, {1, 0, 0}, axis.longitudinal, axis.lateral, &out)
                == rgnReady);
        require(equal(out, rgn::PlanarControlFrame{{0, 0, 1}, {1, 0, 0}}.direction(axis)));
    }
}
void contracts() {
    RgnVectorResult out{};
    std::memset(&out, 0x7f, sizeof(out));
    const RgnVectorResult empty{};
    require(rgnVectorEvaluate(99, {}, {}, 0, &out) == rgnInvalid
            && std::memcmp(&out, &empty, sizeof(out)) == 0);
    require(rgnVectorEvaluate(rgnVecLength, {}, {1, 0, 0}, 0, &out) == rgnInvalid);
    require(rgnVectorEvaluate(rgnVecAdd, {}, {}, 1, &out) == rgnInvalid);
    require(rgnVectorEvaluate(rgnVecUnit, {}, {}, 0, nullptr) == rgnInvalid);
    RgnBoundsResult result{};
    result.bounds = {{0, 0, 0}, {4, 6, 8}};
    require(rgnBoundsEvaluate(rgnBoxCenter, &result.bounds, nullptr, nullptr, {}, &result)
                == rgnReady
            && equal(result.point, {2, 3, 4}));
    const RgnBounds invalid{{1, 0, 0}, {0, 0, 0}};
    require(rgnBoundsEvaluate(rgnBoxCenter, &invalid, nullptr, nullptr, {}, &result) == rgnInvalid
            && !result.hasValue);
    require(rgnBoundsEvaluate(99, nullptr, nullptr, nullptr, {}, &result) == rgnInvalid);
    require(rgnBoundsEvaluate(rgnBoxTriangle, &invalid, nullptr, nullptr, {}, &result)
            == rgnInvalid);
    require(rgnGroundFrameApply({}, 99, {}, 0, &out) == rgnInvalid);
    require(rgnGroundFrameApply({}, rgnPositiveY, {}, 2, &out) == rgnInvalid);
    require(rgnGroundFrameApply(
                {std::numeric_limits<double>::infinity(), 0, 0}, rgnPositiveY, {}, 0, &out)
                == rgnReady
            && !out.hasValue);
    uint32_t valid = 99;
    require(rgnGroundSettingsValid(nullptr, &valid) == rgnInvalid && !valid);
    require(rgnPlanarSettingsValid(nullptr, &valid) == rgnInvalid && !valid);
    RgnPlanarControlInput input{};
    input.reserved = 1;
    require(rgnPlanarSettingsValid(&input, &valid) == rgnInvalid);
    require(rgnPlanarFrameDirection({}, {}, 0, 0, nullptr) == rgnInvalid);
}
RgnStatus
freeRegion(void*, const RgnBounds*, uint32_t* region, uint64_t available, uint64_t* work) {
    if (!available)
        return rgnWorkLimit;
    *work = 1;
    *region = rgnGeometryFree;
    return rgnReady;
}
void consumers() {
    const RgnBounds candidate{{0, 0, 0}, {8, 8, 8}};
    const auto prepared = box(rgnBoxCorners, &candidate);
    const auto center = box(rgnBoxCenter, &prepared.bounds);
    RgnVolumeBuildInput input{{7, 1}, {}, prepared.bounds, 2, 0, 1 << 20, 1 << 20, 1024, 100000};
    RgnVolume* volume{};
    RgnVolumeBuildReport report{};
    require(rgnVolumeBuild(&input, freeRegion, nullptr, &volume, &report) == rgnReady && volume);
    rgn::WorkBudget work(10000);
    rgn::WorkContext context{work, *std::pmr::new_delete_resource()};
    const auto cell =
        volume->value_->locate({center.point.x, center.point.y, center.point.z}, context);
    require(cell.status == rgn::VolumeStatus::ready && cell.cell
            && cell.cell->region == rgn::VolumeRegion::free);
    require(rgnVolumeDestroy(volume) == rgnReady);
}
}
int main(int argc, char** argv) {
    try {
        require(argc == 2 && rgnAbiVersion() == rgnAbiCurrent);
        const std::string_view category{argv[1]};
        if (category == "vectors")
            vectors();
        else if (category == "bounds")
            bounds();
        else if (category == "frames")
            frames();
        else if (category == "contracts")
            contracts();
        else if (category == "consumers")
            consumers();
        else
            require(false);
        std::cout << "PASS geometry values " << category << '\n';
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

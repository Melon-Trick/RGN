#include <rgn/navigation/foundation/navigation_types.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <exception>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <utility>

#include <rgn_editor/actors/body.h>

#include "assertions.h"

namespace {
using namespace rgn_editor;
using editor_tests::require;
using rgn::Vec3;
void representation(BodyKind kind, float scale, float height, Vec3 feet) {
    const float radius = .4F * scale;
    height *= scale;
    const auto primitive = actorCollisionShape(kind, radius, height);
    const auto center = feet + Vec3{0, 0, height * .5F};
    const Vec3 extent{primitive.supportRadius({1, 0, 0}),
                      primitive.supportRadius({0, 1, 0}),
                      primitive.supportRadius({0, 0, 1})};
    const rgn::Aabb expected{center - extent, center + extent};
    const auto mesh = actorBodyGeometry(kind, feet, radius, height);
    require(!mesh.empty(), "a supported primitive has a rendered mesh");
    auto actual = mesh.front().bounds();
    for (const auto& triangle : mesh) {
        require(triangle.normal().finite() && triangle.normal().length() > .99F,
                "body surface triangles remain nondegenerate");
        actual = actual.merged(triangle.bounds());
        if (kind == BodyKind::capsule)
            for (auto point : {triangle.a, triangle.b, triangle.c}) {
                const auto delta = point - center;
                const double axial =
                    std::max(0., std::abs(double(delta.z)) - double(primitive.halfHeight));
                require(
                    std::abs(std::hypot(double(delta.x), double(delta.y), axial) - double(radius))
                        <= 1.e-5 * double(scale),
                    "capsule mesh vertices lie on the native primitive surface");
            }
    }
    const float arithmeticTolerance = 1.e-5F * scale;
    if ((actual.min - expected.min).length() > arithmeticTolerance
        || (actual.max - expected.max).length() > arithmeticTolerance)
        std::cerr << "Body kind=" << static_cast<unsigned>(kind) << " radius=" << radius
                  << " height=" << height << " mesh_z=" << actual.min.z << ',' << actual.max.z
                  << " collision_z=" << expected.min.z << ',' << expected.max.z << '\n';
    require(
        (actual.min - expected.min).length() <= arithmeticTolerance
            && (actual.max - expected.max).length() <= arithmeticTolerance,
        "rendered mesh must represent the native collision primitive, including short capsules");
    if (scale == 1 && height == .5F && feet == Vec3{})
        std::cout << "compact_extents kind=" << static_cast<unsigned>(kind)
                  << " native_z=" << expected.min.z << ',' << expected.max.z
                  << " mesh_z=" << actual.min.z << ',' << actual.max.z << '\n';
    const auto bounds = actorBounds(kind, feet, radius, height);
    require((bounds.min - expected.min).length() <= arithmeticTolerance
                && (bounds.max - expected.max).length() <= arithmeticTolerance,
            "selection and congestion bounds must enclose the same collision primitive");
    require(bounds.contains(actual.min) && bounds.contains(actual.max)
                && bounds.contains(expected.min) && bounds.contains(expected.max),
            "bounds conservatively enclose both construction orders without metric tolerance");
}
void representationCases() {
    unsigned count{};
    for (auto kind : {BodyKind::capsule, BodyKind::box})
        for (float scale : {.25F, 1.F, 4.F})
            for (float height : {.25F, .5F, .8F, 2.F, 4.F})
                for (Vec3 feet : {Vec3{}, Vec3{16, -8, 4} * scale}) {
                    representation(kind, scale, height, feet);
                    ++count;
                }
    std::cout << "body_representation_cases=" << count << '\n';
}
template <class Operation>
void refuses(Operation&& operation, unsigned& count) {
    bool refused{};
    try {
        operation();
    } catch (const std::runtime_error&) {
        refused = true;
    }
    require(refused, "invalid body data is refused before returning derived geometry");
    ++count;
}
void invalidCases() {
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const float inf = std::numeric_limits<float>::infinity();
    constexpr std::array kinds{BodyKind::capsule, BodyKind::box};
    const std::array dimensions{std::pair{0.F, 1.F},
                                std::pair{-.25F, 1.F},
                                std::pair{1.F, 0.F},
                                std::pair{1.F, -1.F},
                                std::pair{nan, 1.F},
                                std::pair{1.F, nan},
                                std::pair{inf, 1.F},
                                std::pair{1.F, inf}};
    unsigned count{};
    for (auto kind : kinds)
        for (auto [radius, height] : dimensions) {
            refuses([&] { static_cast<void>(actorCollisionShape(kind, radius, height)); }, count);
            refuses([&] { static_cast<void>(bodyClearanceRadius(kind, radius, height, true)); },
                    count);
            refuses([&] { static_cast<void>(bodyClearanceRadius(kind, radius, height, false)); },
                    count);
            refuses([&] { static_cast<void>(actorBounds(kind, {}, radius, height)); }, count);
            refuses([&] { static_cast<void>(actorBodyGeometry(kind, {}, radius, height)); }, count);
            refuses([&] { static_cast<void>(bodyEnclosingRadius(kind, radius, height, 1)); },
                    count);
        }
    // Fixed int representation; this tests an unsupported identity, not invalid storage.
    // NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange)
    const auto unknown = static_cast<BodyKind>(-1);
    refuses([&] { static_cast<void>(actorCollisionShape(unknown, .4F, 1)); }, count);
    refuses([&] { static_cast<void>(bodyClearanceRadius(unknown, .4F, 1, true)); }, count);
    refuses([&] { static_cast<void>(actorBounds(unknown, {}, .4F, 1)); }, count);
    refuses([&] { static_cast<void>(actorBodyGeometry(unknown, {}, .4F, 1)); }, count);
    for (auto feet :
         {Vec3{nan, 0, 0}, Vec3{0, inf, 0}, Vec3{0, 0, std::numeric_limits<float>::max()}}) {
        refuses(
            [&] {
                static_cast<void>(
                    actorBounds(BodyKind::box, feet, 1, std::numeric_limits<float>::max()));
            },
            count);
        refuses(
            [&] {
                static_cast<void>(
                    actorBodyGeometry(BodyKind::box, feet, 1, std::numeric_limits<float>::max()));
            },
            count);
    }
    std::cout << "body_invalid_refusals=" << count << '\n';
}
} // namespace

int main() {
    using namespace rgn_editor;
    using editor_tests::require;
    try {
        representationCases();
        invalidCases();
        for (const auto body : {BodyKind::capsule, BodyKind::box})
            for (const float height : {.5F, 2.F, 4.F}) {
                const auto mesh = actorBodyGeometry(body, {1, 2, 3}, .4F, height);
                auto bounds = mesh.front().bounds();
                for (const auto& triangle : mesh) {
                    require(triangle.normal().finite() && triangle.normal().length() > .99F,
                            "degenerate body triangle");
                    bounds = bounds.merged(triangle.bounds());
                }
                const auto expected = actorBounds(body, {1, 2, 3}, .4F, height);
                require((bounds.min - expected.min).length() < 1.e-5F
                            && (bounds.max - expected.max).length() < 1.e-5F,
                        "body differs from native agent dimensions");
            }
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}

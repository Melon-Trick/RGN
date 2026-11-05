// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/world/geometry.h>
#include <array>
#include <cmath>
#include <cstdio>
#include <limits>
#include <stdexcept>
#include <string_view>
#include <utility>

namespace {
using rgn::Aabb;
using rgn::PointRelation;
using rgn::Triangle;
using rgn::Vec3;
void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
void vectors() {
    const Vec3 a{1, 2, 3}, b{-4, 5, -6};
    require(a + b == Vec3{-3, 7, -3} && a - b == Vec3{5, -3, 9}, "vector arithmetic");
    require(a * 2 == Vec3{2, 4, 6} && a / 2 == Vec3{.5, 1, 1.5}, "scaling");
    require(rgn::dot(a, b) == -12 && rgn::cross(a, b) == Vec3{-27, -6, 13}, "products");
    require(Vec3{3, 4, 0}.length() == 5, "length");
    const auto direction = Vec3{3, 4, 0}.unit();
    require(direction && std::abs(direction->length() - 1) < 1e-14, "unit direction");
    require(!Vec3{}.unit(), "zero has no direction");
}
void admission() {
    require(Aabb::fromCorners({}, {}).has_value(), "point envelope");
    require(Aabb::fromCorners({-1, -2, 0}, {1, 2, 0}).has_value(), "flat envelope");
    for (const auto p : {Vec3{1, 0, 0}, Vec3{0, 1, 0}, Vec3{0, 0, 1}})
        require(!Aabb::fromCorners(p, {}), "inverted axis admitted");
    for (const auto invalid : {std::numeric_limits<double>::infinity(),
                               -std::numeric_limits<double>::infinity(),
                               std::numeric_limits<double>::quiet_NaN()}) {
        for (const auto p : {Vec3{invalid, 0, 0}, Vec3{0, invalid, 0}, Vec3{0, 0, invalid}}) {
            require(!p.finite() && !p.unit(), "non-finite vector");
            require(!Aabb::fromCorners(p, {}) && !Aabb::fromCorners({}, p), "non-finite bounds");
        }
    }
}
void bounds() {
    const auto a = *Aabb::fromCorners({-2, -4, -6}, {2, 4, 6});
    require(a.center() == Vec3{}, "center");
    require(a.classify({2, 4, 6}) == PointRelation::inside, "closed boundary");
    require(a.classify({0, 0, 7}) == PointRelation::outside, "outside");
    require(a.classify({std::numeric_limits<double>::quiet_NaN(), 0, 0}) == PointRelation::invalid,
            "invalid point confused with outside");
    const auto b = *Aabb::fromCorners({2, 4, 6}, {3, 8, 9});
    const auto c = *Aabb::fromCorners({4, 4, 4}, {5, 5, 5});
    require(a.overlaps(b) && b.overlaps(a) && !a.overlaps(c), "intersection/touching");
    const auto merged = a.merged(b);
    require(merged.minimum() == a.minimum() && merged.maximum() == b.maximum(), "union envelope");
    require(merged.classify(a.minimum()) == PointRelation::inside
                && merged.classify(b.maximum()) == PointRelation::inside,
            "union lost source");
}
void triangles() {
    const Triangle original{{-2, 1, 4}, {3, -5, 2}, {0, 2, -3}};
    const auto transform = [](Vec3 p) { return Vec3{-3 * p.y + 10, 2 * p.x - 5, 4 * p.z + 7}; };
    const Triangle transformed{transform(original.a), transform(original.b), transform(original.c)};
    for (const auto& t : {original, transformed, Triangle{{}, {}, {}}}) {
        const auto envelope = Aabb::fromTriangle(t);
        require(envelope.has_value(), "finite triangle envelope");
        for (const auto p : {t.a, t.b, t.c})
            require(envelope->classify(p) == PointRelation::inside, "vertex outside envelope");
    }
    const auto envelope = *Aabb::fromTriangle(transformed);
    require(envelope.minimum() == Vec3{4, -9, -5} && envelope.maximum() == Vec3{25, 1, 23},
            "transformed envelope");
    for (const auto t : {Triangle{{NAN, 0, 0}, {}, {}},
                         Triangle{{}, {0, INFINITY, 0}, {}},
                         Triangle{{}, {}, {0, 0, NAN}}})
        require(!Aabb::fromTriangle(t), "non-finite triangle");
}
void numerics() {
    const auto maximum = std::numeric_limits<double>::max();
    const auto tiny = std::numeric_limits<double>::min();
    const auto huge =
        *Aabb::fromCorners({maximum / 2, -maximum, -maximum}, {maximum, maximum, maximum});
    require(huge.center().finite() && huge.center().y == 0, "midpoint overflow");
    for (const auto v : {Vec3{maximum, maximum, maximum}, Vec3{tiny, tiny, tiny}}) {
        const auto direction = v.unit();
        require(direction && direction->finite() && std::abs(direction->length() - 1) < 1e-14,
                "normalization range");
    }
    require(std::isfinite(Vec3{maximum / 2, 0, 0}.length()), "length intermediate overflow");
    require(Vec3{tiny, 0, 0}.length() == tiny, "length intermediate underflow");
    require(!std::isfinite(Vec3{maximum, maximum, maximum}.length()), "overflow hidden");
    const Vec3 origin{1e12, -1e12, 1e12}, offset{.125, -.25, .5};
    require((origin + offset) - origin == offset, "large world detail lost");
    const auto box = *Aabb::fromCorners(origin, origin + Vec3{2, 2, 2});
    require(box.center() - origin == Vec3{1, 1, 1}, "translated center");
}
} // namespace
int main(int argc, char** argv) {
    if (argc != 2)
        return 2;
    const std::array cases{std::pair{"vectors", &vectors},
                           std::pair{"admission", &admission},
                           std::pair{"bounds", &bounds},
                           std::pair{"triangles", &triangles},
                           std::pair{"numerics", &numerics}};
    try {
        for (const auto& [name, test] : cases) {
            if (std::string_view(argv[1]) == name) {
                test();
                std::printf("PASS geometry %s\n", name);
                return 0;
            }
        }
        return 2;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}

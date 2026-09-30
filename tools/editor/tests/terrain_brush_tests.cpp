#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <vector>

#include <bts_editor/scene/terrain/terrain_brush.h>

#include "assertions.h"

namespace {
using namespace bts_editor;
using namespace beyond_the_stars;
using editor_tests::require;

std::vector<Triangle> grid(float scale) {
    const auto point = [scale](int x, int y) {
        return Vec3{static_cast<float>(x) * scale,
                    static_cast<float>(y) * scale,
                    static_cast<float>((x * x + y * y + x * y) % 7) * scale};
    };
    std::vector<Triangle> result;
    for (int y = -3; y < 3; ++y)
        for (int x = -3; x < 3; ++x) {
            result.push_back({point(x, y), point(x + 1, y), point(x + 1, y + 1)});
            result.push_back({point(x, y), point(x + 1, y + 1), point(x, y + 1)});
        }
    return result;
}

struct BrushCase {
    float scale, amount, radius;
    bool reverse;
};
std::vector<BrushCase> cases() {
    std::vector<BrushCase> result;
    for (const float scale : {.125F, 1.F, 64.F, 1024.F})
        for (const float amount : {-1.F, 0.F, .35F, 1.5F})
            for (const bool reverse : {false, true})
                for (const float radius : {.5F, 3.5F, 20.F})
                    result.push_back({scale, amount, radius, reverse});
    return result;
}
void capture(const std::vector<Triangle>& triangles,
             const std::vector<Triangle>& original,
             std::uint64_t& hash) {
    require(triangles.size() == original.size(), "brush changed topology");
    for (std::size_t i = 0; i < triangles.size(); ++i) {
        const std::array points{triangles[i].a, triangles[i].b, triangles[i].c};
        const std::array prior{original[i].a, original[i].b, original[i].c};
        for (std::size_t j = 0; j < points.size(); ++j) {
            require(points[j].finite() && points[j].x == prior[j].x && points[j].y == prior[j].y,
                    "brush changed horizontal coordinates or emitted nonfinite height");
            hash ^= std::bit_cast<std::uint32_t>(points[j].z);
            hash *= 1099511628211ULL;
        }
    }
}
void characterization() {
    for (const auto mode :
         {BrushOperation::elevate, BrushOperation::flatten, BrushOperation::smooth}) {
        std::uint64_t hash = 14695981039346656037ULL;
        for (const auto& settings : cases()) {
            auto triangles = grid(settings.scale);
            if (settings.reverse)
                std::reverse(triangles.begin(), triangles.end());
            const auto original = triangles;
            const TerrainBrush brush{
                settings.radius * settings.scale, settings.amount, 2.5F * settings.scale, mode};
            for (int gesture = 0; gesture < 3; ++gesture)
                applyTerrainBrush(
                    triangles, {.5F * settings.scale, -.5F * settings.scale, 0}, brush);
            capture(triangles, original, hash);
        }
        std::cout << hash << '\n';
    }
}

void admission() {
    const auto invalid = std::numeric_limits<float>::infinity();
    for (const auto brush : {TerrainBrush{0, 1, 0},
                             TerrainBrush{1, invalid, 0},
                             TerrainBrush{1, 1, invalid},
                             TerrainBrush{1, 1, 0, BrushOperation::count}}) {
        auto triangles = grid(1);
        const auto original = triangles;
        bool refused{};
        try {
            applyTerrainBrush(triangles, {}, brush);
        } catch (const std::runtime_error&) {
            refused = true;
        }
        require(refused, "invalid brush was accepted");
        for (std::size_t i = 0; i < triangles.size(); ++i)
            require(triangles[i].a == original[i].a && triangles[i].b == original[i].b
                        && triangles[i].c == original[i].c,
                    "invalid brush mutated geometry");
    }
}
} // namespace

int main() {
    try {
        characterization();
        admission();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}

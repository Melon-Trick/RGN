#include <beyond_the_stars/navigation/foundation/math_constants.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/test_lab/scenario.h>
#include <beyond_the_stars/test_lab/terrain.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <utility>
#include <vector>

namespace beyond_the_stars::test_lab {
namespace {

std::uint64_t mix(std::uint64_t value) noexcept {
    value += UINT64_C(0x9e3779b97f4a7c15);
    value = (value ^ (value >> 30U)) * UINT64_C(0xbf58476d1ce4e5b9);
    value = (value ^ (value >> 27U)) * UINT64_C(0x94d049bb133111eb);
    return value ^ (value >> 31U);
}

float lattice(std::int32_t x, std::int32_t y, std::uint64_t seed) noexcept {
    const auto ux = static_cast<std::uint64_t>(static_cast<std::uint32_t>(x));
    const auto uy = static_cast<std::uint64_t>(static_cast<std::uint32_t>(y));
    const std::uint64_t hash = mix(seed ^ (ux << 32U) ^ uy);
    const double unit = static_cast<double>(hash >> 11U) * (1.0 / 9007199254740992.0);
    return static_cast<float>(unit * 2.0 - 1.0);
}

float smooth(float value) noexcept {
    return value * value * value * (value * (value * 6.0F - 15.0F) + 10.0F);
}

float noise(float x, float y, std::uint64_t seed) noexcept {
    const auto ix = static_cast<std::int32_t>(std::floor(x));
    const auto iy = static_cast<std::int32_t>(std::floor(y));
    const float tx = smooth(x - static_cast<float>(ix));
    const float ty = smooth(y - static_cast<float>(iy));
    const float a = std::lerp(lattice(ix, iy, seed), lattice(ix + 1, iy, seed), tx);
    const float b = std::lerp(lattice(ix, iy + 1, seed), lattice(ix + 1, iy + 1, seed), tx);
    return std::lerp(a, b, ty);
}

Vec3 rotate(Vec3 point, Vec3 degrees) noexcept {
    const float roll = math::radians(degrees.x);
    const float pitch = math::radians(degrees.y);
    const float yaw = math::radians(degrees.z);

    const float rollCosine = std::cos(roll);
    const float rollSine = std::sin(roll);
    const Vec3 rolled{point.x,
                      point.y * rollCosine - point.z * rollSine,
                      point.y * rollSine + point.z * rollCosine};

    const float pitchCosine = std::cos(pitch);
    const float pitchSine = std::sin(pitch);
    const Vec3 pitched{rolled.x * pitchCosine + rolled.z * pitchSine,
                       rolled.y,
                       -rolled.x * pitchSine + rolled.z * pitchCosine};

    const float yawCosine = std::cos(yaw);
    const float yawSine = std::sin(yaw);
    return {pitched.x * yawCosine - pitched.y * yawSine,
            pitched.x * yawSine + pitched.y * yawCosine,
            pitched.z};
}

void addBox(std::vector<Triangle>& triangles,
            const StaticBoxSettings& box,
            float& minimumHeight,
            float& maximumHeight) {
    const Vec3 extent = box.halfExtents;
    std::array<Vec3, 8> vertices{Vec3{-extent.x, -extent.y, -extent.z},
                                 Vec3{extent.x, -extent.y, -extent.z},
                                 Vec3{extent.x, extent.y, -extent.z},
                                 Vec3{-extent.x, extent.y, -extent.z},
                                 Vec3{-extent.x, -extent.y, extent.z},
                                 Vec3{extent.x, -extent.y, extent.z},
                                 Vec3{extent.x, extent.y, extent.z},
                                 Vec3{-extent.x, extent.y, extent.z}};
    for (auto& vertex : vertices) {
        vertex = rotate(vertex, box.rotationDegrees) + box.center;
        minimumHeight = std::min(minimumHeight, vertex.z);
        maximumHeight = std::max(maximumHeight, vertex.z);
    }
    constexpr std::array<std::array<std::size_t, 3>, 12> faces{{{{0, 2, 1}},
                                                                {{0, 3, 2}},
                                                                {{4, 5, 6}},
                                                                {{4, 6, 7}},
                                                                {{0, 1, 5}},
                                                                {{0, 5, 4}},
                                                                {{3, 7, 6}},
                                                                {{3, 6, 2}},
                                                                {{0, 4, 7}},
                                                                {{0, 7, 3}},
                                                                {{1, 2, 6}},
                                                                {{1, 6, 5}}}};
    for (const auto& face : faces) {
        triangles.push_back({vertices[face[0]], vertices[face[1]], vertices[face[2]]});
    }
}

} // namespace

void appendBoxGeometry(std::vector<Triangle>& triangles, const StaticBoxSettings& box) {
    if (!box.valid())
        return;
    float minimum = std::numeric_limits<float>::infinity();
    float maximum = -minimum;
    addBox(triangles, box, minimum, maximum);
}

Terrain::Terrain(const Scenario& scenario) : settings_(scenario.terrain), seed_(scenario.seed) {
    if (!settings_.valid())
        return;
    samples_.resize(settings_.resolution * settings_.resolution);
    minimumHeight_ = std::numeric_limits<float>::infinity();
    maximumHeight_ = -std::numeric_limits<float>::infinity();
    const float half = extent() * 0.5F;
    for (std::size_t y = 0; y < settings_.resolution; ++y) {
        for (std::size_t x = 0; x < settings_.resolution; ++x) {
            const float worldX = static_cast<float>(x) * settings_.cellSize - half;
            const float worldY = static_cast<float>(y) * settings_.cellSize - half;
            float frequency = settings_.frequency;
            float amplitude = settings_.amplitude;
            float value{};
            float normalization{};
            for (std::size_t octave = 0; octave < settings_.octaves; ++octave) {
                value += noise(worldX * frequency,
                               worldY * frequency,
                               seed_ + octave * UINT64_C(0x9e3779b9))
                         * amplitude;
                normalization += amplitude;
                frequency *= 2.0F;
                amplitude *= settings_.persistence;
            }
            const float sample =
                settings_.baseHeight
                + (normalization > 0.0F ? value * settings_.amplitude / normalization : 0.0F);
            samples_[y * settings_.resolution + x] = sample;
            minimumHeight_ = std::min(minimumHeight_, sample);
            maximumHeight_ = std::max(maximumHeight_, sample);
        }
    }

    std::vector<Triangle> triangles;
    triangles.reserve((settings_.resolution - 1) * (settings_.resolution - 1) * 2);
    auto point = [&](std::size_t x, std::size_t y) {
        return Vec3{static_cast<float>(x) * settings_.cellSize - half,
                    static_cast<float>(y) * settings_.cellSize - half,
                    samples_[y * settings_.resolution + x]};
    };
    for (std::size_t y = 0; y + 1 < settings_.resolution; ++y) {
        for (std::size_t x = 0; x + 1 < settings_.resolution; ++x) {
            const Vec3 a = point(x, y);
            const Vec3 b = point(x + 1, y);
            const Vec3 c = point(x + 1, y + 1);
            const Vec3 d = point(x, y + 1);
            triangles.push_back({a, b, c});
            triangles.push_back({a, c, d});
        }
    }
    triangles.reserve(triangles.size() + settings_.staticBoxes.size() * 12U);
    for (const auto& box : settings_.staticBoxes) {
        addBox(triangles, box, minimumHeight_, maximumHeight_);
    }
    geometry_ = TriangleSoup(std::move(triangles));
}

bool Terrain::valid() const noexcept {
    return settings_.valid() && samples_.size() == settings_.resolution * settings_.resolution
           && !geometry_.triangles().empty() && std::isfinite(minimumHeight_)
           && std::isfinite(maximumHeight_);
}

std::size_t Terrain::resolution() const noexcept {
    return settings_.resolution;
}
float Terrain::cellSize() const noexcept {
    return settings_.cellSize;
}
float Terrain::extent() const noexcept {
    return static_cast<float>(settings_.resolution - 1) * settings_.cellSize;
}
float Terrain::minimumHeight() const noexcept {
    return minimumHeight_;
}
float Terrain::maximumHeight() const noexcept {
    return maximumHeight_;
}
const std::vector<float>& Terrain::samples() const noexcept {
    return samples_;
}
const TriangleSoup& Terrain::geometry() const noexcept {
    return geometry_;
}

float Terrain::height(float x, float y) const noexcept {
    if (!valid())
        return 0.0F;
    const float half = extent() * 0.5F;
    const float sampleX = std::clamp(
        (x + half) / settings_.cellSize, 0.0F, static_cast<float>(settings_.resolution - 1));
    const float sampleY = std::clamp(
        (y + half) / settings_.cellSize, 0.0F, static_cast<float>(settings_.resolution - 1));
    const auto x0 = static_cast<std::size_t>(std::floor(sampleX));
    const auto y0 = static_cast<std::size_t>(std::floor(sampleY));
    const auto x1 = std::min(x0 + 1, settings_.resolution - 1);
    const auto y1 = std::min(y0 + 1, settings_.resolution - 1);
    const float tx = sampleX - static_cast<float>(x0);
    const float ty = sampleY - static_cast<float>(y0);
    const float lower = std::lerp(
        samples_[y0 * settings_.resolution + x0], samples_[y0 * settings_.resolution + x1], tx);
    const float upper = std::lerp(
        samples_[y1 * settings_.resolution + x0], samples_[y1 * settings_.resolution + x1], tx);
    return std::lerp(lower, upper, ty);
}

} // namespace beyond_the_stars::test_lab

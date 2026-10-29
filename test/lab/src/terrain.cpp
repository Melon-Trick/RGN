#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/geometry/box.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/test_lab/terrain.h>
#include <rgn/world/geometry/triangle_soup.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <utility>
#include <vector>

namespace rgn::test_lab {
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

bool latticeCell(float coordinate, std::int32_t& cell) noexcept {
    if (!std::isfinite(coordinate))
        return false;
    const float integral = std::floor(coordinate);
    // The lattice evaluates both cell and cell+1. Compare in double: converting
    // INT32_MAX to float rounds it up to an already unrepresentable coordinate.
    if (static_cast<double>(integral) < static_cast<double>(std::numeric_limits<std::int32_t>::min())
        || static_cast<double>(integral) > static_cast<double>(std::numeric_limits<std::int32_t>::max()) - 1)
        return false;
    cell = static_cast<std::int32_t>(integral);
    return true;
}

bool noise(float x, float y, std::uint64_t seed, float& result) noexcept {
    std::int32_t ix{}, iy{};
    if (!latticeCell(x, ix) || !latticeCell(y, iy))
        return false;
    const float tx = smooth(x - static_cast<float>(ix));
    const float ty = smooth(y - static_cast<float>(iy));
    const float a = std::lerp(lattice(ix, iy, seed), lattice(ix + 1, iy, seed), tx);
    const float b = std::lerp(lattice(ix, iy + 1, seed), lattice(ix + 1, iy + 1, seed), tx);
    result = std::lerp(a, b, ty);
    return true;
}

// Pure per-cell proposal over K configured octaves: O(K) time/O(1) auxiliary
// storage, no allocation/callback/retained state. Preserve binary32 operation
// order; a refused result never enters the immutable field's admission.
bool sampleHeight(const TerrainSettings& settings, float worldX, float worldY,
                  std::uint64_t seed, float& sample) noexcept {
    float frequency = settings.frequency;
    float amplitude = settings.amplitude;
    float value{};
    float normalization{};
    for (std::size_t octave = 0; octave < settings.octaves; ++octave) {
        float wave{};
        if (!noise(worldX * frequency, worldY * frequency,
                   seed + octave * UINT64_C(0x9e3779b9), wave)
            && amplitude != 0.0F)
            return false;
        // A zero-amplitude term needs no representable lattice cell.
        // Representable terms retain their original operation order.
        value += wave * amplitude;
        normalization += amplitude;
        if (!std::isfinite(value) || !std::isfinite(normalization))
            return false;
        frequency *= 2.0F;
        amplitude *= settings.persistence;
    }
    sample =
        settings.baseHeight
        + (normalization > 0.0F ? value * settings.amplitude / normalization : 0.0F);
    return std::isfinite(sample);
}

} // namespace

struct Terrain::Data {
    TerrainSettings settings_;
    std::vector<float> samples_;
    TriangleSoup geometry_;
    float minimumHeight_{};
    float maximumHeight_{};
    bool admitted_{};

    Data() = default;
    explicit Data(const Scenario& scenario);
    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] float extent() const noexcept;
    [[nodiscard]] float height(float x, float y) const noexcept;
};

Terrain::Data::Data(const Scenario& scenario) : settings_(scenario.terrain) {
    const auto seed = scenario.seed;
    if (!settings_.valid())
        return;
    const float half = extent() * 0.5F;
    if (!std::isfinite(half))
        return;
    samples_.resize(settings_.resolution * settings_.resolution);
    minimumHeight_ = std::numeric_limits<float>::infinity();
    maximumHeight_ = -std::numeric_limits<float>::infinity();
    for (std::size_t y = 0; y < settings_.resolution; ++y) {
        for (std::size_t x = 0; x < settings_.resolution; ++x) {
            const float worldX = static_cast<float>(x) * settings_.cellSize - half;
            const float worldY = static_cast<float>(y) * settings_.cellSize - half;
            float sample{};
            if (!sampleHeight(settings_, worldX, worldY, seed, sample))
                return;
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
        geometry_detail::addBox(triangles, box, minimumHeight_, maximumHeight_);
    }
    if (!std::all_of(triangles.begin(), triangles.end(), [](const Triangle& triangle) {
            return triangle.a.finite() && triangle.b.finite() && triangle.c.finite();
        }))
        return;
    geometry_ = TriangleSoup(std::move(triangles));
    admitted_ = !geometry_.triangles().empty();
}

bool Terrain::Data::valid() const noexcept {
    // Immutable admission certificate, set only after all samples/triangles are
    // finite. For B boxes, valid() changes from O(B) validation to O(1) time and
    // auxiliary storage, with one retained bool. Construction still checks its
    // R*R samples over K octaves and T triangles: O(R*R*K+B+T) arithmetic and
    // O(R*R+B+T) retained data. Allocator/trigonometry costs and final reclamation
    // remain separate; no CPU gain claimed. Evidence: terrain-derived-inputs-20261029.
    return admitted_;
}

float Terrain::Data::extent() const noexcept {
    return static_cast<float>(settings_.resolution - 1) * settings_.cellSize;
}

float Terrain::Data::height(float x, float y) const noexcept {
    if (!valid())
        return 0.0F;
    if (!std::isfinite(x) || !std::isfinite(y))
        return std::numeric_limits<float>::quiet_NaN();
    const float half = extent() * 0.5F;
    const float sampleX = std::clamp(
        (x + half) / settings_.cellSize, 0.0F, static_cast<float>(settings_.resolution - 1));
    const float sampleY = std::clamp(
        (y + half) / settings_.cellSize, 0.0F, static_cast<float>(settings_.resolution - 1));
    if (!std::isfinite(sampleX) || !std::isfinite(sampleY))
        return std::numeric_limits<float>::quiet_NaN();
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

Terrain::Terrain(const Scenario& scenario) : data_(std::make_shared<Data>(scenario)) {}

const Terrain::Data& Terrain::data() const noexcept {
    if (data_)
        return *data_;
    // A moved-from value keeps safe empty accessors; no default geometry is
    // generated or admitted. Empty samples/mesh make this view invalid.
    static const Data empty;
    return empty;
}

bool Terrain::valid() const noexcept { return data().valid(); }
std::size_t Terrain::resolution() const noexcept { return data().settings_.resolution; }
float Terrain::cellSize() const noexcept { return data().settings_.cellSize; }
float Terrain::extent() const noexcept { return data().extent(); }
float Terrain::minimumHeight() const noexcept { return data().minimumHeight_; }
float Terrain::maximumHeight() const noexcept { return data().maximumHeight_; }
const std::vector<float>& Terrain::samples() const noexcept { return data().samples_; }
const TriangleSoup& Terrain::geometry() const noexcept { return data().geometry_; }
float Terrain::height(float x, float y) const noexcept { return data().height(x, y); }

} // namespace rgn::test_lab

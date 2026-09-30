#pragma once

#include <beyond_the_stars/test_lab/scenario.h>
#include <beyond_the_stars/test_lab/geometry/box.h> // IWYU pragma: export
#include <beyond_the_stars/world/geometry/triangle_soup.h>

#include <cstddef>
#include <vector>

namespace beyond_the_stars::test_lab {

class Terrain final {
public:
    explicit Terrain(const Scenario& scenario);

    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] std::size_t resolution() const noexcept;
    [[nodiscard]] float cellSize() const noexcept;
    [[nodiscard]] float extent() const noexcept;
    [[nodiscard]] float minimumHeight() const noexcept;
    [[nodiscard]] float maximumHeight() const noexcept;
    [[nodiscard]] float height(float x, float y) const noexcept;
    [[nodiscard]] const std::vector<float>& samples() const noexcept;
    [[nodiscard]] const TriangleSoup& geometry() const noexcept;

private:
    TerrainSettings settings_;
    std::uint64_t seed_{};
    std::vector<float> samples_;
    TriangleSoup geometry_;
    float minimumHeight_{};
    float maximumHeight_{};
};

} // namespace beyond_the_stars::test_lab

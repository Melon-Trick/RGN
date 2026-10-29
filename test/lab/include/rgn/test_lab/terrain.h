#pragma once

#include <rgn/test_lab/geometry/box.h> // IWYU pragma: export
#include <rgn/test_lab/scenario.h>
#include <rgn/world/geometry/triangle_soup.h>

#include <cstddef>
#include <memory>
#include <vector>

namespace rgn::test_lab {

class Terrain final {
public:
    explicit Terrain(const Scenario& scenario);

    // Value views pin one immutable backing. For S samples, T triangles and B
    // static boxes, copies/transfers take O(1) time and handle storage instead
    // of deep-copying O(S+T+B) data. Moves transfer the pin; a moved-from view
    // is empty/invalid with unspecified metadata and may be reassigned.
    // Reference-count contention and final O(S+T+B) reclamation are separate;
    // construction/query costs are unchanged. No measured CPU gain claimed.
    Terrain(const Terrain&) noexcept = default;
    Terrain& operator=(const Terrain&) noexcept = default;
    Terrain(Terrain&&) noexcept = default;
    Terrain& operator=(Terrain&&) noexcept = default;
    ~Terrain() = default;

    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] std::size_t resolution() const noexcept;
    [[nodiscard]] float cellSize() const noexcept;
    [[nodiscard]] float extent() const noexcept;
    [[nodiscard]] float minimumHeight() const noexcept;
    [[nodiscard]] float maximumHeight() const noexcept;
    // Finite queries clamp to the grid. Nonfinite/unrepresentable query
    // coordinates return NaN; an invalid terrain retains its legacy zero result.
    [[nodiscard]] float height(float x, float y) const noexcept;
    [[nodiscard]] const std::vector<float>& samples() const noexcept;
    [[nodiscard]] const TriangleSoup& geometry() const noexcept;

private:
    struct Data;
    [[nodiscard]] const Data& data() const noexcept;
    std::shared_ptr<const Data> data_;
};

} // namespace rgn::test_lab

#pragma once
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_options.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <vector>

namespace beyond_the_stars {
enum class NavigationFormationShape : std::uint32_t {
    line,
    column,
    grid,
    wedge,
    circle,
    custom
};
struct NavigationFormationSettings {
    std::size_t maximumAgents{configuration::defaults::pathfinding::formation::maximumAgents};
    std::size_t maximumSlots{configuration::defaults::pathfinding::formation::maximumSlots};
    std::size_t maximumEvaluations{
        configuration::defaults::pathfinding::formation::maximumEvaluations};
    NavigationFormationShape shape{static_cast<NavigationFormationShape>(
        configuration::defaults::pathfinding::formation::shape)};
    std::size_t columns{configuration::defaults::pathfinding::formation::columns};
    float spacing{configuration::defaults::pathfinding::formation::spacing};
    float corridorWidth{configuration::defaults::pathfinding::formation::corridorWidth};
    float clearanceMargin{configuration::defaults::pathfinding::formation::clearanceMargin};
    double switchPenalty{configuration::defaults::pathfinding::formation::switchPenalty};
    std::size_t maximumAssignments{
        configuration::defaults::pathfinding::formation::maximumAssignments};
    NavigationFormationSettings& assignments(std::size_t value) noexcept {
        maximumAssignments = value;
        return *this;
    }
    NavigationFormationSettings& agents(std::size_t value) noexcept {
        maximumAgents = value;
        return *this;
    }
    NavigationFormationSettings& slots(std::size_t value) noexcept {
        maximumSlots = value;
        return *this;
    }
    NavigationFormationSettings& evaluations(std::size_t value) noexcept {
        maximumEvaluations = value;
        return *this;
    }
    NavigationFormationSettings& layout(NavigationFormationShape value) noexcept {
        shape = value;
        return *this;
    }
    NavigationFormationSettings& gridColumns(std::size_t value) noexcept {
        columns = value;
        return *this;
    }
    NavigationFormationSettings& separation(float value) noexcept {
        spacing = value;
        return *this;
    }
    NavigationFormationSettings& passageWidth(float value) noexcept {
        corridorWidth = value;
        return *this;
    }
    NavigationFormationSettings& bodyMargin(float value) noexcept {
        clearanceMargin = value;
        return *this;
    }
    NavigationFormationSettings& reassignmentCost(double value) noexcept {
        switchPenalty = value;
        return *this;
    }
    [[nodiscard]] bool valid() const noexcept;
};
struct NavigationFormationAgent {
    std::uint64_t id{};
    Vec3 position{};
    float radius{};
    float maximumSpeed{};
    std::uint64_t previousSlot{};
    NavigationFormationAgent& identity(std::uint64_t value) noexcept {
        id = value;
        return *this;
    }
    NavigationFormationAgent& at(Vec3 value) noexcept {
        position = value;
        return *this;
    }
    NavigationFormationAgent& bodyRadius(float value) noexcept {
        radius = value;
        return *this;
    }
    NavigationFormationAgent& speed(float value) noexcept {
        maximumSpeed = value;
        return *this;
    }
    NavigationFormationAgent& retainSlot(std::uint64_t value) noexcept {
        previousSlot = value;
        return *this;
    }
    [[nodiscard]] bool valid() const noexcept {
        return id && position.finite() && std::isfinite(radius) && radius >= 0
               && std::isfinite(maximumSpeed) && maximumSpeed > 0;
    }
};
struct NavigationFormationSlot {
    std::uint64_t id{};
    Vec3 position{};
    float clearance{};
    NavigationFormationSlot& identity(std::uint64_t value) noexcept {
        id = value;
        return *this;
    }
    NavigationFormationSlot& at(Vec3 value) noexcept {
        position = value;
        return *this;
    }
    NavigationFormationSlot& bodyClearance(float value) noexcept {
        clearance = value;
        return *this;
    }
    [[nodiscard]] bool valid() const noexcept {
        return id && position.finite() && std::isfinite(clearance) && clearance >= 0;
    }
};
struct NavigationFormationAssignment {
    std::uint64_t agent{}, slot{};
    Vec3 position{};
    double cost{};
};
struct NavigationFormationResult {
    PathStatus status{PathStatus::invalidRequest};
    NavigationFormationShape shape{NavigationFormationShape::grid};
    std::size_t columns{}, evaluations{};
    bool narrowed{};
    double totalCost{};
    std::vector<NavigationFormationAssignment> assignments;
};
struct NavigationFormationLayout {
    PathStatus status{PathStatus::invalidRequest};
    NavigationFormationShape shape{NavigationFormationShape::grid};
    std::size_t columns{}, evaluations{};
    bool narrowed{};
    std::vector<NavigationFormationSlot> slots;
};
/// Generate candidate targets before querying terrain-dependent costs. Radius is the largest
/// reserved body radius in the group. This is geometry only, not an accessibility certificate.
/// Custom targets are already supplied by the host and are not generated by this operation.
[[nodiscard]] NavigationFormationLayout
generateFormationLayout(std::size_t count,
                        float radius,
                        const NavigationTransform& frame,
                        const NavigationFormationSettings& settings = {},
                        const QueryControl& execution = {});
/// Bounded formation target assignment. Capacity spheres of custom slots must be disjoint.
/// Generated layouts may narrow to a grid/column; actual paths require domain routing.
class NavigationFormation final {
public:
    explicit NavigationFormation(NavigationFormationSettings settings = {});
    ~NavigationFormation();
    NavigationFormation(const NavigationFormation&) = delete;
    NavigationFormation& operator=(const NavigationFormation&) = delete;
    NavigationFormation(NavigationFormation&&) = delete;
    NavigationFormation& operator=(NavigationFormation&&) = delete;
    bool frame(NavigationTransform value);
    bool add(NavigationFormationAgent value);
    bool slots(std::span<const NavigationFormationSlot> values);
    /// Optional row-major agent/slot costs. Positive infinity forbids a pairing.
    bool costs(std::span<const double> values);
    bool execute(double timeoutSeconds = 0);
    /// Advance to the next distinct matching in nondecreasing cost order. The initial
    /// deadline, cancellation flag and total evaluation budget cover the entire sequence.
    /// Exhaustion reports noPath; hitting a quota reports budgetExceeded, never completeness.
    bool next();
    /// May overlap execution; other operations/destruction must be serialized.
    void cancel() noexcept;
    [[nodiscard]] const NavigationFormationResult* result() const noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
} // namespace beyond_the_stars

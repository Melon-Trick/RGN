#pragma once

#include <rgn/navigation/foundation/navigation_types.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace rgn {
/// A selectable geometric proposal family. It does not plan or publish a route.
enum class NavigationArrivalLayoutAlgorithm : std::uint32_t {
    tangentGrid = 0
};
enum class NavigationArrivalLayoutStatus : std::uint32_t {
    success,
    unavailable,
    invalidInput,
    unsupportedAlgorithm
};
/// World-space host origins, occupied sphere and requested arrival/waypoint precision.
/// The caller owns the observations and certifies actual terrain/body capabilities.
struct NavigationArrivalLayoutParticipant {
    Vec3 start, goal, centerOffset;
    float radius{};
    Vec3 up{};
    float arrivalTolerance{}, waypointTolerance{};
};
struct NavigationArrivalSubset {
    Vec3 position;
    float tolerance{};
};
/// Read-only synchronous observation port. Neither the reader nor its data is retained.
/// Reads must refer to one immutable snapshot, remain valid for the call and not throw.
/// nullopt refuses an unreadable record. Readers must not call back into the same owner.
/// The span adapter and host/transport readers use the same allocation-free kernel.
class NavigationArrivalParticipants final {
public:
    using Reader = std::optional<NavigationArrivalLayoutParticipant> (*)(const void*,
                                                                         std::size_t) noexcept;
    NavigationArrivalParticipants() = default;
    NavigationArrivalParticipants(const void* data, std::size_t count, Reader reader) noexcept
        : data_(data), count_(count), reader_(reader) {}
    NavigationArrivalParticipants(
        std::span<const NavigationArrivalLayoutParticipant> values) noexcept
        : NavigationArrivalParticipants(values.data(), values.size(), &readSpan) {}
    [[nodiscard]] std::size_t size() const noexcept {
        return count_;
    }
    [[nodiscard]] std::optional<NavigationArrivalLayoutParticipant>
    at(std::size_t index) const noexcept {
        return data_ && reader_ && index < count_ ? reader_(data_, index) : std::nullopt;
    }

private:
    static std::optional<NavigationArrivalLayoutParticipant> readSpan(const void* data,
                                                                      std::size_t index) noexcept {
        return static_cast<const NavigationArrivalLayoutParticipant*>(data)[index];
    }
    const void* data_{};
    std::size_t count_{};
    Reader reader_{};
};
struct NavigationArrivalLayoutResult {
    NavigationArrivalLayoutStatus status{NavigationArrivalLayoutStatus::invalidInput};
    std::optional<NavigationArrivalSubset> subset;
};
/** @par Strategy contract
 * Built-ins are selected centrally by algorithm identity; host readers supply immutable
 * observations. Every implementation returns only contained geometric subsets, has no retained
 * state/allocation, and shares validation/refusal semantics. The tangent grid costs O(n) reads and
 * O(1) stack space. Independent calls are reentrant; reader ownership, lifetime and no-throw
 * behavior belong to the host. Extending the catalog requires C++/C/Java identities and the same
 * behavioral/transport regressions. Route generation, projected-region checks, body/dynamics
 * certification and publication stay outside this strategy contract. A finite proposal family is
 * not a complete packing or navigation solver.
 */
/// Propose a subset for one participant without allocating, retaining inputs or changing state.
/// All controls are required: the owning public configuration supplies option count and margin.
/// Positive option indices are below maximumOptions; zero belongs to the owner's original route.
/// A successful subset fits the requested region. Routing, projected-region containment, physical
/// separation and atomic publication remain the owner's responsibility. A finite proposal family
/// can refuse a feasible packing; success does not guarantee eventual arrival.
[[nodiscard]] NavigationArrivalLayoutResult
proposeNavigationArrivalRegion(NavigationArrivalLayoutAlgorithm algorithm,
                               NavigationArrivalParticipants participants,
                               std::size_t self,
                               std::size_t option,
                               std::size_t maximumOptions,
                               float margin) noexcept;
} // namespace rgn

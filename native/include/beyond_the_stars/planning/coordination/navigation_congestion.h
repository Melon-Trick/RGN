#pragma once

#include <beyond_the_stars/navigation/configuration/navigation_defaults.h>
#include <beyond_the_stars/planning/core/navigation_query_policy.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <atomic>
#include <cstddef>
#include <memory>
#include <shared_mutex>
#include <span>
#include <vector>

namespace beyond_the_stars {
enum class CongestionScope : std::uint32_t {
    provider,
    world
};
struct NavigationCongestionSettings {
    std::size_t maximumObservations{
        configuration::defaults::pathfinding::congestion::maximumObservations};
    double halfLifeSeconds{configuration::defaults::pathfinding::congestion::halfLifeSeconds};
    double expirySeconds{configuration::defaults::pathfinding::congestion::expirySeconds};
    float blendFactor{configuration::defaults::pathfinding::congestion::blendFactor};
    float deadband{configuration::defaults::pathfinding::congestion::deadband};
    float maximumPenalty{configuration::defaults::pathfinding::congestion::maximumPenalty};
    CongestionScope scope{
        static_cast<CongestionScope>(configuration::defaults::pathfinding::congestion::scope)};
    NavigationCongestionSettings& appliesTo(CongestionScope value) noexcept {
        scope = value;
        return *this;
    }
    NavigationCongestionSettings& capacity(std::size_t value) noexcept {
        maximumObservations = value;
        return *this;
    }
    NavigationCongestionSettings& halfLife(double value) noexcept {
        halfLifeSeconds = value;
        return *this;
    }
    NavigationCongestionSettings& expiry(double value) noexcept {
        expirySeconds = value;
        return *this;
    }
    NavigationCongestionSettings& blend(float value) noexcept {
        blendFactor = value;
        return *this;
    }
    NavigationCongestionSettings& hysteresis(float value) noexcept {
        deadband = value;
        return *this;
    }
    NavigationCongestionSettings& penalty(float value) noexcept {
        maximumPenalty = value;
        return *this;
    }
    [[nodiscard]] bool valid() const noexcept;
};

/// An application-defined spatial region, independent of navmesh/voxel identifiers.
/// Pressure is a nonnegative cost per world unit. Use stable IDs for repeated observations.
struct NavigationCongestionObservation {
    std::uint64_t id{};
    Aabb bounds{};
    float pressure{};
    double seconds{};
};

/// Cost observations do not block geometry and do not replace local avoidance.
/// Updates are synchronized; unchanged captures share an immutable query/cache identity.
/// Provider scope matches one publication stamp. World scope spans providers in the same
/// fixed world frame; advance() must receive the host world's identity/generation on mutation.
/// Changing that stamp invalidates all earlier world-scoped policies, even already retained ones.
class NavigationCongestion final {
public:
    explicit NavigationCongestion(NavigationCongestionSettings settings = {});
    [[nodiscard]] CongestionScope scope() const noexcept {
        return settings_.scope;
    }
    /// Monotonic time. A different provider stamp invalidates observations atomically.
    [[nodiscard]] bool advance(TrajectoryConstraintStamp stamp, double seconds);
    /// EWMA + deadband bound changes to repeated observations; expiry prevents ghost traffic.
    /// An older observation or an exhausted capacity is refused without dropping an entry.
    [[nodiscard]] bool observe(std::uint64_t id, Aabb bounds, float pressure);
    /// Atomically replaces a complete body/region observation frame. Missing identities disappear
    /// immediately; repeated identities retain EWMA/deadband filtering. All timestamps must equal
    /// seconds. Invalid, duplicate or oversized inputs preserve the clock, stamp and old capture.
    [[nodiscard]] bool collect(TrajectoryConstraintStamp stamp,
                               double seconds,
                               std::span<const NavigationCongestionObservation> observations);
    [[nodiscard]] std::shared_ptr<const NavigationQueryPolicy>
    capture(std::shared_ptr<const NavigationQueryPolicy> base = {}) const;
    [[nodiscard]] std::vector<NavigationCongestionObservation> observations() const;
    /// Tests the current observation set without allocating a copy.
    [[nodiscard]] bool empty() const;

private:
    void invalidateCapture() const noexcept;
    NavigationCongestionSettings settings_;
    mutable std::shared_mutex mutex_;
    TrajectoryConstraintStamp stamp_;
    double seconds_{};
    std::vector<NavigationCongestionObservation> observations_;
    std::shared_ptr<std::atomic_uint64_t> epoch_{std::make_shared<std::atomic_uint64_t>(0)};
    // One weak cache entry bounds metadata and avoids owning cycles through a host policy.
    // cachedBase_ is compared only while cachedPolicy_ is retained (it owns that base).
    mutable std::weak_ptr<const NavigationQueryPolicy> cachedPolicy_;
    mutable const NavigationQueryPolicy* cachedBase_{};
    // A capture without a host base cannot form an owning cycle. Keep it across sequential
    // Engine queries, which do not otherwise retain their policy after planning completes.
    mutable std::shared_ptr<const NavigationQueryPolicy> ownedCapture_;
};
} // namespace beyond_the_stars

#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/coordination/navigation_congestion.h>
#include <beyond_the_stars/planning/core/navigation_query_policy.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <limits>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace beyond_the_stars {
namespace {
class CongestionPolicy final : public NavigationQueryPolicy {
public:
    CongestionPolicy(TrajectoryConstraintStamp stamp,
                     std::vector<NavigationCongestionObservation> observations,
                     std::shared_ptr<const NavigationQueryPolicy> base,
                     std::shared_ptr<const std::atomic_uint64_t> epoch)
        : stamp_(stamp), observations_(std::move(observations)), base_(std::move(base)),
          epoch_(std::move(epoch)), capturedEpoch_(epoch_ ? epoch_->load() : 0) {}
    QueryPolicyOperations operations() const noexcept override {
        return queryPolicyOperation(QueryPolicyOperation::traversalCost)
               | (base_ ? base_->operations() : 0U);
    }
    float evaluate(const QueryPolicyContext& context) const override {
        const bool current = epoch_ ? epoch_->load() == capturedEpoch_
                                    : context.domain == stamp_.domain
                                          && context.source == stamp_.source
                                          && context.revision == stamp_.revision;
        if (!current || context.referenceFrame != 0 || context.frameRevision != 0)
            return std::numeric_limits<float>::quiet_NaN();
        const float value =
            base_ && (base_->operations() & queryPolicyOperation(context.operation)) != 0
                ? base_->evaluate(context)
                : context.defaultValue;
        if (context.operation != QueryPolicyOperation::traversalCost || !std::isfinite(value)
            || value < 0)
            return value;
        const double length = static_cast<double>(distance(context.from, context.to));
        double cost = static_cast<double>(value);
        for (const auto& observation : observations_) {
            const auto interval =
                intersectSegmentAabb(context.from, context.to, observation.bounds);
            if (interval.hit)
                cost += length * static_cast<double>(interval.exit - interval.entry)
                        * static_cast<double>(observation.pressure);
        }
        // Overflow is an explicit invalid policy result, never a cheap edge.
        return cost <= static_cast<double>(std::numeric_limits<float>::max())
                   ? static_cast<float>(cost)
                   : std::numeric_limits<float>::quiet_NaN();
    }

private:
    TrajectoryConstraintStamp stamp_;
    std::vector<NavigationCongestionObservation> observations_;
    std::shared_ptr<const NavigationQueryPolicy> base_;
    std::shared_ptr<const std::atomic_uint64_t> epoch_;
    std::uint64_t capturedEpoch_{};
};
float decayed(const NavigationCongestionObservation& observation,
              double now,
              const NavigationCongestionSettings& settings) {
    return static_cast<float>(static_cast<double>(observation.pressure)
                              * std::exp2(-(now - observation.seconds) / settings.halfLifeSeconds));
}
} // namespace
bool NavigationCongestionSettings::valid() const noexcept {
    return maximumObservations > 0 && std::isfinite(halfLifeSeconds) && halfLifeSeconds > 0
           && std::isfinite(expirySeconds) && expirySeconds > 0 && std::isfinite(blendFactor)
           && blendFactor > 0 && blendFactor <= 1 && std::isfinite(deadband) && deadband >= 0
           && std::isfinite(maximumPenalty) && maximumPenalty >= 0
           && (scope == CongestionScope::provider || scope == CongestionScope::world);
}
NavigationCongestion::NavigationCongestion(NavigationCongestionSettings settings)
    : settings_(settings) {
    if (!settings.valid())
        throw std::invalid_argument("invalid congestion settings");
}
void NavigationCongestion::invalidateCapture() const noexcept {
    cachedPolicy_.reset();
    ownedCapture_.reset();
}
bool NavigationCongestion::advance(TrajectoryConstraintStamp stamp, double seconds) {
    std::unique_lock lock(mutex_);
    if (!stamp.domain.valid() || !std::isfinite(seconds) || seconds < seconds_)
        return false;
    if (stamp.domain == stamp_.domain && stamp.source == stamp_.source
        && stamp.revision < stamp_.revision)
        return false;
    if (stamp_ != stamp) {
        if (epoch_->load() == std::numeric_limits<std::uint64_t>::max())
            return false;
        ++*epoch_;
        observations_.clear();
        invalidateCapture();
    }
    if (seconds != seconds_ && !observations_.empty())
        invalidateCapture();
    stamp_ = stamp;
    seconds_ = seconds;
    std::erase_if(observations_, [&](const auto& observation) {
        return seconds - observation.seconds >= settings_.expirySeconds;
    });
    return true;
}
bool NavigationCongestion::observe(std::uint64_t id, Aabb bounds, float pressure) {
    std::unique_lock lock(mutex_);
    if (!stamp_.domain.valid() || id == 0 || !bounds.valid() || !std::isfinite(pressure)
        || pressure < 0)
        return false;
    pressure = std::min(pressure, settings_.maximumPenalty);
    const auto found = std::lower_bound(
        observations_.begin(), observations_.end(), id, [](const auto& observation, auto value) {
            return observation.id < value;
        });
    if (found != observations_.end() && found->id == id) {
        const float previous = decayed(*found, seconds_, settings_);
        if (std::abs(pressure - previous) <= settings_.deadband)
            pressure = previous;
        else
            pressure = std::lerp(previous, pressure, settings_.blendFactor);
        if (found->bounds.min == bounds.min && found->bounds.max == bounds.max
            && found->pressure == pressure && found->seconds == seconds_)
            return true;
        *found = {id, bounds, pressure, seconds_};
    } else {
        if (observations_.size() >= settings_.maximumObservations)
            return false;
        observations_.insert(found, {id, bounds, pressure, seconds_});
    }
    invalidateCapture();
    return true;
}
bool NavigationCongestion::collect(TrajectoryConstraintStamp stamp,
                                   double seconds,
                                   std::span<const NavigationCongestionObservation> observations) {
    if (observations.size() > settings_.maximumObservations || !stamp.domain.valid()
        || !std::isfinite(seconds))
        return false;
    // Prepare and validate outside the publication lock. Rejection cannot partially update traffic.
    std::vector<NavigationCongestionObservation> prepared(observations.begin(), observations.end());
    std::ranges::sort(prepared, {}, &NavigationCongestionObservation::id);
    std::uint64_t previousId{};
    for (const auto& observation : prepared) {
        if (observation.id == 0 || observation.id == previousId || !observation.bounds.valid()
            || !std::isfinite(observation.pressure) || observation.pressure < 0
            || observation.seconds != seconds)
            return false;
        previousId = observation.id;
    }
    std::unique_lock lock(mutex_);
    if (seconds < seconds_
        || (stamp.domain == stamp_.domain && stamp.source == stamp_.source
            && stamp.revision < stamp_.revision)
        || (stamp != stamp_ && epoch_->load() == std::numeric_limits<std::uint64_t>::max()))
        return false;
    auto previous = observations_.begin();
    for (auto& observation : prepared) {
        observation.pressure = std::min(observation.pressure, settings_.maximumPenalty);
        while (previous != observations_.end() && previous->id < observation.id)
            ++previous;
        if (stamp == stamp_ && previous != observations_.end() && previous->id == observation.id
            && seconds - previous->seconds < settings_.expirySeconds) {
            const float pressure = decayed(*previous, seconds, settings_);
            observation.pressure =
                std::abs(observation.pressure - pressure) <= settings_.deadband
                    ? pressure
                    : std::lerp(pressure, observation.pressure, settings_.blendFactor);
        }
    }
    if (stamp != stamp_)
        ++*epoch_;
    observations_.swap(prepared);
    stamp_ = stamp;
    seconds_ = seconds;
    invalidateCapture();
    return true;
}
std::shared_ptr<const NavigationQueryPolicy>
NavigationCongestion::capture(std::shared_ptr<const NavigationQueryPolicy> base) const {
    {
        std::shared_lock lock(mutex_);
        if (auto cached = cachedPolicy_.lock(); cached && cachedBase_ == base.get())
            return cached;
    }
    std::unique_lock lock(mutex_);
    if (!stamp_.domain.valid())
        return {};
    if (auto cached = cachedPolicy_.lock(); cached && cachedBase_ == base.get())
        return cached;
    auto copy = observations_;
    for (auto& item : copy)
        item.pressure = decayed(item, seconds_, settings_);
    const auto* baseIdentity = base.get();
    auto result = std::make_shared<CongestionPolicy>(
        stamp_,
        std::move(copy),
        std::move(base),
        settings_.scope == CongestionScope::world ? epoch_ : nullptr);
    cachedBase_ = baseIdentity;
    cachedPolicy_ = result;
    ownedCapture_ = baseIdentity ? nullptr : result;
    return result;
}
std::vector<NavigationCongestionObservation> NavigationCongestion::observations() const {
    std::shared_lock lock(mutex_);
    auto copy = observations_;
    for (auto& item : copy)
        item.pressure = decayed(item, seconds_, settings_);
    return copy;
}
bool NavigationCongestion::empty() const {
    std::shared_lock lock(mutex_);
    return observations_.empty();
}
} // namespace beyond_the_stars

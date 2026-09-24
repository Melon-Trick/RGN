#include <beyond_the_stars/planning/coordination/continuous_reservation_collision.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <limits>
#include <mutex>
#include <optional>
#include <shared_mutex>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace beyond_the_stars {
namespace {
bool validPoints(std::span<const NavigationTimedPoint> points, double now) {
    if (points.size() < 2 || points.front().seconds < now)
        return false;
    for (std::size_t i = 0; i < points.size(); ++i)
        if (!points[i].position.finite() || !std::isfinite(points[i].seconds)
            || (i > 0 && points[i].seconds <= points[i - 1].seconds))
            return false;
    return true;
}
} // namespace
NavigationReservations::NavigationReservations(NavigationReservationSettings settings)
    : settings_(settings) {
    if (!settings.valid())
        throw std::invalid_argument("invalid reservation budgets");
}
ReservationStatus NavigationReservations::advance(std::uint64_t revision, double seconds) {
    std::unique_lock lock(mutex_);
    if (revision == 0 || !std::isfinite(seconds) || seconds < seconds_)
        return ReservationStatus::invalidRequest;
    if (revision < revision_)
        return ReservationStatus::stale;
    if (revision != revision_) {
        reservations_.clear();
        pointCount_ = 0;
    }
    revision_ = revision;
    seconds_ = seconds;
    for (auto i = reservations_.begin(); i != reservations_.end();) {
        if (i->second.points.back().seconds <= seconds) {
            pointCount_ -= i->second.points.size();
            i = reservations_.erase(i);
        } else {
            ++i;
        }
    }
    return ReservationStatus::success;
}
NavigationReservationConflict
NavigationReservations::checkLocked(std::uint64_t revision,
                                    std::uint64_t agent,
                                    float radius,
                                    std::span<const NavigationTimedPoint> points) const {
    if (revision == 0 || revision != revision_)
        return {ReservationStatus::stale};
    if (points.size() > settings_.maximumPoints)
        return {ReservationStatus::budgetExceeded};
    if (agent == 0 || !std::isfinite(radius) || radius < 0 || !validPoints(points, seconds_))
        return {ReservationStatus::invalidRequest};
    const auto previous = reservations_.find(agent);
    const auto retained =
        pointCount_ - (previous == reservations_.end() ? 0 : previous->second.points.size());
    if ((previous == reservations_.end() && reservations_.size() >= settings_.maximumAgents)
        || points.size() > settings_.maximumPoints - retained)
        return {ReservationStatus::budgetExceeded};
    NavigationReservationConflict result;
    result.seconds = std::numeric_limits<double>::infinity();
    for (const auto& [id, other] : reservations_) {
        if (id == agent)
            continue;
        std::size_t i = 0, j = 0;
        while (i + 1 < points.size() && j + 1 < other.points.size()) {
            const auto time = coordination_detail::firstConflict(
                points[i],
                points[i + 1],
                other.points[j],
                other.points[j + 1],
                static_cast<double>(radius) + static_cast<double>(other.radius));
            if (time && *time < result.seconds)
                result = {ReservationStatus::conflict, id, *time};
            if (points[i + 1].seconds < other.points[j + 1].seconds)
                ++i;
            else
                ++j;
        }
    }
    if (result.status == ReservationStatus::success)
        result.seconds = 0;
    return result;
}
NavigationReservationConflict
NavigationReservations::check(std::uint64_t revision,
                              std::uint64_t agent,
                              float radius,
                              std::span<const NavigationTimedPoint> points) const {
    std::shared_lock lock(mutex_);
    return checkLocked(revision, agent, radius, points);
}
NavigationReservationConflict
NavigationReservations::reserve(std::uint64_t revision,
                                std::uint64_t agent,
                                float radius,
                                std::span<const NavigationTimedPoint> points) {
    std::unique_lock lock(mutex_);
    const auto result = checkLocked(revision, agent, radius, points);
    if (result.status != ReservationStatus::success)
        return result;
    commitLocked(agent, radius, points);
    return result;
}
void NavigationReservations::commitLocked(std::uint64_t agent,
                                          float radius,
                                          std::span<const NavigationTimedPoint> points) {
    Reservation replacement{radius, {points.begin(), points.end()}};
    const auto previous = reservations_.find(agent);
    if (previous == reservations_.end()) {
        reservations_.emplace(agent, std::move(replacement));
    } else {
        pointCount_ -= previous->second.points.size();
        previous->second = std::move(replacement);
    }
    pointCount_ += points.size();
}
NavigationReservationConflict
NavigationReservations::reserveAll(std::uint64_t revision,
                                   std::span<const NavigationReservationRequest> requests) {
    std::unique_lock lock(mutex_);
    NavigationReservations candidate(settings_);
    const auto prepared = prepareBatchLocked(revision, requests, candidate);
    if (prepared.status != ReservationStatus::success || requests.empty())
        return prepared;
    for (const auto& request : requests) {
        const auto result =
            candidate.checkLocked(revision, request.agent, request.radius, request.points);
        if (result.status != ReservationStatus::success)
            return result;
        candidate.commitLocked(request.agent, request.radius, request.points);
    }
    reservations_.swap(candidate.reservations_);
    pointCount_ = candidate.pointCount_;
    return {};
}
NavigationReservationConflict
NavigationReservations::prepareBatchLocked(std::uint64_t revision,
                                           std::span<const NavigationReservationRequest> requests,
                                           NavigationReservations& candidate) const {
    if (revision == 0 || revision != revision_)
        return {ReservationStatus::stale};
    if (requests.size() > settings_.maximumAgents)
        return {ReservationStatus::budgetExceeded};
    if (requests.empty())
        return {};
    std::vector<std::uint64_t> identities;
    identities.reserve(requests.size());
    std::size_t points{};
    for (const auto& request : requests) {
        if (request.points.size() > settings_.maximumPoints - points)
            return {ReservationStatus::budgetExceeded};
        if (request.agent == 0 || !std::isfinite(request.radius) || request.radius < 0
            || !validPoints(request.points, seconds_))
            return {ReservationStatus::invalidRequest};
        points += request.points.size();
        identities.push_back(request.agent);
    }
    std::ranges::sort(identities);
    if (std::adjacent_find(identities.begin(), identities.end()) != identities.end())
        return {ReservationStatus::invalidRequest};
    // Own the entire candidate before publication. The extra copy is bounded by the existing
    // retained-point limit; unlike sequential reserve(), no partial group can become visible.
    candidate.revision_ = revision_;
    candidate.seconds_ = seconds_;
    candidate.reservations_ = reservations_;
    candidate.pointCount_ = pointCount_;
    for (const auto id : identities) {
        const auto old = candidate.reservations_.find(id);
        if (old != candidate.reservations_.end()) {
            candidate.pointCount_ -= old->second.points.size();
            candidate.reservations_.erase(old);
        }
    }
    return {};
}
NavigationReservationSchedule
NavigationReservations::schedule(std::uint64_t revision,
                                 std::uint64_t agent,
                                 float radius,
                                 std::span<const NavigationTimedPoint> points) {
    std::unique_lock lock(mutex_);
    return scheduleLocked(revision, agent, radius, points, settings_.delayStepSeconds);
}
NavigationReservationSchedule
NavigationReservations::scheduleLocked(std::uint64_t revision,
                                       std::uint64_t agent,
                                       float radius,
                                       std::span<const NavigationTimedPoint> points,
                                       double delayStep) {
    NavigationReservationSchedule result;
    result.conflict = checkLocked(revision, agent, radius, points);
    result.attempts = 1;
    if (result.conflict.status != ReservationStatus::success
        && result.conflict.status != ReservationStatus::conflict)
        return result;
    std::vector<NavigationTimedPoint> candidate(points.begin(), points.end());
    for (std::size_t step = 0; step <= settings_.maximumDelaySteps; ++step) {
        if (step > 0) {
            if (points.size() == settings_.maximumPoints) {
                result.conflict.status = ReservationStatus::budgetExceeded;
                return result;
            }
            const double delay = static_cast<double>(step) * delayStep;
            candidate.resize(points.size() + 1);
            candidate.front() = points.front();
            for (std::size_t i = 0; i < points.size(); ++i)
                candidate[i + 1] = {points[i].position, points[i].seconds + delay};
            result.conflict = checkLocked(revision, agent, radius, candidate);
            ++result.attempts;
            result.delaySeconds = delay;
        }
        if (result.conflict.status == ReservationStatus::success) {
            // Prepare the returned schedule before committing so allocation failure is atomic too.
            result.points = std::move(candidate);
            commitLocked(agent, radius, result.points);
            return result;
        }
        if (result.conflict.status != ReservationStatus::conflict)
            return result;
    }
    result.conflict.status = ReservationStatus::budgetExceeded;
    return result;
}
ReservationStatus NavigationReservations::release(std::uint64_t revision, std::uint64_t agent) {
    std::unique_lock lock(mutex_);
    if (revision == 0 || revision != revision_)
        return ReservationStatus::stale;
    if (agent == 0)
        return ReservationStatus::invalidRequest;
    const auto found = reservations_.find(agent);
    if (found != reservations_.end()) {
        pointCount_ -= found->second.points.size();
        reservations_.erase(found);
    }
    return ReservationStatus::success;
}
NavigationReservationInfo NavigationReservations::info() const {
    std::shared_lock lock(mutex_);
    return {revision_, seconds_, reservations_.size(), pointCount_};
}
NavigationReservationSample
NavigationReservations::sample(std::uint64_t revision, std::uint64_t agent, double seconds) const {
    std::shared_lock lock(mutex_);
    if (revision == 0 || revision != revision_)
        return {ReservationStatus::stale};
    const auto found = reservations_.find(agent);
    if (found == reservations_.end() || !std::isfinite(seconds) || seconds < seconds_
        || seconds < found->second.points.front().seconds
        || seconds > found->second.points.back().seconds)
        return {};
    const auto& points = found->second.points;
    const auto next =
        std::upper_bound(points.begin(), points.end(), seconds, [](double t, const auto& point) {
            return t < point.seconds;
        });
    if (next == points.end())
        return {
            ReservationStatus::success, points.back().position, {}, seconds, found->second.radius};
    const auto& previous = *std::prev(next);
    const auto position = coordination_detail::position(previous, *next, seconds);
    const double duration = next->seconds - previous.seconds;
    const Vec3 velocity{static_cast<float>((static_cast<double>(next->position.x)
                                            - static_cast<double>(previous.position.x))
                                           / duration),
                        static_cast<float>((static_cast<double>(next->position.y)
                                            - static_cast<double>(previous.position.y))
                                           / duration),
                        static_cast<float>((static_cast<double>(next->position.z)
                                            - static_cast<double>(previous.position.z))
                                           / duration)};
    if (!velocity.finite())
        return {};
    return {ReservationStatus::success,
            {static_cast<float>(position[0]),
             static_cast<float>(position[1]),
             static_cast<float>(position[2])},
            velocity,
            next->seconds,
            found->second.radius};
}
NavigationReservationConflict NavigationReservations::checkStep(std::uint64_t revision,
                                                                std::uint64_t agent,
                                                                float radius,
                                                                NavigationTimedPoint from,
                                                                NavigationTimedPoint to) const {
    std::shared_lock lock(mutex_);
    if (revision == 0 || revision != revision_)
        return {ReservationStatus::stale};
    const std::array step{from, to};
    const auto found = reservations_.find(agent);
    if (found == reservations_.end() || !std::isfinite(radius) || radius < 0
        || !validPoints(step, seconds_) || from.seconds < found->second.points.front().seconds
        || to.seconds > found->second.points.back().seconds)
        return {ReservationStatus::invalidRequest};
    const double margin = static_cast<double>(found->second.radius) - static_cast<double>(radius);
    if (margin < 0)
        return {ReservationStatus::conflict, 0, from.seconds};
    const auto& points = found->second.points;
    auto next = std::upper_bound(points.begin(),
                                 points.end(),
                                 from.seconds,
                                 [](double t, const auto& point) { return t < point.seconds; });
    for (; next != points.end(); ++next) {
        const auto& previous = *std::prev(next);
        const double begin = std::max(from.seconds, previous.seconds);
        const double end = std::min(to.seconds, next->seconds);
        for (const double time : {begin, end}) {
            const auto actual = coordination_detail::position(from, to, time);
            const auto expected = coordination_detail::position(previous, *next, time);
            double distanceSquared{};
            for (std::size_t axis = 0; axis < 3; ++axis) {
                const double offset = actual[axis] - expected[axis];
                distanceSquared += offset * offset;
            }
            if (distanceSquared > margin * margin)
                return {ReservationStatus::conflict, 0, time};
        }
        // Squared separation is convex on each pair of linear segments: checking its interval
        // endpoints bounds the whole step, unlike checking only the observed frame endpoints.
        if (end == to.seconds)
            return {};
    }
    return {ReservationStatus::invalidRequest};
}
} // namespace beyond_the_stars

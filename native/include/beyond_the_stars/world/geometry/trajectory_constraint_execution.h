#pragma once
namespace beyond_the_stars {
/// Optional whole-oracle READ capability. Every dependency and stamp/read callback
/// must permit concurrent queries. This does not certify a shared_ptr custom deleter:
/// asynchronous captures pin every retained owner until owner-thread retirement.
/// Composite oracles may expose only the intersection of all retained child capabilities.
class ConcurrentTrajectoryQueries {
public:
    ConcurrentTrajectoryQueries() = default;
    ConcurrentTrajectoryQueries(const ConcurrentTrajectoryQueries&) = default;
    ConcurrentTrajectoryQueries& operator=(const ConcurrentTrajectoryQueries&) = default;
    ConcurrentTrajectoryQueries(ConcurrentTrajectoryQueries&&) = default;
    ConcurrentTrajectoryQueries& operator=(ConcurrentTrajectoryQueries&&) = default;
    virtual ~ConcurrentTrajectoryQueries() = default;
    [[nodiscard]] virtual bool concurrentTrajectoryQueries() const noexcept = 0;
};
} // namespace beyond_the_stars

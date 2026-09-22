#pragma once

#include <beyond_the_stars/planning/core/i_navigation_provider.h>

#include <cstddef>
#include <memory>

namespace beyond_the_stars {

/// Limits retained results, not backend scratch or the transient result before admission.
struct NavigationPathBatchSettings {
    std::size_t maximumQueries{configuration::defaults::pathfinding::batch::maximumQueries};
    std::size_t maximumResultBytes{configuration::defaults::pathfinding::batch::maximumResultBytes};
    std::size_t workerCount{configuration::defaults::pathfinding::batch::workerCount};

    NavigationPathBatchSettings& queries(std::size_t value) noexcept {
        maximumQueries = value;
        return *this;
    }
    NavigationPathBatchSettings& resultBytes(std::size_t value) noexcept {
        maximumResultBytes = value;
        return *this;
    }
    NavigationPathBatchSettings& workers(std::size_t value) noexcept {
        workerCount = value;
        return *this;
    }
    [[nodiscard]] bool valid() const noexcept;
};

/// One-shot native batch. Add requests, execute once, then read owned results in input order.
/// Retains the provider and policies. Only cancel() may overlap another operation. Providers and
/// callbacks must permit concurrent queries when workers > 1. A changing/unavailable revision
/// invalidates the complete batch, so mixed-generation successes are never published. Revision 0
/// has the provider's existing immutable contract. A retained snapshot is preferred for live
/// worlds. Each entry gets an equal share of the result-byte budget, independently of worker
/// completion order. Per-query search budgets still apply; output quota does not bound backend
/// scratch.
class NavigationPathBatch final {
public:
    explicit NavigationPathBatch(std::shared_ptr<const INavigationProvider> provider,
                                 NavigationPathBatchSettings settings = {});
    ~NavigationPathBatch();
    NavigationPathBatch(const NavigationPathBatch&) = delete;
    NavigationPathBatch& operator=(const NavigationPathBatch&) = delete;
    NavigationPathBatch(NavigationPathBatch&&) = delete;
    NavigationPathBatch& operator=(NavigationPathBatch&&) = delete;

    /// False leaves the batch unchanged (invalid source/settings, quota, or already executed).
    bool add(Vec3 start, Vec3 goal, QueryOptions options = {});
    /// False means already executed or invalid batch. Query failures remain individual results.
    bool execute();
    void cancel() noexcept;
    [[nodiscard]] std::size_t size() const noexcept;
    /// Null before completion or outside the input range. Valid until this batch is destroyed.
    [[nodiscard]] const PathResult* result(std::size_t index) const noexcept;

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation_;
};

} // namespace beyond_the_stars

#pragma once
#include <rgn/framework/memory/retained_memory_budget.h>

#include <atomic>
#include <ground_query.h>
#include <memory>
#include <optional>

namespace rgn::ground::detail {
/// Exclusive use of cached Ground node pools, with private admitted scratch on contention.
/// Never waits while a host callback can recursively query the same provider.
class QueryScratch final {
public:
    QueryScratch(rgnGroundQueryNavMeshQuery& cached,
                 const rgnGroundQueryNavMesh& mesh,
                 std::atomic_flag& inUse,
                 const std::shared_ptr<RetainedMemoryBudget>& budget);
    ~QueryScratch();
    QueryScratch(const QueryScratch&) = delete;
    QueryScratch& operator=(const QueryScratch&) = delete;
    QueryScratch(QueryScratch&&) = delete;
    QueryScratch& operator=(QueryScratch&&) = delete;
    [[nodiscard]] rgnGroundQueryNavMeshQuery* get() const noexcept {
        return query_;
    }

private:
    std::atomic_flag* lease_{};
    std::optional<RetainedMemoryBudget::Reservation> reservation_;
    std::unique_ptr<rgnGroundQueryNavMeshQuery, decltype(&rgnGroundQueryFreeNavMeshQuery)> private_{
        nullptr, &rgnGroundQueryFreeNavMeshQuery};
    rgnGroundQueryNavMeshQuery* query_{};
};
} // namespace rgn::ground::detail

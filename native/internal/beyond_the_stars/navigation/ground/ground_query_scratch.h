#pragma once
#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>

#include <atomic>
#include <ground_query.h>
#include <memory>
#include <optional>

namespace beyond_the_stars::ground::detail {
/// Exclusive use of cached Ground node pools, with private admitted scratch on contention.
/// Never waits while a host callback can recursively query the same provider.
class QueryScratch final {
public:
    QueryScratch(btsGroundQueryNavMeshQuery& cached,
                 const btsGroundQueryNavMesh& mesh,
                 std::atomic_flag& inUse,
                 const std::shared_ptr<RetainedMemoryBudget>& budget);
    ~QueryScratch();
    QueryScratch(const QueryScratch&) = delete;
    QueryScratch& operator=(const QueryScratch&) = delete;
    QueryScratch(QueryScratch&&) = delete;
    QueryScratch& operator=(QueryScratch&&) = delete;
    [[nodiscard]] btsGroundQueryNavMeshQuery* get() const noexcept {
        return query_;
    }

private:
    std::atomic_flag* lease_{};
    std::optional<RetainedMemoryBudget::Reservation> reservation_;
    std::unique_ptr<btsGroundQueryNavMeshQuery, decltype(&btsGroundQueryFreeNavMeshQuery)> private_{
        nullptr, &btsGroundQueryFreeNavMeshQuery};
    btsGroundQueryNavMeshQuery* query_{};
};
} // namespace beyond_the_stars::ground::detail

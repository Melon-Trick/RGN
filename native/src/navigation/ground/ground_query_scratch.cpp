#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/navigation/ground/ground_query_scratch.h>

#include <atomic>
#include <ground_query.h>
#include <ground_query_mesh.h>
#include <ground_query_node.h>
#include <ground_query_status.h>
#include <memory>

namespace beyond_the_stars::ground::detail {
QueryScratch::QueryScratch(btsGroundQueryNavMeshQuery& cached,
                           const btsGroundQueryNavMesh& mesh,
                           std::atomic_flag& inUse,
                           const std::shared_ptr<RetainedMemoryBudget>& budget) {
    if (!inUse.test_and_set(std::memory_order_acquire)) {
        lease_ = &inUse;
        query_ = &cached;
        return;
    }
    if (budget) {
        reservation_ = budget->tryReserve(cached.retainedBytes());
        if (!reservation_)
            return;
    }
    private_.reset(btsGroundQueryAllocNavMeshQuery());
    if (private_
        && !btsGroundQueryStatusFailed(private_->init(&mesh, cached.getNodePool()->getMaxNodes())))
        query_ = private_.get();
}
QueryScratch::~QueryScratch() {
    if (lease_)
        lease_->clear(std::memory_order_release);
}
} // namespace beyond_the_stars::ground::detail

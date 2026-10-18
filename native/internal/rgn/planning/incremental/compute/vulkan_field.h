#pragma once
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/planning/incremental/compute/batch_backend.h>

#include <memory>
namespace rgn::compute_detail {
class VulkanField final : public IBatchBackend {
public:
    explicit VulkanField(std::shared_ptr<RetainedMemoryBudget> budget);
    ~VulkanField() override;
    VulkanField(const VulkanField&) = delete;
    VulkanField& operator=(const VulkanField&) = delete;
    VulkanField(VulkanField&&) = delete;
    VulkanField& operator=(VulkanField&&) = delete;
    [[nodiscard]] BatchResult solve(std::span<const Edge> edges,
                                    std::size_t goal,
                                    std::span<Score> scores,
                                    std::span<std::size_t> selected,
                                    std::size_t maximumExpansions,
                                    const QueryControl* execution = nullptr) override;
    [[nodiscard]] NavigationComputeCapabilities capabilities() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
} // namespace rgn::compute_detail

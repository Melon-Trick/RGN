// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/planning/search_change_page.h>
#include <rgn/support/shared_resource_allocator.h>
#include <rgn/support/quota_resource.h>
#include <algorithm>
#include <vector>

namespace rgn {
namespace search_detail {
struct ChangeStorage {
    ChangeStorage(SourceRevision from, SourceRevision to, std::pmr::memory_resource& memory)
        : from(from), to(to), states(&memory) {}
    SourceRevision from, to;
    std::pmr::vector<SearchState> states;
    SearchChangeStatistics statistics;
};
}
SourceRevision SearchChangeSet::from() const noexcept {
    return data_->from;
}
SourceRevision SearchChangeSet::to() const noexcept {
    return data_->to;
}
std::span<const SearchState> SearchChangeSet::states() const noexcept {
    return data_->states;
}
SearchChangeStatistics SearchChangeSet::statistics() const noexcept {
    return data_->statistics;
}
SearchChangePage readSearchChangePage(const SearchChangeSet& changes,
                                      std::size_t begin,
                                      std::size_t count,
                                      WorkBudget& work,
                                      std::size_t maximumOutputBytes) noexcept {
    using Status = SearchChangePageStatus;
    const auto input = changes.states();
    if (begin > input.size() || count > input.size() - begin)
        return {Status::invalidRange, 0, {}};
    if (count > maximumOutputBytes / sizeof(std::uint64_t))
        return {Status::memoryLimit, 0, {}};
    const auto before = work.used();
    if (!work.consume(count))
        return {Status::workLimit, 0, {}};
    // Selecting K IDs takes O(1) time and temporary space. Copies into a
    // caller buffer are O(K) and are charged in advance by this reservation.
    return {Status::ready, work.used() - before, input.subspan(begin, count)};
}
SearchChangeBuild SearchChangeSetBuilder::build(SourceRevision from,
                                                SourceRevision to,
                                                SearchChangeLimits limits,
                                                WorkBudget& work,
                                                std::pmr::memory_resource& upstream) const {
    using Status = SearchChangeStatus;
    struct Failure {
        Status status;
    };
    const auto require = [](bool condition, Status status) {
        if (!condition)
            throw Failure{status};
    };
    const auto charge = [&]() { require(work.consume(1), Status::workLimit); };
    const auto before = work.used();
    SearchChangeBuild result{Status::invalidRevision, {}, {}};
    result.statistics.inputStates = states_.size();
    std::shared_ptr<QuotaResource> memory;
    std::shared_ptr<search_detail::ChangeStorage> data;
    try {
        charge();
        require(from.identity == to.identity && from.revision < to.revision,
                Status::invalidRevision);
        require(states_.size() <= limits.maximumInputStates, Status::stateLimit);
        memory = std::allocate_shared<QuotaResource>(
            std::pmr::polymorphic_allocator<QuotaResource>(&upstream),
            limits.maximumBytes,
            upstream);
        data = std::allocate_shared<search_detail::ChangeStorage>(
            SharedResourceAllocator<search_detail::ChangeStorage>(memory), from, to, *memory);
        {
            std::pmr::vector<SearchState> sorted(memory.get());
            require(states_.size() <= sorted.max_size(), Status::stateLimit);
            sorted.reserve(states_.size());
            for (const auto state : states_) {
                charge();
                sorted.push_back(state);
            }
            // K supplied IDs, M distinct IDs: O(K log K + K + M) cooperative
            // setup work, O(K) temporary/O(M) retained storage. Compact output
            // prevents duplicate-heavy input capacity being retained per live
            // version. Copies of the result add O(1) references, not O(M) data.
            // Allocator/refcount/library costs are additional; peak includes
            // BOTH temporary/output buffers and their standard shared control.
            std::sort(sorted.begin(), sorted.end(), [&](SearchState a, SearchState b) {
                charge();
                return a.value < b.value;
            });
            const auto end =
                std::unique(sorted.begin(), sorted.end(), [&](SearchState a, SearchState b) {
                    charge();
                    return a == b;
                });
            data->states.reserve(static_cast<std::size_t>(end - sorted.begin()));
            for (auto item = sorted.begin(); item != end; ++item) {
                charge();
                data->states.push_back(*item);
            }
        }
        require(!work.exhausted(), Status::workLimit);
        result.status = Status::ready;
    } catch (Failure failure) {
        result.status = failure.status;
    } catch (const std::bad_alloc&) {
        result.status =
            memory && memory->exhausted() ? Status::memoryLimit : Status::allocationFailure;
    } catch (...) {
        result.status = Status::resourceFailure;
    }
    if (work.exhausted())
        result.status = Status::workLimit;
    auto& statistics = result.statistics;
    statistics.work = work.used() - before;
    if (memory) {
        statistics.peakBytes = memory->peak();
        statistics.quotaControlBytes = sizeof(QuotaResource);
    }
    if (result.status == Status::ready) {
        statistics.changedStates = data->states.size();
        statistics.residentBytes = memory->resident();
        data->statistics = statistics;
        result.changes = SearchChangeSet(std::move(data));
    }
    return result;
}
} // namespace rgn

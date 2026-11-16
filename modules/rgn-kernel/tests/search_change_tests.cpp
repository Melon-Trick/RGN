// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/planning/search_change_page.h>
#include "support/tracking_resource.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <limits>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace {
using namespace rgn;
using Status = SearchChangeStatus;
using Memory = rgn_tests::TrackingResource;
constexpr SearchChangeLimits limits{128, 16384};
constexpr std::uint64_t credits = 100000;
constexpr SourceRevision from{5, 1}, to{5, 2};
const std::array<SearchState, 7> supplied{
    {{9}, {0}, {std::numeric_limits<std::uint64_t>::max()}, {4}, {9}, {0}, {4}}};
void require(bool value, const char* text) {
    if (!value)
        throw std::runtime_error(text);
}
SearchChangeBuild
build(WorkBudget& work, std::pmr::memory_resource& memory, SearchChangeLimits cap = limits) {
    return SearchChangeSetBuilder().states(supplied).build(from, to, cap, work, memory);
}
bool same(std::span<const SearchState> a, std::span<const SearchState> b) {
    return std::equal(a.begin(), a.end(), b.begin(), b.end());
}
void canonical() {
    Memory memory;
    WorkBudget work(credits);
    auto result = build(work, memory);
    const std::array<SearchState, 4> expected{
        {{0}, {4}, {9}, {std::numeric_limits<std::uint64_t>::max()}}};
    require(result.status == Status::ready && result.changes
                && same(result.changes->states(), expected),
            "sort/unique preserves exact opaque identities including zero and max");
    require(result.statistics.inputStates == 7 && result.statistics.changedStates == 4,
            "statistics distinguish supplied and distinct states");
    WorkBudget read(2);
    const auto page = readSearchChangePage(*result.changes, 2, 2, read, 2 * sizeof(std::uint64_t));
    require(page.status == SearchChangePageStatus::ready && page.work == 2
                && same(page.states, std::span(expected).last(2)),
            "page preserves canonical ordering and high ID bits");
    const auto end = readSearchChangePage(*result.changes, expected.size(), 0, read, 0);
    require(end.status == SearchChangePageStatus::ready && end.work == 0 && end.states.empty(),
            "empty page at the end needs neither bytes nor credits");
    auto reversed = supplied;
    std::reverse(reversed.begin(), reversed.end());
    auto other = SearchChangeSetBuilder().states(reversed).build(from, to, limits, work, memory);
    require(other.changes && same(other.changes->states(), expected),
            "publisher emission order cannot change canonical batch");
    auto empty = SearchChangeSetBuilder().build(from, to, {0, limits.maximumBytes}, work, memory);
    require(empty.changes && empty.changes->states().empty() && empty.statistics.inputStates == 0,
            "empty complete version change remains explicit");
    auto limited = build(work, memory, {6, limits.maximumBytes});
    require(limited.status == Status::stateLimit && !limited.changes,
            "input cap applies before deduplication");
}
void revisions() {
    const std::array cases{std::pair{SourceRevision{1, 3}, SourceRevision{2, 4}},
                           std::pair{SourceRevision{1, 3}, SourceRevision{1, 3}},
                           std::pair{SourceRevision{1, 3}, SourceRevision{1, 2}},
                           std::pair{SourceRevision{1, std::numeric_limits<std::uint64_t>::max()},
                                     SourceRevision{1, 0}}};
    for (const auto& [before, after] : cases) {
        Memory memory;
        WorkBudget work(credits);
        auto result =
            SearchChangeSetBuilder().states(supplied).build(before, after, limits, work, memory);
        require(result.status == Status::invalidRevision && !result.changes
                    && memory.allocations == 0,
                "domain change, replay, reversal and wrap refuse before allocation");
    }
    Memory memory;
    WorkBudget work(credits);
    const SourceRevision first{0, 0}, last{0, 99};
    auto coalesced =
        SearchChangeSetBuilder().states(supplied).build(first, last, limits, work, memory);
    require(coalesced.changes && coalesced.changes->from() == first
                && coalesced.changes->to() == last,
            "coalesced interval and zero domain are explicit; completeness belongs to publisher");
}
void lifetime() {
    Memory memory;
    std::optional<SearchChangeSet> kept;
    {
        std::vector<SearchState> input{{7}, {3}, {7}};
        WorkBudget work(credits);
        SearchChangeSetBuilder builder;
        builder.states(input);
        auto result = builder.build(from, to, limits, work, memory);
        require(bool(result.changes), "owned batch built");
        kept = *result.changes;
        input.assign(100, SearchState{88});
        require(kept->states().front() == SearchState{3},
                "input mutation cannot modify a published batch");
    }
    require(kept->states().size() == 2 && kept->states().back() == SearchState{7},
            "result survives builder, input, work and local wrapper");
    const auto* directory = kept->states().data();
    const auto retained = memory.live;
    memory.refuse = true;
    auto copy = kept;
    kept.reset();
    require(copy->states().data() == directory && memory.live == retained,
            "copied owner shares storage without allocating");
    WorkBudget read(1);
    auto page = readSearchChangePage(*copy, 1, 1, read, sizeof(std::uint64_t));
    require(page.status == SearchChangePageStatus::ready && page.states.data() == directory + 1
                && memory.live == retained,
            "page borrows the live shared directory without allocating");
    copy.reset();
    require(memory.live == 0, "last owner retires payload, shared control and quota owner");
}
void resources() {
    Memory memory;
    WorkBudget all(credits);
    auto reference = build(all, memory);
    require(bool(reference.changes), "resource baseline");
    const auto used = all.used(), allocations = memory.allocations;
    const auto peak = reference.statistics.peakBytes;
    require(reference.statistics.residentBytes > 0
                && reference.statistics.peakBytes > reference.statistics.residentBytes
                && memory.live > reference.statistics.residentBytes
                && reference.statistics.quotaControlBytes > 0,
            "temporary/output peak separated from retained payload and upstream control");
    WorkBudget read(3);
    require(read.consume(1), "page budget has prior work");
    auto checkRefusal = [&](std::size_t begin,
                            std::size_t count,
                            std::size_t bytes,
                            SearchChangePageStatus expected) {
        const auto page = readSearchChangePage(*reference.changes, begin, count, read, bytes);
        require(page.status == expected && page.work == 0 && page.states.empty()
                    && read.used() == 1,
                "refusal never publishes a page or consumes a partial reservation");
    };
    checkRefusal(
        1, std::numeric_limits<std::size_t>::max(), 0, SearchChangePageStatus::invalidRange);
    checkRefusal(0, 3, 3 * sizeof(std::uint64_t) - 1, SearchChangePageStatus::memoryLimit);
    require(!read.exhausted(), "invalid ranges and byte limits do not exhaust work");
    checkRefusal(0, 3, 3 * sizeof(std::uint64_t), SearchChangePageStatus::workLimit);
    require(read.exhausted(), "insufficient credits latch exhaustion");
    checkRefusal(0, 0, 0, SearchChangePageStatus::workLimit);
    reference.changes.reset();
    require(memory.live == 0, "reference owner released");
    for (std::uint64_t grant = 0; grant < used; ++grant) {
        Memory local;
        WorkBudget work(grant);
        auto result = build(work, local);
        require(result.status == Status::workLimit && !result.changes && local.live == 0
                    && work.used() <= grant,
                "every insufficient work prefix cleans up without publication or credit growth");
    }
    for (std::size_t index = 0; index < allocations; ++index) {
        Memory local;
        local.successfulLimit = index;
        WorkBudget work(credits);
        auto result = build(work, local);
        require(result.status == Status::allocationFailure && !result.changes && local.live == 0,
                "every upstream allocation refusal cleans all owned layers");
    }
    struct ThrowingResource final : std::pmr::memory_resource {
        Memory backing;
        std::size_t beforeThrow;
        explicit ThrowingResource(std::size_t count) : beforeThrow(count) {}
        void* do_allocate(std::size_t bytes, std::size_t alignment) override {
            if (backing.allocations == beforeThrow)
                throw std::runtime_error("resource callback failure");
            return backing.allocate(bytes, alignment);
        }
        void do_deallocate(void* p, std::size_t bytes, std::size_t alignment) override {
            backing.deallocate(p, bytes, alignment);
        }
        bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
            return &other == this;
        }
    };
    for (std::size_t index = 0; index < allocations; ++index) {
        ThrowingResource local(index);
        WorkBudget work(credits);
        auto result = build(work, local);
        require(
            result.status == Status::resourceFailure && !result.changes && local.backing.live == 0,
            "non-allocation resource exceptions retain their distinct failure and clean all layers");
    }
    {
        Memory local;
        WorkBudget work(used);
        auto result = build(work, local, {limits.maximumInputStates, peak});
        require(result.changes && work.used() == used && result.statistics.peakBytes == peak,
                "exact work/byte boundaries accepted");
    }
    for (const auto bytes : {std::size_t{0}, peak - 1}) {
        Memory local;
        WorkBudget work(credits);
        auto result = build(work, local, {limits.maximumInputStates, bytes});
        require(result.status == Status::memoryLimit && !result.changes && local.live == 0,
                "one missing byte refuses the whole batch");
    }
    {
        Memory local;
        WorkBudget shared(credits);
        require(shared.consume(7), "previous work charged");
        auto result = build(shared, local);
        require(result.changes && result.statistics.work == used && shared.used() == used + 7,
                "build reports own credits without resetting prior owner work");
    }
    std::printf(
        "change probe input=%zu distinct=%zu work=%llu resident=%zu peak=%zu upstream_allocations=%zu\n",
        supplied.size(),
        std::size_t{4},
        static_cast<unsigned long long>(used),
        reference.statistics.residentBytes,
        peak,
        allocations);
}
class SharedCap final : public std::pmr::memory_resource {
public:
    Memory backing;
    std::size_t limit = std::numeric_limits<std::size_t>::max();

private:
    void* do_allocate(std::size_t bytes, std::size_t alignment) override {
        if (backing.live > limit || bytes > limit - backing.live)
            throw std::bad_alloc();
        return backing.allocate(bytes, alignment);
    }
    void do_deallocate(void* value, std::size_t bytes, std::size_t alignment) override {
        backing.deallocate(value, bytes, alignment);
    }
    bool do_is_equal(const std::pmr::memory_resource& value) const noexcept override {
        return &value == this;
    }
};
void isolation() {
    SharedCap memory;
    WorkBudget work(credits);
    {
        auto first = build(work, memory);
        require(bool(first.changes), "published common changes");
        const auto retained = memory.backing.live;
        memory.limit = retained;
        auto refused =
            SearchChangeSetBuilder().states(supplied).build(to, {5, 3}, limits, work, memory);
        require(refused.status == Status::allocationFailure && !refused.changes
                    && memory.backing.live == retained,
                "common upstream cap refuses next batch while old batch survives");
        const auto allocations = memory.backing.allocations;
        std::vector<SearchChangeSet> agents(64, *first.changes);
        for (const auto& agent : agents)
            require(agent.states().data() == first.changes->states().data(),
                    "consumers share the same immutable directory");
        require(
            memory.backing.allocations == allocations && memory.backing.live == retained,
            "agent references do not copy K state IDs; caller reference-array storage excluded");
        memory.limit = std::numeric_limits<std::size_t>::max();
        auto next =
            SearchChangeSetBuilder().states(supplied).build(to, {5, 3}, limits, work, memory);
        require(next.changes && next.changes->states().data() != first.changes->states().data(),
                "independent version has an independent owner");
        const auto secondBytes = memory.backing.live - retained;
        first.changes.reset();
        agents.clear();
        require(memory.backing.live == secondBytes && next.changes->from() == to,
                "new batch does not retain an ancestor directory");
    }
    require(memory.backing.live == 0,
            "all consumer/version owners release through original upstream");
}
}
int main(int argc, char** argv) {
    try {
        if (argc != 2)
            return 2;
        const std::string_view name = argv[1];
        if (name == "canonical")
            canonical();
        else if (name == "revisions")
            revisions();
        else if (name == "lifetime")
            lifetime();
        else if (name == "resources")
            resources();
        else if (name == "isolation")
            isolation();
        else
            return 2;
        std::printf("PASS search changes %s\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "search changes: %s\n", error.what());
        return 1;
    }
}

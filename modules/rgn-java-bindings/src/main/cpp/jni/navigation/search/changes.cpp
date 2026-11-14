// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "changes.h"
#include "../../support/objects.h"
#include <rgn/support/quota_resource.h>
#include <algorithm>
#include <array>
#include <bit>
#include <limits>
#include <vector>

namespace rgn_java::jni::navigation {
namespace {
ChangesBuild result(rgn::SearchChangeStatus status,
                    std::uint64_t work,
                    std::size_t peak,
                    std::optional<rgn::SearchChangeStatistics> statistics = {},
                    std::optional<rgn::SearchChangeSet> changes = {}) {
    return {{status, work, peak, sizeof(ChangesPeer), statistics, sizeof(ChangesReport) + peak},
            std::move(changes)};
}
}
ChangesControls ChangesPeer::controls() noexcept {
    // Logical native records visited by each projection, not JVM object sizes
    // or an emulated C ABI. Variable ID staging is measured separately.
    return {sizeof(ChangesPeer),
            sizeof(ChangesLimits) + 2 * sizeof(rgn::SourceRevision) + sizeof(ChangesReport),
            sizeof(ChangesInfo),
            sizeof(rgn::SearchState)};
}
ChangesBuild ChangesPeer::create(rgn::SourceRevision from,
                                 rgn::SourceRevision to,
                                 ChangesInput input,
                                 ChangesLimits limits) {
    auto* call = Call::current();
    if (!call)
        throw std::logic_error("Change capture requires a JNI call");
    auto& env = call->environment();
    required(env, input.value);
    const auto complete = [](rgn::SearchChangeStatus status,
                             std::uint64_t work,
                             std::size_t peak,
                             std::optional<rgn::SearchChangeStatistics> statistics = {},
                             std::optional<rgn::SearchChangeSet> changes = {}) {
        auto built = result(status, work, peak, statistics, std::move(changes));
        built.report.wireBytes = controls().createWireBytes + peak;
        return built;
    };
    if (limits.maximumHandleBytes < sizeof(ChangesPeer))
        return complete(rgn::SearchChangeStatus::memoryLimit, 0, 0);
    const auto n = static_cast<std::size_t>(env.GetArrayLength(input.value));
    pending(env);
    if (n > limits.maximumInputStates)
        return complete(rgn::SearchChangeStatus::stateLimit, 0, 0);
    rgn::WorkBudget work(limits.work);
    rgn::QuotaResource memory(limits.inputBytes, *std::pmr::new_delete_resource());
    try {
        if (!work.consume(n))
            return complete(rgn::SearchChangeStatus::workLimit, work.used(), memory.peak());
        std::pmr::vector<rgn::SearchState> states(n, &memory);
        // N IDs: O(N) conversion time/O(N) explicitly capped native staging,
        // O(1) stack. Fixed blocks avoid pinning or an unbounded JVM copy.
        // Native sorting/deduplication and VM/allocator costs are separate.
        std::array<jlong, 64> block;
        for (std::size_t i = 0; i < n;) {
            const auto count = std::min(block.size(), n - i);
            env.GetLongArrayRegion(
                input.value, static_cast<jsize>(i), static_cast<jsize>(count), block.data());
            pending(env);
            for (std::size_t j = 0; j < count; ++j)
                states[i + j] = {std::bit_cast<std::uint64_t>(block[j])};
            i += count;
        }
        auto built = rgn::SearchChangeSetBuilder{}.states(states).build(
            from,
            to,
            {limits.maximumInputStates, limits.maximumBytes},
            work,
            *std::pmr::new_delete_resource());
        return complete(
            built.status, work.used(), memory.peak(), built.statistics, std::move(built.changes));
    } catch (const rgn::QuotaResource::LimitExceeded&) {
        return complete(rgn::SearchChangeStatus::memoryLimit, work.used(), memory.peak());
    }
}
ChangesInfo ChangesPeer::inspect() const noexcept {
    return {value.from(), value.to(), value.statistics()};
}
ChangesBuild ChangesPeer::share(std::size_t maximumHandleBytes) const {
    if (maximumHandleBytes < sizeof(ChangesPeer))
        return result(rgn::SearchChangeStatus::memoryLimit, 0, 0);
    // O(1) snapshot/control copy; no state directory or work grant copied.
    // Native control/Java wrapper allocation costs are additional.
    return result(rgn::SearchChangeStatus::ready, 0, 0, value.statistics(), value);
}
ChangesPage ChangesPeer::states(std::size_t begin,
                                std::size_t count,
                                std::uint64_t credits,
                                std::size_t maximumOutputBytes) const {
    const auto input = value.states();
    using Status = ChangesPageStatus;
    if (begin > input.size() || count > input.size() - begin
        || count > static_cast<std::size_t>(std::numeric_limits<jsize>::max()))
        return {Status::invalidRange, 0, {}};
    if (count > maximumOutputBytes / sizeof(jlong))
        return {Status::memoryLimit, 0, {}};
    rgn::WorkBudget work(credits);
    if (!work.consume(count))
        return {Status::workLimit, work.used(), {}};
    return {Status::ready, work.used(), input.subspan(begin, count)};
}
}

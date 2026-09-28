#pragma once

#include <beyond_the_stars/navigation/foundation/memory/budget_allocator.h>
#include <beyond_the_stars/planning/core/i_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_domain_route.h>

#include <cstdint>
#include <memory>
#include <utility>

namespace beyond_the_stars::multi_domain_detail {

/// One query's consulted providers, shared by estimation, materialization and portal refinement.
/// Rejects mixed revisions instead of relabeling an old path with the final revision. Expected
/// O(1) lookup, O(queried providers) temporary metadata; route segments retain weak provenance.
/// Does not certify changes to unqueried alternatives or replace backend snapshot isolation.
class ProviderQueryReadSet {
public:
    ProviderQueryReadSet() = default;
    explicit ProviderQueryReadSet(foundation_detail::BudgetMemoryResource* memory)
        : entries_(
              foundation_detail::BudgetAllocator<std::pair<const NavProviderId, Entry>>{memory}) {}
    PathEstimate estimate(NavProviderId id,
                          const std::shared_ptr<const INavigationProvider>& provider,
                          Vec3 start,
                          Vec3 goal,
                          const QueryOptions& options) {
        return query(id, provider, [&] { return provider->estimatePath(start, goal, options); });
    }

    PathResult find(NavProviderId id,
                    const std::shared_ptr<const INavigationProvider>& provider,
                    Vec3 start,
                    Vec3 goal,
                    const QueryOptions& options) {
        return query(id, provider, [&] { return provider->findPath(start, goal, options); });
    }

    /// Runs an alternate retained solver under the same publication guard as ordinary queries.
    template <typename Query>
    auto retained(NavProviderId id,
                  const std::shared_ptr<const INavigationProvider>& provider,
                  Query&& execute) -> decltype(execute()) {
        return query(id, provider, std::forward<Query>(execute));
    }

    /// Admit a cached estimate only under its original provider publication.
    bool observe(NavProviderId id,
                 const std::shared_ptr<const INavigationProvider>& provider,
                 std::uint64_t revision) {
        const auto observed = query(id, provider, [] {
            PathEstimate result;
            result.status = PathStatus::success;
            return result;
        });
        if (observed.status != PathStatus::success || entries_.at(id).revision != revision) {
            stale_ = true;
            return false;
        }
        return true;
    }

    [[nodiscard]] bool current() const noexcept {
        if (stale_)
            return false;
        for (const auto& [id, entry] : entries_) {
            static_cast<void>(id);
            if (entry.provider->queryRevision() != entry.revision)
                return false;
        }
        return true;
    }

    void stamp(DomainSegment& segment) const {
        const auto& entry = entries_.at(segment.provider);
        segment.providerRevision = entry.revision;
        segment.providerSnapshot = entry.provider;
    }

private:
    struct Entry {
        std::shared_ptr<const INavigationProvider> provider;
        std::uint64_t revision{};
    };

    template <typename Query>
    auto query(NavProviderId id,
               const std::shared_ptr<const INavigationProvider>& provider,
               Query&& execute) -> decltype(execute()) {
        const auto fail = [&] {
            stale_ = true;
            decltype(execute()) result;
            result.status = PathStatus::staleVolume;
            result.message = "provider publication changed during route preparation";
            return result;
        };
        if (!provider || stale_)
            return fail();
        const auto revision = provider->queryRevision();
        if (!revision)
            return fail();
        const auto [position, inserted] = entries_.try_emplace(id, Entry{provider, *revision});
        if (!inserted
            && (position->second.provider != provider || position->second.revision != revision))
            return fail();
        auto result = execute();
        if (provider->queryRevision() != revision)
            return fail();
        return result;
    }

    foundation_detail::BudgetMap<NavProviderId, Entry> entries_;
    bool stale_{};
};

} // namespace beyond_the_stars::multi_domain_detail

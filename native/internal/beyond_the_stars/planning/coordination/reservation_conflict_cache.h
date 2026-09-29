#pragma once
#include <beyond_the_stars/planning/coordination/reservation_trajectory_index.h>

#include <array>
#include <bit>
#include <cstdint>
#include <memory_resource>
#include <vector>
namespace beyond_the_stars::coordination_detail {
class ReservationConflictCache {
    using Index = ReservationTrajectoryIndex;
    struct Key {
        std::array<std::uint64_t, 9> words{};
        bool operator==(const Key&) const = default;
    };
    struct Entry {
        Key key{};
        std::optional<double> hit;
        bool valid{};
    };
    std::pmr::vector<Entry> entries_;

public:
    ReservationConflictCache(std::pmr::memory_resource* memory,
                             std::size_t nodes,
                             std::size_t bytes)
        : entries_(memory) {
        entries_.resize(std::min(nodes, bytes / (16 * sizeof(Entry))));
    }
    template <class Expand>
    std::optional<double>
    conflict(Index::View first, Index::View second, double radius, const Expand& expand) {
        expand();
        if (entries_.empty())
            return Index::conflict(first, second, radius, expand);
        if (first.index->identity() > second.index->identity())
            std::swap(first, second);
        const Key key{{first.index->identity(),
                       second.index->identity(),
                       std::bit_cast<std::uint64_t>(first.delay),
                       std::bit_cast<std::uint64_t>(second.delay),
                       std::bit_cast<std::uint64_t>(first.horizon),
                       std::bit_cast<std::uint64_t>(second.horizon),
                       std::bit_cast<std::uint64_t>(radius),
                       first.held,
                       second.held}};
        std::uint64_t hash = 14695981039346656037ULL;
        for (auto word : key.words) {
            hash ^= word;
            hash *= 1099511628211ULL;
            hash ^= hash >> 32U;
        }
        auto& entry = entries_[hash % entries_.size()];
        if (entry.valid && entry.key == key)
            return entry.hit;
        const auto hit = Index::conflict(first, second, radius, expand);
        entry = {key, hit, true};
        return hit;
    }
};
} // namespace beyond_the_stars::coordination_detail

#pragma once
#include <rgn/framework/math/nonnegative_float_bounds.h>
#include <rgn/planning/coordination/reservation_trajectory_index.h>

#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <limits>
#include <memory_resource>
#include <vector>
namespace rgn::coordination_detail {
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

    static std::optional<std::uint64_t> radiusKey(framework_detail::LinearRadiusSum radius) {
        constexpr auto sign = std::uint64_t{1} << 63U;
        if (const auto scalar = radius.exactScalar()) {
            const auto bits = std::bit_cast<std::uint64_t>(*scalar);
            return (bits & ~sign) == 0 ? 0 : bits;
        }
        // Native per-body radii are binary32. Preserve both complete terms in
        // the same 64-bit key word: each nonnegative finite value uses 31 bits;
        // the otherwise unused sign bit tags pairs versus nonnegative scalars.
        // Exact scalar sums keep their historical identity/hits. O(1) work and
        // stack; Entry size, retention admission and cache capacity do not grow.
        // Other double pairs bypass this cache and retain the complete oracle.
        if (!framework_detail::NonnegativeFloatBounds::supported() || !std::isfinite(radius.first)
            || !std::isfinite(radius.second) || radius.first < 0 || radius.second < 0
            || radius.first > static_cast<double>(std::numeric_limits<float>::max())
            || radius.second > static_cast<double>(std::numeric_limits<float>::max()))
            return std::nullopt;
        const auto first = static_cast<float>(radius.first);
        const auto second = static_cast<float>(radius.second);
        if (static_cast<double>(first) != radius.first
            || static_cast<double>(second) != radius.second)
            return std::nullopt;
        static_assert(sizeof(float) == sizeof(std::uint32_t)
                      && std::numeric_limits<float>::is_iec559
                      && std::numeric_limits<float>::digits == 24
                      && std::bit_cast<std::uint32_t>(1.F) == 0x3f800000U);
        auto a = std::bit_cast<std::uint32_t>(first), b = std::bit_cast<std::uint32_t>(second);
        if (a > b)
            std::swap(a, b);
        return sign | (static_cast<std::uint64_t>(a) << 32U) | b;
    }

public:
    ReservationConflictCache(std::pmr::memory_resource* memory,
                             std::size_t nodes,
                             std::size_t bytes)
        : entries_(memory) {
        entries_.resize(std::min(nodes, bytes / (16 * sizeof(Entry))));
    }
    template <class Expand>
    std::optional<double> conflict(Index::View first,
                                   Index::View second,
                                   framework_detail::LinearRadiusSum radius,
                                   const Expand& expand) {
        expand();
        if (entries_.empty())
            return Index::conflict(first, second, radius, expand);
        const auto radiusIdentity = radiusKey(radius);
        if (!radiusIdentity)
            return Index::conflict(first, second, radius, expand);
        if (first.index->identity() > second.index->identity())
            std::swap(first, second);
        const Key key{{first.index->identity(),
                       second.index->identity(),
                       std::bit_cast<std::uint64_t>(first.delay),
                       std::bit_cast<std::uint64_t>(second.delay),
                       std::bit_cast<std::uint64_t>(first.horizon),
                       std::bit_cast<std::uint64_t>(second.horizon),
                       *radiusIdentity,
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
} // namespace rgn::coordination_detail

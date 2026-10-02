#pragma once
#include <beyond_the_stars/framework/hashing/hash_mix.h>
#include <beyond_the_stars/motion/control/reservation_departure_options.h>

#include <algorithm>
#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <memory_resource>
#include <type_traits>
#include <utility>
#include <vector>

namespace beyond_the_stars::coordination_detail {
template <class Enrich, class Witness>
concept ReservationContactEnrichment = requires(const Enrich& enrich,
                                                std::size_t agent,
                                                motion_detail::ReservationDepartureOption option,
                                                const Witness& witness,
                                                std::uint64_t mask) {
    { enrich(agent, option, agent, option, witness, mask, mask) } -> std::same_as<std::uint64_t>;
};
// Existence only, for a domain already certified by ReservationDelayBands::supported.
// A shared departure shift preserves collisions, but not their first contact time.
// Each entry packs 64 relative departures; eviction never changes the oracle result.
class ReservationRelativeConflicts {
    using Option = motion_detail::ReservationDepartureOption;
    struct Entry {
        std::array<std::size_t, 5> key{};
        std::uint64_t known{}, hits{};
    };

public:
    ReservationRelativeConflicts(std::size_t nodes,
                                 std::size_t bytes,
                                 std::pmr::memory_resource* memory)
        : entries_(memory) {
        entries_.resize(std::min(nodes, bytes / (16 * sizeof(Entry))));
    }
    template <class Conflict, class Expand>
    bool conflict(std::size_t a,
                  Option first,
                  std::size_t b,
                  Option second,
                  const Conflict& oracle,
                  const Expand& expand) {
        const auto unchanged = [](auto, auto, auto, auto, const auto&, auto, auto) {
            return std::uint64_t{};
        };
        return conflict(a, first, b, second, oracle, expand, unchanged);
    }
    // Enrichment may add only positive results certified by the same physical oracle.
    // A failed witness does not establish clearance and must leave its bit unknown.
    template <class Conflict, class Expand, class Enrich>
        requires ReservationContactEnrichment<
            Enrich,
            std::invoke_result_t<Conflict, std::size_t, Option, std::size_t, Option>>
    bool conflict(std::size_t a,
                  Option first,
                  std::size_t b,
                  Option second,
                  const Conflict& oracle,
                  const Expand& expand,
                  const Enrich& enrich) {
        if (a > b) {
            std::swap(a, b);
            std::swap(first, second);
        }
        const auto common = std::min(first.tick, second.tick);
        first.tick -= common;
        second.tick -= common;
        if (entries_.empty())
            return static_cast<bool>(oracle(a, first, b, second));
        // Signed magnitudes occupy separate blocks; no signed conversion or doubling
        // of the departure itself is needed, even for the largest supported horizon.
        const auto magnitude = std::max(first.tick, second.tick);
        const std::array<std::size_t, 5> key{
            a, b, first.route, second.route, (magnitude / 64) * 2 + (second.tick != 0)};
        std::size_t hash{};
        for (auto word : key)
            hash = foundation_detail::combineHash(hash, word);
        hash = foundation_detail::mixHash64(hash);
        auto& entry = entries_[hash % entries_.size()];
        if (entry.key != key)
            entry = {key};
        const auto bit = std::uint64_t{1} << (magnitude % 64);
        if ((entry.known & bit) != 0) {
            expand();
            return (entry.hits & bit) != 0;
        }
        // The unchanged oracle accounts for misses; hits still check the common
        // cancellation/work budget without charging the same lookup twice.
        const auto witness = oracle(a, first, b, second);
        const bool hit = static_cast<bool>(witness);
        entry.known |= bit;
        if (hit) {
            entry.hits |= bit;
            const auto certified = enrich(a, first, b, second, witness, entry.known, entry.hits);
            entry.known |= certified;
            entry.hits |= certified;
        }
        return hit;
    }

private:
    std::pmr::vector<Entry> entries_;
};
} // namespace beyond_the_stars::coordination_detail

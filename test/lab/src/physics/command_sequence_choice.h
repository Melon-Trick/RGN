#pragma once

#include <rgn/navigation/foundation/navigation_types.h>

#include <cstddef>
#include <tuple>
#include <utility>
#include <variant>

#include "command_sequence.h"

namespace rgn::test_lab::physics_detail {
// Owned read-only command value selected by composition, never a dispatcher for
// preparation, physics or publication. Alternative order is supplied explicitly
// by its producer. Copies own the selected commands after all prototypes die;
// duplicate alternative types are distinguished by their tuple index.
// Methods preserve the selected implementation's fixed grid and error contract.
// Calls stay synchronous/serialized; no observer or World is retained.
// For F alternatives with value sizes V_i: O(max V_i) inline storage plus the
// variant discriminator. No own heap allocation; alternative copies/access and
// standard variant dispatch retain their costs. Construction/copy exceptions
// propagate before any authority transfer. No CPU/memory optimization claimed.
template <PhysicsCommandSequence... Sequences>
    requires(sizeof...(Sequences) > 0)
class PhysicsSequenceChoice final {
public:
    template <std::size_t Index>
    [[nodiscard]] static PhysicsSequenceChoice
    from(const std::tuple_element_t<Index, std::tuple<Sequences...>>& sequence) {
        return PhysicsSequenceChoice{std::in_place_index<Index>, sequence};
    }
    [[nodiscard]] std::size_t familyIndex() const noexcept {
        return sequence_.index();
    }
    [[nodiscard]] std::size_t size() const {
        return std::visit([](const auto& sequence) { return sequence.size(); }, sequence_);
    }
    [[nodiscard]] float interval() const {
        return std::visit([](const auto& sequence) { return sequence.interval(); }, sequence_);
    }
    [[nodiscard]] Vec3 at(std::size_t index) const {
        return std::visit([&](const auto& sequence) { return sequence.at(index); }, sequence_);
    }

private:
    template <std::size_t Index>
    PhysicsSequenceChoice(std::in_place_index_t<Index> index,
                          const std::tuple_element_t<Index, std::tuple<Sequences...>>& sequence)
        : sequence_(index, sequence) {}
    std::variant<Sequences...> sequence_;
};
} // namespace rgn::test_lab::physics_detail

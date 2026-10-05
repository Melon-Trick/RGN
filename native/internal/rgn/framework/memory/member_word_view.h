#pragma once
#include <rgn/framework/memory/word_storage_contract.h>

#include <cassert>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <type_traits>
#include <utility>
namespace rgn::foundation_detail {
// Typed member projection over admitted objects. No casts, raw padding access,
// byte stride arithmetic or domain knowledge. Const slots expose no mutation.
template <class Slot, auto Member>
    requires std::is_member_object_pointer_v<decltype(Member)>
             && std::same_as<std::remove_cvref_t<decltype(std::declval<Slot&>().*Member)>,
                             std::uint32_t>
class MemberWordView {
    std::span<Slot> slots_;

public:
    explicit MemberWordView(std::span<Slot> slots) noexcept : slots_(slots) {}
    std::size_t size() const noexcept {
        return slots_.size();
    }
    std::uint32_t read(std::size_t index) const noexcept {
        assert(index < size());
        return slots_[index].*Member;
    }
    void write(std::size_t index, std::uint32_t word) const noexcept
        requires std::assignable_from<decltype(std::declval<Slot&>().*Member), std::uint32_t>
    {
        assert(index < size());
        slots_[index].*Member = word;
    }
    std::optional<MemberWordView> prefix(std::size_t count) const noexcept {
        if (count > size())
            return std::nullopt;
        return MemberWordView(slots_.first(count));
    }
};
} // namespace rgn::foundation_detail

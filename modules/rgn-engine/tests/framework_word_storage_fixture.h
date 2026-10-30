#pragma once
#include <rgn/framework/memory/member_word_view.h>
#include <rgn/framework/memory/word_storage_contract.h>

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <stdexcept>
namespace rgn_test::word_storage {
using namespace rgn::foundation_detail;
inline void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
struct Middle {
    std::uint64_t tag{};
    std::uint32_t word{};
    double value{};
};
struct Front {
    std::uint32_t word{};
    std::uint64_t tag{};
    double value{};
};
template <class View>
    requires WordStorageWritable<View>
inline void words(const View& view) {
    constexpr std::array<std::uint32_t, 6> values{0,
                                                  1,
                                                  127,
                                                  std::uint32_t{1} << 31,
                                                  std::numeric_limits<std::uint32_t>::max() - 1,
                                                  std::numeric_limits<std::uint32_t>::max()};
    for (auto value : values)
        for (std::size_t i = 0; i < view.size(); ++i) {
            view.write(i, value ^ static_cast<std::uint32_t>(i));
            require(view.read(i) == (value ^ static_cast<std::uint32_t>(i)), "word bits lost");
        }
    for (auto requested : std::array<std::size_t, 5>{0,
                                                     view.size() / 2,
                                                     view.size(),
                                                     view.size() + 1,
                                                     std::numeric_limits<std::size_t>::max()}) {
        const auto prefix = view.prefix(requested);
        require(prefix.has_value() == (requested <= view.size()), "invalid prefix admitted");
        if (prefix)
            require(prefix->size() == requested, "prefix extent changed");
    }
}
template <class Slot>
inline void projected() {
    std::array<Slot, 17> storage{};
    for (std::size_t i = 0; i < storage.size(); ++i) {
        storage[i].tag = std::uint64_t{1} << 63 | i;
        storage[i].value = std::bit_cast<double>(std::uint64_t{0x7ff8000000000042} + i);
    }
    const MemberWordView<Slot, &Slot::word> mutableWords{std::span<Slot>(storage)};
    const MemberWordView<const Slot, &Slot::word> readonly{std::span<const Slot>(storage)};
    static_assert(WordStorageWritable<decltype(mutableWords)>);
    static_assert(WordStorageReadable<decltype(readonly)>);
    static_assert(!WordStorageWritable<decltype(readonly)>);
    words(mutableWords);
    for (std::size_t i = 0; i < storage.size(); ++i) {
        require(storage[i].tag == (std::uint64_t{1} << 63 | i)
                    && std::bit_cast<std::uint64_t>(storage[i].value)
                           == std::uint64_t{0x7ff8000000000042} + i,
                "projection changed neighbouring fields");
        require(readonly.read(i) == mutableWords.read(i), "const view detached from owner");
    }
    const MemberWordView<Slot, &Slot::word> empty{std::span<Slot>{}};
    require(empty.size() == 0 && empty.prefix(0) && !empty.prefix(1),
            "empty view allocated or admitted nonempty prefix");
}
inline void verify() {
    projected<Middle>();
    projected<Front>();
}
} // namespace rgn_test::word_storage

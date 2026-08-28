#pragma once

#include <BeyondTheStars/Navigation/NavigationUtils.h>

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <unordered_map>
#include <utility>

namespace beyond_the_stars {

class PagedVoxelSet final {
public:
    PagedVoxelSet() : directory_(std::make_shared<Directory>()) {}

    [[nodiscard]] bool contains(Int3 coordinate) const noexcept {
        const auto found = directory_->pages.find(pageCode(coordinate));
        if (found == directory_->pages.end()) return false;
        const auto [word, bit] = localBit(coordinate);
        return (found->second->words[word] & (std::uint64_t{1} << bit)) != 0;
    }

    [[nodiscard]] bool insert(Int3 coordinate) {
        if (contains(coordinate)) return false;
        detachDirectory();
        const SpatialCode code = pageCode(coordinate);
        auto& page = directory_->pages[code];
        if (!page) page = std::make_shared<Page>();
        else if (!page.unique()) page = std::make_shared<Page>(*page);
        const auto [word, bit] = localBit(coordinate);
        page->words[word] |= std::uint64_t{1} << bit;
        ++page->size;
        ++directory_->size;
        return true;
    }

    [[nodiscard]] std::size_t erase(Int3 coordinate) {
        if (!contains(coordinate)) return 0;
        detachDirectory();
        const SpatialCode code = pageCode(coordinate);
        auto found = directory_->pages.find(code);
        if (!found->second.unique())
            found->second = std::make_shared<Page>(*found->second);
        const auto [word, bit] = localBit(coordinate);
        found->second->words[word] &= ~(std::uint64_t{1} << bit);
        --found->second->size;
        --directory_->size;
        if (found->second->size == 0) directory_->pages.erase(found);
        return 1;
    }

    void reserve(std::size_t voxelCapacity) {
        detachDirectory();
        directory_->pages.reserve(voxelCapacity / voxelsPerPage + 1);
    }

    [[nodiscard]] std::size_t size() const noexcept { return directory_->size; }
    [[nodiscard]] bool empty() const noexcept { return directory_->size == 0; }
    [[nodiscard]] std::size_t pageCount() const noexcept {
        return directory_->pages.size();
    }

    template <typename Visitor>
    void forEach(Visitor&& visitor) const {
        for (const auto& [code, page] : directory_->pages) {
            const Int3 pageCoordinate = spatialDecode(code);
            for (std::size_t wordIndex = 0; wordIndex < wordsPerPage;
                 ++wordIndex) {
                std::uint64_t bits = page->words[wordIndex];
                while (bits != 0) {
                    const auto bit = static_cast<std::size_t>(
                        std::countr_zero(bits));
                    const std::size_t local = wordIndex * bitsPerWord + bit;
                    visitor(Int3{
                        pageCoordinate.x * pageWidth +
                            static_cast<std::int32_t>(local % pageWidth),
                        pageCoordinate.y * pageWidth +
                            static_cast<std::int32_t>(
                                (local / pageWidth) % pageWidth),
                        pageCoordinate.z * pageWidth +
                            static_cast<std::int32_t>(
                                local / (pageWidth * pageWidth))});
                    bits &= bits - 1;
                }
            }
        }
    }

    template <typename Container>
    void appendTo(Container& destination) const {
        forEach([&](Int3 coordinate) { destination.push_back(coordinate); });
    }

    template <typename Set>
    void copyTo(Set& destination) const {
        forEach([&](Int3 coordinate) { destination.insert(coordinate); });
    }

private:
    static constexpr std::int32_t pageWidth = 8;
    static constexpr std::size_t bitsPerWord = 64;
    static constexpr std::size_t voxelsPerPage =
        static_cast<std::size_t>(pageWidth * pageWidth * pageWidth);
    static constexpr std::size_t wordsPerPage = voxelsPerPage / bitsPerWord;

    struct Page {
        std::array<std::uint64_t, wordsPerPage> words{};
        std::size_t size{};
    };

    struct Directory {
        std::unordered_map<SpatialCode, std::shared_ptr<Page>> pages;
        std::size_t size{};
    };

    [[nodiscard]] static SpatialCode pageCode(Int3 coordinate) noexcept {
        return spatialEncode({coordinate.x / pageWidth,
                              coordinate.y / pageWidth,
                              coordinate.z / pageWidth});
    }

    [[nodiscard]] static std::pair<std::size_t, std::size_t> localBit(
        Int3 coordinate) noexcept {
        const auto x = static_cast<std::size_t>(coordinate.x % pageWidth);
        const auto y = static_cast<std::size_t>(coordinate.y % pageWidth);
        const auto z = static_cast<std::size_t>(coordinate.z % pageWidth);
        const std::size_t index = x + y * pageWidth + z * pageWidth * pageWidth;
        return {index / bitsPerWord, index % bitsPerWord};
    }

    void detachDirectory() {
        if (!directory_.unique())
            directory_ = std::make_shared<Directory>(*directory_);
    }

    std::shared_ptr<Directory> directory_;
};

} // namespace beyond_the_stars

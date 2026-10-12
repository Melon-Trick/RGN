#pragma once

#include <rgn/world/spatial/voxel_page_layout.h>

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <unordered_map>
#include <utility>

namespace rgn {

class PagedVoxelSet final {
public:
    PagedVoxelSet() : directory_(std::make_shared<Directory>()) {}

    [[nodiscard]] bool contains(Int3 coordinate) const noexcept {
        const auto found = directory_->pages.find(VoxelPageLayout::pageCode(coordinate));
        if (found == directory_->pages.end())
            return false;
        const auto [word, bit] = localBit(coordinate);
        return (found->second->words[word] & (std::uint64_t{1} << bit)) != 0;
    }

    /// Exact occupied x bits for a nonnegative row whose x is page-aligned.
    /// Borrowed synchronous read; no allocation or retained page pointer.
    [[nodiscard]] VoxelPageLayout::RowMask occupiedRowMask(Int3 rowStart) const noexcept {
        const auto found = directory_->pages.find(VoxelPageLayout::pageCode(rowStart));
        if (found == directory_->pages.end())
            return 0;
        const auto [word, bit] = localBit(rowStart);
        return static_cast<VoxelPageLayout::RowMask>((found->second->words[word] >> bit)
                                                   & VoxelPageLayout::fullRowMask);
    }

    [[nodiscard]] bool insert(Int3 coordinate) {
        if (contains(coordinate))
            return false;
        detachDirectory();
        const SpatialCode code = VoxelPageLayout::pageCode(coordinate);
        auto& page = directory_->pages[code];
        if (!page)
            page = std::make_shared<Page>();
        else if (page.use_count() != 1)
            page = std::make_shared<Page>(*page);
        const auto [word, bit] = localBit(coordinate);
        page->words[word] |= std::uint64_t{1} << bit;
        ++page->size;
        ++directory_->size;
        return true;
    }

    [[nodiscard]] std::size_t erase(Int3 coordinate) {
        if (!contains(coordinate))
            return 0;
        detachDirectory();
        const SpatialCode code = VoxelPageLayout::pageCode(coordinate);
        auto found = directory_->pages.find(code);
        if (found == directory_->pages.end() || !found->second)
            return 0;
        if (found->second.use_count() != 1)
            found->second = std::make_shared<Page>(*found->second);
        const auto [word, bit] = localBit(coordinate);
        found->second->words[word] &= ~(std::uint64_t{1} << bit);
        --found->second->size;
        --directory_->size;
        if (found->second->size == 0)
            directory_->pages.erase(found);
        return 1;
    }

    void reserve(std::size_t voxelCapacity) {
        detachDirectory();
        directory_->pages.reserve(voxelCapacity / voxelsPerPage + 1);
    }

    [[nodiscard]] std::size_t size() const noexcept {
        return directory_->size;
    }
    [[nodiscard]] bool empty() const noexcept {
        return directory_->size == 0;
    }
    [[nodiscard]] std::size_t pageCount() const noexcept {
        return directory_->pages.size();
    }

    template <typename Visitor>
    void forEach(Visitor&& visitor) const {
        for (const auto& [code, page] : directory_->pages) {
            for (std::size_t wordIndex = 0; wordIndex < wordsPerPage; ++wordIndex) {
                std::uint64_t bits = page->words[wordIndex];
                while (bits != 0) {
                    const auto bit = static_cast<std::size_t>(std::countr_zero(bits));
                    const std::size_t local = wordIndex * bitsPerWord + bit;
                    visitor(VoxelPageLayout::coordinate(code, local));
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
    static constexpr std::size_t bitsPerWord = 64;
    static constexpr std::size_t voxelsPerPage = VoxelPageLayout::voxelCount;
    static constexpr std::size_t wordsPerPage = voxelsPerPage / bitsPerWord;

    struct Page {
        std::array<std::uint64_t, wordsPerPage> words{};
        std::size_t size{};
    };

    struct Directory {
        std::unordered_map<SpatialCode, std::shared_ptr<Page>> pages;
        std::size_t size{};
    };

    [[nodiscard]] static std::pair<std::size_t, std::size_t> localBit(Int3 coordinate) noexcept {
        const std::size_t index = VoxelPageLayout::localIndex(coordinate);
        return {index / bitsPerWord, index % bitsPerWord};
    }

    void detachDirectory() {
        if (directory_.use_count() != 1)
            directory_ = std::make_shared<Directory>(*directory_);
    }

    std::shared_ptr<Directory> directory_;
};

} // namespace rgn

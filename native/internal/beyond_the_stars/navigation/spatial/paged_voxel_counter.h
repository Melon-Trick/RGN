#pragma once

#include <beyond_the_stars/navigation/spatial/voxel_page_layout.h>

#include <array>
#include <cstddef>
#include <memory>
#include <unordered_map>

namespace beyond_the_stars {

class PagedVoxelCounter final {
public:
    PagedVoxelCounter() : directory_(std::make_shared<Directory>()) {}

    [[nodiscard]] std::size_t value(Int3 coordinate) const noexcept {
        const auto found = directory_->pages.find(VoxelPageLayout::pageCode(coordinate));
        return found == directory_->pages.end()
                   ? 0
                   : found->second->values[VoxelPageLayout::localIndex(coordinate)];
    }

    [[nodiscard]] bool contains(Int3 coordinate) const noexcept {
        return value(coordinate) != 0;
    }

    void increment(Int3 coordinate) {
        detachDirectory();
        const SpatialCode code = VoxelPageLayout::pageCode(coordinate);
        auto& page = directory_->pages[code];
        if (!page)
            page = std::make_shared<Page>();
        else if (page.use_count() != 1)
            page = std::make_shared<Page>(*page);
        auto& count = page->values[VoxelPageLayout::localIndex(coordinate)];
        if (count == 0) {
            ++page->size;
            ++directory_->size;
        }
        ++count;
    }

    [[nodiscard]] bool decrement(Int3 coordinate) {
        if (!contains(coordinate))
            return false;
        detachDirectory();
        const SpatialCode code = VoxelPageLayout::pageCode(coordinate);
        auto found = directory_->pages.find(code);
        if (found == directory_->pages.end() || !found->second)
            return false;
        if (found->second.use_count() != 1)
            found->second = std::make_shared<Page>(*found->second);
        auto& count = found->second->values[VoxelPageLayout::localIndex(coordinate)];
        --count;
        if (count == 0) {
            --found->second->size;
            --directory_->size;
            if (found->second->size == 0)
                directory_->pages.erase(found);
        }
        return true;
    }

    [[nodiscard]] std::size_t size() const noexcept {
        return directory_->size;
    }

    template <typename Visitor>
    void forEach(Visitor&& visitor) const {
        for (const auto& [code, page] : directory_->pages) {
            for (std::size_t index = 0; index < voxelsPerPage; ++index) {
                const std::size_t count = page->values[index];
                if (count == 0)
                    continue;
                visitor(VoxelPageLayout::coordinate(code, index), count);
            }
        }
    }

private:
    static constexpr std::size_t voxelsPerPage = VoxelPageLayout::voxelCount;

    struct Page {
        std::array<std::size_t, voxelsPerPage> values{};
        std::size_t size{};
    };

    struct Directory {
        std::unordered_map<SpatialCode, std::shared_ptr<Page>> pages;
        std::size_t size{};
    };

    void detachDirectory() {
        if (directory_.use_count() != 1)
            directory_ = std::make_shared<Directory>(*directory_);
    }

    std::shared_ptr<Directory> directory_;
};

} // namespace beyond_the_stars

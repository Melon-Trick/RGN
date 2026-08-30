#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <unordered_map>
#include <utility>

namespace beyond_the_stars {

template <typename Value>
class PagedSpatialMap final {
public:
    PagedSpatialMap() : directory_(std::make_shared<Directory>()) {}

    [[nodiscard]] std::optional<Value> get(SpatialCode key) const {
        const auto page = directory_->pages.find(pageKey(key));
        if (page == directory_->pages.end())
            return std::nullopt;
        const auto value = page->second->values.find(key);
        return value == page->second->values.end() ? std::nullopt
                                                   : std::optional<Value>{value->second};
    }

    void set(SpatialCode key, Value value) {
        if (const auto current = get(key); current && *current == value)
            return;
        detachDirectory();
        auto& page = directory_->pages[pageKey(key)];
        if (!page)
            page = std::make_shared<Page>();
        else if (page.use_count() != 1)
            page = std::make_shared<Page>(*page);
        const auto [iterator, inserted] = page->values.insert_or_assign(key, value);
        static_cast<void>(iterator);
        if (inserted)
            ++directory_->size;
    }

    [[nodiscard]] std::size_t erase(SpatialCode key) {
        if (!get(key))
            return 0;
        detachDirectory();
        const SpatialCode pageCode = pageKey(key);
        auto page = directory_->pages.find(pageCode);
        if (page == directory_->pages.end() || !page->second)
            return 0;
        if (page->second.use_count() != 1)
            page->second = std::make_shared<Page>(*page->second);
        page->second->values.erase(key);
        --directory_->size;
        if (page->second->values.empty())
            directory_->pages.erase(page);
        return 1;
    }

    [[nodiscard]] std::size_t size() const noexcept {
        return directory_->size;
    }

    template <typename Visitor>
    void forEach(Visitor&& visitor) const {
        for (const auto& [pageCode, page] : directory_->pages) {
            static_cast<void>(pageCode);
            for (const auto& [key, value] : page->values)
                visitor(key, value);
        }
    }

    void swap(PagedSpatialMap& other) noexcept {
        directory_.swap(other.directory_);
    }

private:
    static constexpr unsigned pageShift = 9;

    struct Page {
        std::unordered_map<SpatialCode, Value> values;
    };

    struct Directory {
        std::unordered_map<SpatialCode, std::shared_ptr<Page>> pages;
        std::size_t size{};
    };

    [[nodiscard]] static SpatialCode pageKey(SpatialCode key) noexcept {
        return key >> pageShift;
    }

    void detachDirectory() {
        if (directory_.use_count() != 1)
            directory_ = std::make_shared<Directory>(*directory_);
    }

    std::shared_ptr<Directory> directory_;
};

} // namespace beyond_the_stars

#pragma once
#include <cstdint>
#include <filesystem>
#include <future>
#include <memory>
#include <optional>
#include <string>

#include <bts_editor/document.h>
#include <bts_editor/runner.h>

namespace bts_editor {
struct PreparedScene {
    std::unique_ptr<Document> imported;
    std::unique_ptr<Runner> runner;
    std::string error;
    std::uint64_t revision{};
    double importMs{};
};
// One independent worker; publication and revision checks belong to the UI thread.
class SceneJob {
public:
    [[nodiscard]] bool active() const {
        return pending_.valid();
    }
    bool build(const Document& document);
    bool import(const std::filesystem::path& path, std::uint64_t revision);
    std::optional<PreparedScene> poll();

private:
    std::future<PreparedScene> pending_;
};
} // namespace bts_editor

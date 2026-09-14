#pragma once
#include <filesystem>
#include <memory>
#include <optional>
#include <string_view>

namespace bts_editor {
[[nodiscard]] std::filesystem::path pathFromUtf8(std::string_view value);
enum class FileAction {
    importScene,
    saveScene,
    saveReport
};
struct FileSelection {
    FileAction action;
    std::filesystem::path path;
};
class FileDialog {
public:
    FileDialog();
    ~FileDialog();
    FileDialog(const FileDialog&) = delete;
    FileDialog& operator=(const FileDialog&) = delete;
    FileDialog(FileDialog&&) = delete;
    FileDialog& operator=(FileDialog&&) = delete;
    [[nodiscard]] bool active() const;
    void request(FileAction action, const std::filesystem::path& current);
    [[nodiscard]] std::optional<FileSelection> poll();

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation_;
};
} // namespace bts_editor

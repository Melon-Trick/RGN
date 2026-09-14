#include <filesystem>
#include <functional> // IWYU pragma: keep -- upstream PFD requires std::function on Windows.
#include <memory>
#include <optional>
#include <portable-file-dialogs.h>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include <bts_editor/file_dialog.h>

namespace bts_editor {
std::filesystem::path pathFromUtf8(std::string_view value) {
    return {std::u8string(value.begin(), value.end())};
}
struct FileDialog::Implementation {
    FileAction action{FileAction::saveScene};
    std::unique_ptr<pfd::open_file> open;
    std::unique_ptr<pfd::save_file> save;
};
FileDialog::FileDialog() : implementation_(std::make_unique<Implementation>()) {}
FileDialog::~FileDialog() {
    if (implementation_->open)
        implementation_->open->kill();
    if (implementation_->save)
        implementation_->save->kill();
}
bool FileDialog::active() const {
    return implementation_->open || implementation_->save;
}
void FileDialog::request(FileAction action, const std::filesystem::path& current) {
    if (active())
        return;
    if (!pfd::settings::available())
        throw std::runtime_error(
            "Dialogue de fichiers indisponible : installer Zenity ou KDialog sous Linux");
    auto path = std::filesystem::absolute(current.empty() ? "navigation-scene.json" : current);
    implementation_->action = action;
    if (action != FileAction::importScene) {
        path.replace_extension(".json");
        const auto utf8 = path.u8string();
        implementation_->save = std::make_unique<pfd::save_file>(
            action == FileAction::saveReport ? "Exporter le rapport" : "Enregistrer la scene",
            std::string(utf8.begin(), utf8.end()),
            std::vector<std::string>{"Scene JSON", "*.json"});
    } else {
        const auto utf8 = path.parent_path().u8string();
        implementation_->open = std::make_unique<pfd::open_file>(
            "Importer un terrain ou une scene",
            std::string(utf8.begin(), utf8.end()),
            std::vector<std::string>{
                "Terrains et scenes", "*.obj *.json *.btscase", "Tous les fichiers", "*"});
    }
}
std::optional<FileSelection> FileDialog::poll() {
    if (implementation_->open && implementation_->open->ready(0)) {
        const auto paths = implementation_->open->result();
        implementation_->open.reset();
        if (!paths.empty())
            return FileSelection{FileAction::importScene, pathFromUtf8(paths.front())};
    }
    if (implementation_->save && implementation_->save->ready(0)) {
        const auto path = implementation_->save->result();
        implementation_->save.reset();
        if (!path.empty())
            return FileSelection{implementation_->action, pathFromUtf8(path)};
    }
    return std::nullopt;
}
} // namespace bts_editor

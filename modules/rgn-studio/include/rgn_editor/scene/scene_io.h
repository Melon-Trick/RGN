#pragma once
#include <filesystem>

namespace rgn_editor {
struct Document;
[[nodiscard]] Document loadDocument(const std::filesystem::path& path);
void saveDocument(const Document& document, const std::filesystem::path& path);
} // namespace rgn_editor

#pragma once
#include <filesystem>

namespace bts_editor {
struct Document;
[[nodiscard]] Document loadDocument(const std::filesystem::path& path);
void saveDocument(const Document& document, const std::filesystem::path& path);
} // namespace bts_editor

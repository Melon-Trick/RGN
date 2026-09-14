#pragma once
#include <filesystem>

#include <nlohmann/json_fwd.hpp>

namespace bts_editor {
struct Document;
[[nodiscard]] nlohmann::json documentJson(const Document& document);
void writeJson(const nlohmann::json& data, const std::filesystem::path& path);
} // namespace bts_editor

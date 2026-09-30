#pragma once
#include <filesystem>

#include <nlohmann/json_fwd.hpp>

namespace bts_editor {
void writeJson(const nlohmann::json& data, const std::filesystem::path& path);
} // namespace bts_editor

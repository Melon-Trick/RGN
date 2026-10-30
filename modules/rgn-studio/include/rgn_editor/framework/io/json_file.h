#pragma once
#include <filesystem>

#include <nlohmann/json_fwd.hpp>

namespace rgn_editor {
void writeJson(const nlohmann::json& data, const std::filesystem::path& path);
} // namespace rgn_editor

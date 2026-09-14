#pragma once
#include <filesystem>

#include <bts_editor/document.h>
namespace bts_minecraft {
// Reads the existing Java codec; host axis conversion stays outside native navigation.
[[nodiscard]] bts_editor::Document importReplayCase(const std::filesystem::path& path);
} // namespace bts_minecraft

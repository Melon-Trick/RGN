#pragma once
#include <filesystem>
namespace rgn_editor {
// Captures the actual native framebuffer as a portable PPM, without UI automation.
bool captureFrame(const std::filesystem::path& path);
} // namespace rgn_editor

#pragma once

#include <nlohmann/json_fwd.hpp>

namespace rgn_editor {
struct Document;
[[nodiscard]] nlohmann::json documentJson(const Document& document);
} // namespace rgn_editor

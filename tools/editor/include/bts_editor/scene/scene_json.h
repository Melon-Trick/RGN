#pragma once

#include <nlohmann/json_fwd.hpp>

namespace bts_editor {
struct Document;
[[nodiscard]] nlohmann::json documentJson(const Document& document);
} // namespace bts_editor

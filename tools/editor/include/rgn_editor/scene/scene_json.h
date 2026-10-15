#pragma once

#include <nlohmann/json_fwd.hpp>

namespace rgn_editor {
/// Schema 4 persists an independent reservation departure cadence. Older schemas
/// without that field retain their fixed simulation cadence when loaded and saved.
inline constexpr unsigned editorSceneSchemaVersion = 4;
inline constexpr unsigned actorLocomotionSceneSchemaVersion = 3;
struct Document;
[[nodiscard]] nlohmann::json documentJson(const Document& document);
} // namespace rgn_editor

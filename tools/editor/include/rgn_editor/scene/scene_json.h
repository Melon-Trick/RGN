#pragma once

#include <nlohmann/json_fwd.hpp>

namespace rgn_editor {
/// Schema 5 persists independently owned guidance routing. Older readers must refuse
/// this version instead of silently ignoring the requested algorithm/backend/quotas.
inline constexpr unsigned editorSceneSchemaVersion = 5;
/// Schema 4 introduced independent departure cadence; this migration boundary must
/// remain stable when later formats are added.
inline constexpr unsigned reservationCadenceSceneSchemaVersion = 4;
inline constexpr unsigned actorLocomotionSceneSchemaVersion = 3;
struct Document;
[[nodiscard]] nlohmann::json documentJson(const Document& document);
} // namespace rgn_editor

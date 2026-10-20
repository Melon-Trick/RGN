#pragma once

#include <nlohmann/json_fwd.hpp>

namespace rgn_editor {
/// Schema 6 persists explicit ordered prediction grants. Older readers must refuse
/// the scene rather than silently discard an authorization/behavior selection.
inline constexpr unsigned editorSceneSchemaVersion = 6;
/// Schema 5 introduced independently owned guidance routing; retain its read boundary.
inline constexpr unsigned stationaryRoutingSceneSchemaVersion = 5;
/// Schema 4 introduced independent departure cadence; this migration boundary must
/// remain stable when later formats are added.
inline constexpr unsigned reservationCadenceSceneSchemaVersion = 4;
inline constexpr unsigned actorLocomotionSceneSchemaVersion = 3;
struct Document;
[[nodiscard]] nlohmann::json documentJson(const Document& document);
} // namespace rgn_editor

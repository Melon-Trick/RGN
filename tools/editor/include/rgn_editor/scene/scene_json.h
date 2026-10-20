#pragma once

#include <nlohmann/json_fwd.hpp>

namespace rgn_editor {
/// Schema 7 persists explicit visibility policy; older readers refuse it instead
/// of silently discarding the caller's representation/compute selection.
inline constexpr unsigned editorSceneSchemaVersion = 7;
/// Schema 6 introduced explicit ordered prediction grants.
inline constexpr unsigned movementPreparationSceneSchemaVersion = 6;
/// Schema 5 introduced independently owned guidance routing; retain its read boundary.
inline constexpr unsigned stationaryRoutingSceneSchemaVersion = 5;
/// Schema 4 introduced independent departure cadence; this migration boundary must
/// remain stable when later formats are added.
inline constexpr unsigned reservationCadenceSceneSchemaVersion = 4;
inline constexpr unsigned actorLocomotionSceneSchemaVersion = 3;
struct Document;
[[nodiscard]] nlohmann::json documentJson(const Document& document);
} // namespace rgn_editor

#pragma once

#include <nlohmann/json_fwd.hpp>

namespace rgn_editor {
/// Schema 12 persists explicit permission to project authored action accesses.
/// Older readers refuse instead of silently restoring the two-cell allowance.
inline constexpr unsigned editorSceneSchemaVersion = 12;
/// Schema 11 persists user-owned Studio host-action settings. Older readers refuse
/// instead of silently discarding timeout, preflight budgets or physical envelope choices.
inline constexpr unsigned hostActionSettingsSceneSchemaVersion = 11;
/// Schema 10 persists explicit collective preparation grants and ordered modes.
/// Loading never invokes a grant; retain its read boundary.
inline constexpr unsigned collectivePreparationSceneSchemaVersion = 10;
/// Schema 9 persists explicit exact reserved execution permission and controls.
/// Older readers must refuse instead of discarding that execution choice.
inline constexpr unsigned reservedExecutionSceneSchemaVersion = 9;
/// Schema 8 introduced recording and physical-publication workspace limits.
inline constexpr unsigned actorPublicationSceneSchemaVersion = 8;
/// Schema 7 introduced explicit visibility policy.
inline constexpr unsigned stationaryVisibilitySceneSchemaVersion = 7;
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

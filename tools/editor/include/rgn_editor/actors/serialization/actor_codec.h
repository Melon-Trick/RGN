#pragma once
#include <string>
#include <vector>

#include <nlohmann/json_fwd.hpp>
#include <rgn_editor/actors/definition.h>

namespace rgn_editor {
[[nodiscard]] ActorDefinition actorFromJson(const nlohmann::json& data, bool legacyFlight);
[[nodiscard]] nlohmann::json actorDefinitionsJson(const std::vector<ActorDefinition>& actors);
/// Ordered canonical values shared by persistence and continuation admission.
[[nodiscard]] std::string actorConfiguration(const std::vector<ActorDefinition>& actors);
} // namespace rgn_editor

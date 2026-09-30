#pragma once
#include <string>
#include <vector>

#include <bts_editor/actors/definition.h>
#include <nlohmann/json_fwd.hpp>

namespace bts_editor {
[[nodiscard]] ActorDefinition actorFromJson(const nlohmann::json& data, bool legacyFlight);
[[nodiscard]] nlohmann::json actorDefinitionsJson(const std::vector<ActorDefinition>& actors);
/// Ordered canonical values shared by persistence and continuation admission.
[[nodiscard]] std::string actorConfiguration(const std::vector<ActorDefinition>& actors);
} // namespace bts_editor

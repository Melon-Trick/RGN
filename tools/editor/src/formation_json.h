#pragma once

#include <stdexcept>

#include <bts_editor/formation_program.h>
#include <nlohmann/json.hpp>

#include "value_json.h"

namespace beyond_the_stars {
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(NavigationFormationSettings,
                                                maximumAgents,
                                                maximumSlots,
                                                maximumEvaluations,
                                                shape,
                                                columns,
                                                spacing,
                                                corridorWidth,
                                                clearanceMargin,
                                                switchPenalty,
                                                maximumAssignments)
} // namespace beyond_the_stars

namespace bts_editor {
inline void to_json(nlohmann::json& json, const FormationProgram& value) {
    json = {{"enabled", value.enabled},
            {"settings", value.settings},
            {"origin", jsonValue(value.frame.translation)},
            {"forward", jsonValue(value.frame.forward)},
            {"up", jsonValue(value.frame.up)},
            {"slots", nlohmann::json::array()}};
    for (const auto& slot : value.slots)
        json["slots"].push_back({{"id", slot.id},
                                 {"position", jsonValue(slot.position)},
                                 {"clearance", slot.clearance}});
}
inline void from_json(const nlohmann::json& json, FormationProgram& value) {
    FormationProgram parsed;
    parsed.enabled = json.value("enabled", false);
    if (json.contains("settings"))
        json.at("settings").get_to(parsed.settings);
    for (const auto& [name, target] : {std::pair{"origin", &parsed.frame.translation},
                                       std::pair{"forward", &parsed.frame.forward},
                                       std::pair{"up", &parsed.frame.up}})
        if (json.contains(name))
            readJsonValue(json.at(name), *target);
    if (json.contains("slots")) {
        if (!json.at("slots").is_array() || json.at("slots").size() > parsed.settings.maximumSlots)
            throw std::invalid_argument("Formation : plafond de places");
        for (const auto& row : json.at("slots")) {
            beyond_the_stars::NavigationFormationSlot slot;
            slot.id = row.at("id").get<std::uint64_t>();
            readJsonValue(row.at("position"), slot.position);
            slot.clearance = row.at("clearance").get<float>();
            if (!slot.valid())
                throw std::invalid_argument("Formation : place invalide");
            parsed.slots.push_back(slot);
        }
    }
    if (!parsed.settings.valid() || !parsed.frame.valid())
        throw std::invalid_argument("Formation : configuration invalide");
    value = std::move(parsed);
}
} // namespace bts_editor

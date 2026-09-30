#pragma once

#include <stdexcept>

#include <bts_editor/formation_program.h>
#include <nlohmann/json.hpp>

#include "settings_json.h"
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
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(NavigationMovingFormationSettings,
                                                mode,
                                                executionMode,
                                                fitting,
                                                smoothing,
                                                maximumRetimingPasses,
                                                retimingScale,
                                                maximumProbeDistance,
                                                probeResolution,
                                                lookAheadDistance,
                                                maximumFrames,
                                                maximumChecks)
} // namespace beyond_the_stars

namespace bts_editor {
inline void to_json(nlohmann::json& json, const FormationProgram& value) {
    json = {{"enabled", value.enabled},
            {"settings", value.settings},
            {"moving", value.moving},
            {"motion", value.motion},
            {"guide", nlohmann::json::array()},
            {"origin", jsonValue(value.frame.translation)},
            {"forward", jsonValue(value.frame.forward)},
            {"up", jsonValue(value.frame.up)},
            {"slots", nlohmann::json::array()}};
    for (const auto& frame : value.guide)
        json["guide"].push_back({{"origin", jsonValue(frame.translation)},
                                 {"forward", jsonValue(frame.forward)},
                                 {"up", jsonValue(frame.up)}});
    for (const auto& slot : value.slots)
        json["slots"].push_back({{"id", slot.id},
                                 {"position", jsonValue(slot.position)},
                                 {"clearance", slot.clearance}});
}
inline void from_json(const nlohmann::json& json, FormationProgram& value) {
    FormationProgram parsed;
    parsed.enabled = json.value("enabled", false);
    parsed.moving = json.value("moving", false);
    if (json.contains("motion"))
        json.at("motion").get_to(parsed.motion);
    if (json.contains("guide")) {
        const auto& rows = json.at("guide");
        if (!rows.is_array() || rows.size() > parsed.motion.maximumFrames)
            throw std::invalid_argument("Formation mobile : plafond de guides");
        for (const auto& row : rows) {
            beyond_the_stars::NavigationTransform frame;
            readJsonValue(row.at("origin"), frame.translation);
            if (row.contains("forward"))
                readJsonValue(row.at("forward"), frame.forward);
            if (row.contains("up"))
                readJsonValue(row.at("up"), frame.up);
            if (!frame.valid())
                throw std::invalid_argument("Formation mobile : repere invalide");
            parsed.guide.push_back(frame);
        }
    }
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
    if (!parsed.settings.valid() || !parsed.frame.valid() || !parsed.motion.valid())
        throw std::invalid_argument("Formation : configuration invalide");
    value = std::move(parsed);
}
} // namespace bts_editor

#pragma once

#include <stdexcept>

#include <nlohmann/json.hpp>
#include <rgn_editor/formation_program.h>

#include "settings_json.h"
#include "value_json.h"

namespace rgn {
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
} // namespace rgn

namespace rgn_editor {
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
namespace formation_json_detail {
// All stages borrow JSON and one PRIVATE candidate, synchronously. Refusal
// propagates its original exception; only from_json publishes by final move.
inline void readGuide(const nlohmann::json& json, FormationProgram& parsed) {
    if (json.contains("guide")) {
        const auto& rows = json.at("guide");
        if (!rows.is_array() || rows.size() > parsed.motion.maximumFrames)
            throw std::invalid_argument("Formation mobile : plafond de guides");
        for (const auto& row : rows) {
            rgn::NavigationTransform frame;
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
}
inline void readSlots(const nlohmann::json& json, FormationProgram& parsed) {
    if (json.contains("slots")) {
        if (!json.at("slots").is_array() || json.at("slots").size() > parsed.settings.maximumSlots)
            throw std::invalid_argument("Formation : plafond de places");
        for (const auto& row : json.at("slots")) {
            rgn::NavigationFormationSlot slot;
            slot.id = row.at("id").get<std::uint64_t>();
            readJsonValue(row.at("position"), slot.position);
            slot.clearance = row.at("clearance").get<float>();
            if (!slot.valid())
                throw std::invalid_argument("Formation : place invalide");
            parsed.slots.push_back(slot);
        }
    }
}
inline void readFrame(const nlohmann::json& json, FormationProgram& parsed) {
    for (const auto& [name, target] : {std::pair{"origin", &parsed.frame.translation},
                                       std::pair{"forward", &parsed.frame.forward},
                                       std::pair{"up", &parsed.frame.up}})
        if (json.contains(name))
            readJsonValue(json.at(name), *target);
}
} // namespace formation_json_detail
inline void from_json(const nlohmann::json& json, FormationProgram& value) {
    FormationProgram parsed;
    parsed.enabled = json.value("enabled", false);
    parsed.moving = json.value("moving", false);
    if (json.contains("motion"))
        json.at("motion").get_to(parsed.motion);
    formation_json_detail::readGuide(json, parsed);
    if (json.contains("settings"))
        json.at("settings").get_to(parsed.settings);
    formation_json_detail::readFrame(json, parsed);
    formation_json_detail::readSlots(json, parsed);
    if (!parsed.settings.valid() || !parsed.frame.valid() || !parsed.motion.valid())
        throw std::invalid_argument("Formation : configuration invalide");
    value = std::move(parsed);
}
} // namespace rgn_editor

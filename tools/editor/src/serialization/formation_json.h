#pragma once

#include <stdexcept>

#include <nlohmann/json.hpp>
#include <rgn_editor/formation_program.h>

#include "keys/formation_keys.h"
#include "settings_json.h"
#include "value_json.h"

namespace rgn_editor {
namespace formation_fields = rgn_editor::serialization_keys::formation;
} // namespace rgn_editor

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
    json = {{formation_fields::enabled, value.enabled},
            {formation_fields::settings, value.settings},
            {formation_fields::moving, value.moving},
            {formation_fields::motion, value.motion},
            {formation_fields::guide, nlohmann::json::array()},
            {formation_fields::origin, jsonValue(value.frame.translation)},
            {formation_fields::forward, jsonValue(value.frame.forward)},
            {formation_fields::up, jsonValue(value.frame.up)},
            {formation_fields::slots, nlohmann::json::array()}};
    for (const auto& frame : value.guide)
        json[formation_fields::guide].push_back(
            {{formation_fields::origin, jsonValue(frame.translation)},
             {formation_fields::forward, jsonValue(frame.forward)},
             {formation_fields::up, jsonValue(frame.up)}});
    for (const auto& slot : value.slots)
        json[formation_fields::slots].push_back(
            {{formation_fields::id, slot.id},
             {formation_fields::position, jsonValue(slot.position)},
             {formation_fields::clearance, slot.clearance}});
}
namespace formation_json_detail {
// All stages borrow JSON and one PRIVATE candidate, synchronously. Refusal
// propagates its original exception; only from_json publishes by final move.
inline void readGuide(const nlohmann::json& json, FormationProgram& parsed) {
    if (json.contains(formation_fields::guide)) {
        const auto& rows = json.at(formation_fields::guide);
        if (!rows.is_array() || rows.size() > parsed.motion.maximumFrames)
            throw std::invalid_argument("Formation mobile : plafond de guides");
        for (const auto& row : rows) {
            rgn::NavigationTransform frame;
            readJsonValue(row.at(formation_fields::origin), frame.translation);
            if (row.contains(formation_fields::forward))
                readJsonValue(row.at(formation_fields::forward), frame.forward);
            if (row.contains(formation_fields::up))
                readJsonValue(row.at(formation_fields::up), frame.up);
            if (!frame.valid())
                throw std::invalid_argument("Formation mobile : repere invalide");
            parsed.guide.push_back(frame);
        }
    }
}
inline void readSlots(const nlohmann::json& json, FormationProgram& parsed) {
    if (json.contains(formation_fields::slots)) {
        if (!json.at(formation_fields::slots).is_array()
            || json.at(formation_fields::slots).size() > parsed.settings.maximumSlots)
            throw std::invalid_argument("Formation : plafond de places");
        for (const auto& row : json.at(formation_fields::slots)) {
            rgn::NavigationFormationSlot slot;
            slot.id = row.at(formation_fields::id).get<std::uint64_t>();
            readJsonValue(row.at(formation_fields::position), slot.position);
            slot.clearance = row.at(formation_fields::clearance).get<float>();
            if (!slot.valid())
                throw std::invalid_argument("Formation : place invalide");
            parsed.slots.push_back(slot);
        }
    }
}
inline void readFrame(const nlohmann::json& json, FormationProgram& parsed) {
    for (const auto& [name, target] :
         {std::pair{formation_fields::origin, &parsed.frame.translation},
          std::pair{formation_fields::forward, &parsed.frame.forward},
          std::pair{formation_fields::up, &parsed.frame.up}})
        if (json.contains(name))
            readJsonValue(json.at(name), *target);
}
} // namespace formation_json_detail
inline void from_json(const nlohmann::json& json, FormationProgram& value) {
    FormationProgram parsed;
    parsed.enabled = json.value(formation_fields::enabled, false);
    parsed.moving = json.value(formation_fields::moving, false);
    if (json.contains(formation_fields::motion))
        json.at(formation_fields::motion).get_to(parsed.motion);
    formation_json_detail::readGuide(json, parsed);
    if (json.contains(formation_fields::settings))
        json.at(formation_fields::settings).get_to(parsed.settings);
    formation_json_detail::readFrame(json, parsed);
    formation_json_detail::readSlots(json, parsed);
    if (!parsed.settings.valid() || !parsed.frame.valid() || !parsed.motion.valid())
        throw std::invalid_argument("Formation : configuration invalide");
    value = std::move(parsed);
}
} // namespace rgn_editor

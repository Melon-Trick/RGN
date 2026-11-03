#include <rgn/navigation/foundation/navigation_domain.h>

#include <atomic>
#include <exception>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <vector>

#include <nlohmann/json.hpp>
#include <nlohmann/json_fwd.hpp>
#include <rgn_editor/actors/behavior/behavior.h>
#include <rgn_editor/actors/serialization/actor_codec.h>

#include "action_projection_contracts.h"
#include "assertions.h"

int main() {
    using namespace rgn_editor;
    using editor_tests::require;
    try {
        editor_tests::actionCapabilityDefaults();
        editor_tests::actionProjectionContracts();
        nlohmann::json minimal{{"start", {0, 0, 0}}, {"goal", {4, 0, 0}}};
        const auto ground = actorFromJson(minimal, false);
        const auto flight = actorFromJson(minimal, true);
        require(ground.navigationDomain == rgn::navigation_domains::ground
                    && flight.navigationDomain == rgn::navigation_domains::volume
                    && flight.profile.domains.allows(rgn::navigation_domains::volume),
                "legacy flight scenes retain their domain and permissions");
        auto explicitPermissions = minimal;
        explicitPermissions["profile"]["radius"] = .4F;
        explicitPermissions["profile"]["domains"] = {rgn::navigation_domains::ground.value()};
        require(!actorFromJson(explicitPermissions, true)
                     .profile.domains.allows(rgn::navigation_domains::volume),
                "explicit ground-only permissions override legacy world flight");
        auto defaultQuery = minimal;
        defaultQuery["query"] = nlohmann::json::object();
        require(actorFromJson(defaultQuery, false).query.postProcessing.maximumCorridorCells
                    == 4096,
                "old query values preserve Studio corridor capture defaults");

        for (const auto* field : {"maximumNodes", "maximumPortals", "maximumExpansions"}) {
            for (const auto& invalid :
                 {nlohmann::json(-1), nlohmann::json(.5), nlohmann::json(true)}) {
                auto candidate = minimal;
                candidate["incremental"][field] = invalid;
                bool rejected{};
                try {
                    static_cast<void>(actorFromJson(candidate, false));
                } catch (const std::exception&) {
                    rejected = true;
                }
                require(rejected, "actor routing counts reject signed wrap and lossy conversion");
            }
        }

        std::vector<ActorDefinition> actors;
        for (int mode = 0; mode < static_cast<int>(BehaviorKind::count); ++mode) {
            ActorDefinition actor;
            actor.behavior.kind = static_cast<BehaviorKind>(mode);
            actor.behavior.points = {{1, 2, 3}, {4, 5, 6}};
            actor.capabilities.jumpRise = static_cast<float>(mode) + 1;
            actor.profile.radius = .3F + static_cast<float>(mode) * .01F;
            actors.push_back(actor);
        }
        const auto encoded = actorDefinitionsJson(actors);
        std::vector<ActorDefinition> decoded;
        for (const auto& value : encoded)
            decoded.push_back(actorFromJson(value, false));
        require(actorConfiguration(decoded) == actorConfiguration(actors),
                "every behavior and individual capability round-trips in order");
        for (const auto& invalid :
             {nlohmann::json{{"body", -1}},
              nlohmann::json{{"navigation_domain", "unknown"}},
              nlohmann::json{{"profile", {{"domains", nlohmann::json::array()}}}},
              nlohmann::json{{"start", {0, std::numeric_limits<float>::infinity(), 0}}},
              nlohmann::json{{"query", {{"execution", nlohmann::json::object()}}}}}) {
            auto candidate = minimal;
            candidate.update(invalid);
            bool refused = false;
            try {
                static_cast<void>(actorFromJson(candidate, false));
            } catch (const std::exception&) {
                refused = true;
            }
            require(refused, "invalid actor input is refused before publication");
        }
        actors.front().query.execution.cancellationFlag = std::make_shared<std::atomic_bool>();
        bool refused = false;
        try {
            static_cast<void>(actorConfiguration(actors));
        } catch (const std::runtime_error&) {
            refused = true;
        }
        require(refused, "session execution controls cannot become persisted scene data");
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}

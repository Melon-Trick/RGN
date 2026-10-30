#pragma once

#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/scenario.h>

#include <array>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

#include <nlohmann/json.hpp>

namespace rgn::test_lab::test {
inline ScenarioLoadResult decodeActuationFixture(const nlohmann::json& data,
                                                 const std::filesystem::path& owner,
                                                 const std::string& label) {
    std::filesystem::create_directories(owner);
    const auto path = owner / (label + ".json");
    std::ofstream output(path);
    output << data.dump(2) << '\n';
    output.close();
    if (!output)
        throw std::runtime_error("configured scenario fixture write failed");
    return loadScenario(path);
}

inline void scenarioActuationContracts(const std::filesystem::path& source,
                                      const std::filesystem::path& owner) {
    std::ifstream input(source);
    const auto original = nlohmann::json::parse(input);
    auto omitted = original;
    omitted.erase("gravity");
    omitted["agent"].erase("linear_damping");
    omitted["agent"].erase("maximum_linear_velocity");
    const auto defaults = decodeActuationFixture(omitted, owner, "omitted");
    if (!defaults || defaults.scenario.gravity != Vec3{0, 0, -9.81F}
        || defaults.scenario.agent.linearDamping != .2F
        || defaults.scenario.agent.maximumLinearVelocity != 500.F)
        throw std::runtime_error("omitted physical settings must preserve the historical values");
    std::size_t selected{};
    for (float scale : {.5F, 1.F, 2.F})
        for (const auto axis : {Vec3{1, 0, 0}, Vec3{0, 1, 0}, Vec3{0, 0, 1}})
            for (float sign : {-1.F, 1.F}) {
                auto data = omitted;
                const auto gravity = axis * (sign * 3 * scale);
                data["gravity"] = {gravity.x, gravity.y, gravity.z};
                data["agent"]["linear_damping"] = .375F * scale;
                data["agent"]["maximum_linear_velocity"] = 2 * scale;
                const auto parsed = decodeActuationFixture(data, owner, "selected-" + std::to_string(selected));
                if (!parsed || parsed.scenario.gravity != gravity
                    || parsed.scenario.agent.linearDamping != .375F * scale
                    || parsed.scenario.agent.maximumLinearVelocity != 2 * scale)
                    throw std::runtime_error("scenario loader must retain the explicit actuation choices");
                ++selected;
            }
    std::size_t refusals{};
    const auto refuses = [&](const nlohmann::json& data) {
        if (decodeActuationFixture(data, owner, "refused-" + std::to_string(refusals)))
            throw std::runtime_error("invalid physical scenario setting was admitted");
        ++refusals;
    };
    for (const char* key : {"linear_damping", "maximum_linear_velocity"}) {
        auto data = omitted;
        data["agent"][key] = -1;
        refuses(data);
        for (double sign : {-1., 1.}) {
            data["agent"][key] = sign * 1.e100;
            refuses(data);
        }
    }
    for (std::size_t axis = 0; axis < 3; ++axis)
        for (double sign : {-1., 1.}) {
            auto data = omitted;
            data["gravity"] = {0, 0, 0};
            data["gravity"][axis] = sign * 1.e100;
            refuses(data);
        }
    const std::array<nlohmann::json, 5> invalidVectors{
        nullptr, "invalid", nlohmann::json::array(), nlohmann::json::array({0, 0}),
        nlohmann::json::array({0, 0, 0, 0})};
    for (const auto& value : invalidVectors) {
        auto data = omitted;
        data["gravity"] = value;
        refuses(data);
    }
    std::cout << "scenario_actuation_omitted=1 selected=" << selected << " refused=" << refusals << '\n';
    if (selected != 18 || refusals != 17)
        throw std::runtime_error("incomplete physical configuration decoding matrix");
}
} // namespace rgn::test_lab::test

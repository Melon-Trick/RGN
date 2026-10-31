#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/lab_runner.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>

#include <nlohmann/json.hpp>
#include <nlohmann/json_fwd.hpp>

#include "support/scenario_actuation_contract.h"
#include "support/update_witness.h"
#include "support/world_attempt_contract.h"

namespace {
using namespace rgn::test_lab;
using namespace rgn::test_lab::support;

void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}

nlohmann::json readJson(const std::filesystem::path& path) {
    std::ifstream input(path);
    require(static_cast<bool>(input), "composed report exists");
    return nlohmann::json::parse(input);
}

nlohmann::json lastRecord(const std::filesystem::path& path) {
    std::ifstream input(path);
    require(static_cast<bool>(input), "composed telemetry exists");
    std::string line;
    nlohmann::json last;
    while (std::getline(input, line))
        if (!line.empty())
            last = nlohmann::json::parse(line);
    require(!last.is_null(), "composed telemetry is not empty");
    return last;
}

bool samePosition(const nlohmann::json& value, rgn::Vec3 expected) {
    return value.at("x").get<float>() == expected.x && value.at("y").get<float>() == expected.y
           && value.at("z").get<float>() == expected.z;
}

struct FailureAudit {
    std::size_t cases{};
    std::size_t finiteMismatches{};
    std::size_t clockMismatches{};
    std::size_t frameMismatches{};
    std::size_t eventMismatches{};
    std::size_t stationaryCompleted{};
};

void failedJourney(FailureAudit& audit,
                   const std::filesystem::path& source,
                   const std::filesystem::path& output,
                   UpdateError error,
                   std::size_t ordinal,
                   float interval) {
    auto document = readJson(source);
    document["time_step"] = interval;
    const auto inputPath = output / "input.json";
    std::filesystem::create_directories(output);
    {
        std::ofstream file(inputPath);
        file << document.dump();
        require(static_cast<bool>(file), "fixture saved");
    }
    auto& witness = updateWitness();
    witness = {};
    witness.injected = error;
    witness.faultAtCall = ordinal;
    require(runLab({inputPath, output}) == 1, "physical refusal remains a failed run");
    const auto summary = readJson(output / "summary.json");
    require(!summary.at("passed").get<bool>()
                && summary.at("failure").get<std::string>().starts_with("physics step failed:"),
            "composed failure comes from the physical boundary");
    const bool preflight = error == UpdateError::None;
    const auto completed = preflight ? 0 : ordinal;
    require(witness.calls == completed && witness.deliveredFailures == (preflight ? 0 : 1)
                && witness.backend == UpdateError::None,
            "one requested failure, no implicit update or retry");
    const auto elapsed = static_cast<double>(completed) * static_cast<double>(interval);
    const auto& metrics = summary.at("metrics");
    audit.finiteMismatches += !summary.at("checks").at("physics_finite").get<bool>();
    audit.clockMismatches += metrics.at("steps").get<std::size_t>() != completed
                             || metrics.at("simulation_seconds").get<double>() != elapsed;
    const auto frame = lastRecord(output / "frames.ndjson");
    if (!preflight) {
        std::ifstream frames(output / "frames.ndjson");
        std::string first;
        require(static_cast<bool>(std::getline(frames, first)), "initial observation exists");
        audit.stationaryCompleted +=
            samePosition(nlohmann::json::parse(first).at("position"), witness.actual.position);
    }
    audit.frameMismatches +=
        frame.at("simulation_time").get<double>() != elapsed
        || (!preflight
            && (!samePosition(frame.at("position"), witness.actual.position)
                || !samePosition(frame.at("velocity"), witness.actual.velocity)
                || !samePosition(frame.at("obstacle_position"), witness.actual.obstaclePosition)));
    const auto event = lastRecord(output / "events.ndjson");
    audit.eventMismatches +=
        event.at("type") != "run_failed" || event.at("simulation_time").get<double>() != elapsed;
    ++audit.cases;
}

void failureJourneys(const std::filesystem::path& scenario, const std::filesystem::path& output) {
    FailureAudit audit;
    const auto combined =
        combinedFlags(combinedFlags(UpdateError::ManifoldCacheFull, UpdateError::BodyPairCacheFull),
                      UpdateError::ContactConstraintsFull);
    const std::array errors{UpdateError::ManifoldCacheFull,
                            UpdateError::BodyPairCacheFull,
                            UpdateError::ContactConstraintsFull,
                            combined};
    const std::array intervals{1.F / 60, 1.F / 64, 1.F / 120};
    for (const auto error : errors)
        for (std::size_t i = 0; i < intervals.size(); ++i)
            failedJourney(audit,
                          scenario,
                          output / ("late-" + std::to_string(audit.cases)),
                          error,
                          1 + 2 * i,
                          intervals[i]);
    failedJourney(audit, scenario, output / "no-visible-displacement", combined, 1, 1.e-10F);
    failedJourney(audit, scenario, output / "preflight", UpdateError::None, 0, 1.e-37F);
    std::cout << "composed_failure_cases=" << audit.cases
              << " finite_mismatches=" << audit.finiteMismatches
              << " clock_mismatches=" << audit.clockMismatches
              << " frame_mismatches=" << audit.frameMismatches
              << " event_mismatches=" << audit.eventMismatches
              << " stationary_completed=" << audit.stationaryCompleted << '\n';
    require(audit.cases == 14 && audit.finiteMismatches == 0 && audit.clockMismatches == 0
                && audit.frameMismatches == 0 && audit.eventMismatches == 0
                && audit.stationaryCompleted > 0,
            "failed physical receipts preserve actual state, finiteness and consumed intervals");
}

void successfulJourney(const std::filesystem::path& scenario, const std::filesystem::path& output) {
    auto& witness = updateWitness();
    witness = {};
    require(runLab({scenario, output}) == 0, "shared runner reaches the historical goal");
    const auto summary = readJson(output / "summary.json");
    require(summary.at("passed").get<bool>() && summary.at("failure").get<std::string>().empty(),
            "same runner publishes a successful terminal report");
    for (const auto& check : summary.at("checks"))
        require(check.get<bool>(), "historical scenario checks remain true");
    require(witness.calls == summary.at("metrics").at("steps").get<std::size_t>()
                && witness.deliveredFailures == 0 && witness.backend == UpdateError::None,
            "real Jolt advances once per successful runner interval");
    std::cout << "composed_success=1 updates=" << witness.calls << '\n';
}

bool finiteFrameVector(const nlohmann::json& value) {
    return value.at("x").is_number() && value.at("y").is_number() && value.at("z").is_number()
           && std::isfinite(value.at("x").get<double>())
           && std::isfinite(value.at("y").get<double>())
           && std::isfinite(value.at("z").get<double>());
}

void configuredFailure(const std::filesystem::path& source,
                       const std::filesystem::path& output,
                       bool beforeBackend) {
    auto& witness = updateWitness();
    witness = {};
    require(runLab({source, output}) == 1,
            "configured physical refusal remains an incomplete journey");
    const auto summary = readJson(output / "summary.json");
    const auto& metrics = summary.at("metrics");
    require(!summary.at("passed").get<bool>() && !summary.at("failure").get<std::string>().empty()
                && metrics.at("steps").get<std::size_t>() == witness.calls,
            "configured failure preserves actual backend work without an implicit fallback");
    if (beforeBackend)
        require(
            witness.calls == 0 && metrics.at("simulation_seconds") == 0
                && summary.at("failure").get<std::string>().starts_with("physics step failed:"),
            "unrepresentable force response refuses before any backend call or elapsed interval");
    else
        require(witness.calls > 0,
                "zero clamp still executes the real host rather than faking a preflight refusal");
    const auto frame = lastRecord(output / "frames.ndjson");
    const auto event = lastRecord(output / "events.ndjson");
    require(finiteFrameVector(frame.at("position")) && finiteFrameVector(frame.at("velocity"))
                && frame.at("simulation_time") == metrics.at("simulation_seconds")
                && event.at("type") == "run_failed"
                && event.at("simulation_time") == metrics.at("simulation_seconds"),
            "configured refusal publishes the finite observation and actual clock");
}

void configuredJourneys(const std::filesystem::path& source, const std::filesystem::path& output) {
    auto original = readJson(source);
    // This integration check compares each terminal frame to the actual final
    // clock. Select the public every-step recording cadence explicitly; the
    // source scenario otherwise samples every other tick. Physical/navigation
    // limits and the original cumulative step horizon remain unchanged.
    original["telemetry_stride"] = 1;
    std::size_t successes{};
    for (float drag : {0.F, .75F}) {
        auto data = original;
        data["gravity"] = {1, -2, -3};
        data["agent"]["gravity_factor"] = 0;
        data["agent"]["linear_damping"] = drag;
        data["agent"]["maximum_linear_velocity"] = 8;
        const auto path = output / ("selected-" + std::to_string(successes));
        require(bool(test::decodeActuationFixture(data, path, "input")),
                "selected complete journey input decoded");
        successfulJourney(path / "input.json", path / "run");
        ++successes;
    }
    auto clamped = original;
    clamped["agent"]["maximum_linear_velocity"] = 0;
    const auto stopped = output / "zero-clamp";
    require(bool(test::decodeActuationFixture(clamped, stopped, "input")),
            "zero clamp remains an explicit valid selection");
    configuredFailure(stopped / "input.json", stopped / "run", false);
    auto overflow = original;
    overflow["gravity"] = {std::numeric_limits<float>::max(), 0, 0};
    overflow["agent"]["gravity_factor"] = 4;
    overflow["agent"]["linear_damping"] = 0;
    const auto refused = output / "response-refused";
    require(bool(test::decodeActuationFixture(overflow, refused, "input")),
            "finite response parameters decode before interval admission");
    configuredFailure(refused / "input.json", refused / "run", true);
    std::cout << "configured_composed_success=" << successes
              << " zero_clamp_incomplete=1 response_refused_before_backend=1\n";
}
} // namespace

int main(int argc, char** argv) {
    try {
        test::world_attempt::run();
        require(argc == 3, "provide the scenario and explicit output owner");
        test::scenarioActuationContracts(argv[1], std::filesystem::path{argv[2]} / "configuration");
        successfulJourney(argv[1], std::filesystem::path{argv[2]} / "success");
        failureJourneys(argv[1], std::filesystem::path{argv[2]});
        configuredJourneys(argv[1], std::filesystem::path{argv[2]} / "configured");
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

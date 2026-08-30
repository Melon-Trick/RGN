#include <beyond_the_stars/navigation/avoidance/local_avoidance.h>
#include <beyond_the_stars/navigation/foundation/math_constants.h>
#include <beyond_the_stars/navigation/foundation/navigation_shape.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/volume/volume.h>
#include <beyond_the_stars/navigation/volume/volume_build_settings.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <random>
#include <ratio>
#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>
#include <nlohmann/json_fwd.hpp>

namespace {

using beyond_the_stars::AgentId;
using beyond_the_stars::AvoidanceAgentSettings;
using beyond_the_stars::AvoidanceSettings;
using beyond_the_stars::LocalAvoidanceSystem;
using beyond_the_stars::NavigationShape;
using beyond_the_stars::Vec3;
using beyond_the_stars::Volume;

struct Expectations {
    float minimumProgressRatio{};
    float minimumCompletionFraction{};
    float maximumPenetration{0.25F};
    std::size_t maximumOutOfBounds{};
    double maximumRuntimeMilliseconds{60'000.0};
};

struct Scenario {
    std::string name;
    std::string category;
    std::string layout;
    std::string shapeMode{"sphere"};
    std::uint64_t seed{42};
    std::size_t agents{2};
    std::size_t steps{120};
    std::size_t separationStride{4};
    float timeStep{0.05F};
    float extent{8.0F};
    float radiusMinimum{0.2F};
    float radiusMaximum{0.2F};
    float speedMinimum{1.5F};
    float speedMaximum{1.5F};
    float neighbourDistance{8.0F};
    std::size_t maximumNeighbours{32};
    float timeHorizon{3.0F};
    bool bounded{};
    float boundsExtent{12.0F};
    Expectations expectations;
};

struct AgentFixture {
    Vec3 start{};
    Vec3 goal{};
    float radius{};
    float maximumSpeed{};
    NavigationShape shape{};
};

struct RunResult {
    bool valid{true};
    std::string failure;
    std::uint64_t deterministicHash{};
    double wallClockMilliseconds{};
    double agentStepsPerSecond{};
    float progressRatio{};
    float completionFraction{};
    float minimumSeparationMargin{std::numeric_limits<float>::infinity()};
    float maximumPenetration{};
    float maximumSpeedExcess{};
    std::size_t overlapSamples{};
    std::size_t pairSamples{};
    std::size_t outOfBounds{};
};

[[nodiscard]] Vec3 componentSet(Vec3 value, std::size_t axis, float component) {
    if (axis == 0U)
        value.x = component;
    else if (axis == 1U)
        value.y = component;
    else
        value.z = component;
    return value;
}

[[nodiscard]] Vec3 fibonacciDirection(std::size_t index, std::size_t count) {
    const auto denominator = static_cast<float>(std::max<std::size_t>(count, 2U) - 1U);
    const float z = 1.0F - 2.0F * static_cast<float>(index) / denominator;
    const float radial = std::sqrt(std::max(0.0F, 1.0F - z * z));
    const float angle = 2.39996322972865332F * static_cast<float>(index);
    return {std::cos(angle) * radial, std::sin(angle) * radial, z};
}

[[nodiscard]] std::vector<std::pair<Vec3, Vec3>> layout(const Scenario& scenario) {
    std::vector<std::pair<Vec3, Vec3>> result;
    result.reserve(scenario.agents);
    const float extent = scenario.extent;

    if (scenario.layout == "antipodal_sphere") {
        for (std::size_t index = 0; index < scenario.agents; ++index) {
            const Vec3 start = fibonacciDirection(index, scenario.agents) * extent;
            result.emplace_back(start, -start);
        }
    } else if (scenario.layout == "vertical_exchange") {
        for (std::size_t index = 0; index < scenario.agents; ++index) {
            const bool upper = index % 2U != 0U;
            const std::size_t ringIndex = index / 2U;
            const std::size_t ringCount = (scenario.agents + 1U) / 2U;
            const float angle = beyond_the_stars::math::tau * static_cast<float>(ringIndex)
                                / static_cast<float>(std::max<std::size_t>(ringCount, 1U));
            Vec3 start{std::cos(angle) * extent * 0.35F,
                       std::sin(angle) * extent * 0.35F,
                       upper ? extent : -extent};
            result.emplace_back(start, Vec3{-start.x, -start.y, -start.z});
        }
    } else if (scenario.layout == "crossing_axes") {
        const std::size_t groupCount = (scenario.agents + 5U) / 6U;
        const auto laneSide =
            static_cast<std::size_t>(std::ceil(std::sqrt(static_cast<double>(groupCount))));
        const float laneCenter = 0.5F * static_cast<float>(laneSide - 1U);
        const float laneSpacing = scenario.radiusMaximum * 2.6F;
        for (std::size_t index = 0; index < scenario.agents; ++index) {
            const std::size_t axis = index % 3U;
            const bool usesNegativeAxis = ((index / 3U) % 2U) == 0U;
            const float sign = usesNegativeAxis ? -1.0F : 1.0F;
            const std::size_t groupIndex = index / 6U;
            const std::size_t secondLaneIndex = groupIndex / laneSide;
            const float firstLane =
                (static_cast<float>(groupIndex % laneSide) - laneCenter) * laneSpacing;
            const float secondLane =
                (static_cast<float>(secondLaneIndex) - laneCenter) * laneSpacing;
            Vec3 start{};
            start = componentSet(start, axis, sign * extent);
            start = componentSet(start, (axis + 1U) % 3U, firstLane);
            start = componentSet(start, (axis + 2U) % 3U, secondLane);
            result.emplace_back(start, start * -1.0F);
        }
    } else if (scenario.layout == "layered_rings") {
        const std::size_t layers = std::max<std::size_t>(
            2U, static_cast<std::size_t>(std::sqrt(static_cast<double>(scenario.agents))));
        for (std::size_t index = 0; index < scenario.agents; ++index) {
            const std::size_t layer = index % layers;
            const float angle = beyond_the_stars::math::tau * static_cast<float>(index)
                                / static_cast<float>(scenario.agents);
            const float z =
                extent
                * (2.0F * static_cast<float>(layer) / static_cast<float>(layers - 1U) - 1.0F);
            Vec3 start{std::cos(angle) * extent, std::sin(angle) * extent, z};
            result.emplace_back(start, Vec3{-start.x, -start.y, -z});
        }
    } else if (scenario.layout == "lattice_swap") {
        const auto side =
            static_cast<std::size_t>(std::ceil(std::cbrt(static_cast<double>(scenario.agents))));
        for (std::size_t index = 0; index < scenario.agents; ++index) {
            const std::size_t x = index % side;
            const std::size_t y = (index / side) % side;
            const std::size_t z = index / (side * side);
            const float scale =
                2.0F * extent / static_cast<float>(std::max<std::size_t>(side - 1U, 1U));
            Vec3 start{-extent + static_cast<float>(x) * scale,
                       -extent + static_cast<float>(y) * scale,
                       -extent + static_cast<float>(z) * scale};
            result.emplace_back(start, -start);
        }
    } else if (scenario.layout == "helix_exchange") {
        for (std::size_t index = 0; index < scenario.agents; ++index) {
            const float t = static_cast<float>(index)
                            / static_cast<float>(std::max<std::size_t>(scenario.agents - 1U, 1U));
            const float angle = t * 3.0F * beyond_the_stars::math::tau;
            Vec3 start{std::cos(angle) * extent * 0.65F,
                       std::sin(angle) * extent * 0.65F,
                       (2.0F * t - 1.0F) * extent};
            result.emplace_back(start, -start);
        }
    } else if (scenario.layout == "wall_pressure") {
        for (std::size_t index = 0; index < scenario.agents; ++index) {
            const float y = (static_cast<float>(index % 8U) - 3.5F) * scenario.radiusMaximum * 2.4F;
            const float z =
                (static_cast<float>((index / 8U) % 8U) - 3.5F) * scenario.radiusMaximum * 2.4F;
            const Vec3 start{scenario.boundsExtent - scenario.radiusMaximum * 2.0F, y, z};
            result.emplace_back(start, Vec3{scenario.boundsExtent * 1.5F, y, z});
        }
    } else {
        for (std::size_t index = 0; index < scenario.agents; ++index) {
            const std::size_t pair = index / 2U;
            const float sign = index % 2U == 0U ? -1.0F : 1.0F;
            const float y = (static_cast<float>(pair % 7U) - 3.0F) * scenario.radiusMaximum * 2.5F;
            const float z =
                (static_cast<float>((pair / 7U) % 7U) - 3.0F) * scenario.radiusMaximum * 2.5F;
            Vec3 start{sign * extent, y, z};
            result.emplace_back(start, Vec3{-start.x, y, z});
        }
    }
    return result;
}

[[nodiscard]] std::vector<AgentFixture> makeFixtures(const Scenario& scenario) {
    const auto positions = layout(scenario);
    std::mt19937_64 random(scenario.seed);
    std::uniform_real_distribution<float> radius(scenario.radiusMinimum, scenario.radiusMaximum);
    std::uniform_real_distribution<float> speed(scenario.speedMinimum, scenario.speedMaximum);
    std::vector<AgentFixture> fixtures;
    fixtures.reserve(positions.size());
    for (std::size_t index = 0; index < positions.size(); ++index) {
        const float agentRadius = radius(random);
        NavigationShape shape = NavigationShape::sphere(agentRadius);
        if (scenario.shapeMode == "mixed") {
            if (index % 3U == 1U) {
                shape = NavigationShape::capsule(agentRadius, agentRadius * 1.8F);
            } else if (index % 3U == 2U) {
                shape = NavigationShape::orientedBox(
                    {agentRadius * 1.4F, agentRadius * 0.65F, agentRadius * 0.45F},
                    positions[index].second - positions[index].first,
                    {0.0F, 0.0F, 1.0F});
            }
        }
        fixtures.push_back({positions[index].first,
                            positions[index].second,
                            shape.boundingRadius(),
                            speed(random),
                            shape});
    }
    return fixtures;
}

void hashValue(std::uint64_t& hash, std::int64_t value) {
    constexpr std::uint64_t prime = 1099511628211ULL;
    for (std::size_t byte = 0; byte < sizeof(value); ++byte) {
        hash ^= static_cast<std::uint8_t>(static_cast<std::uint64_t>(value) >> (byte * 8U));
        hash *= prime;
    }
}

[[nodiscard]] RunResult runOnce(const Scenario& scenario) {
    RunResult result;
    const auto begin = std::chrono::steady_clock::now();
    const auto fixtures = makeFixtures(scenario);
    AvoidanceSettings settings;
    settings.timeStep = scenario.timeStep;
    settings.neighbourDistance = scenario.neighbourDistance;
    settings.maximumNeighbours = scenario.maximumNeighbours;
    settings.timeHorizon = scenario.timeHorizon;
    settings.defaultRadius = scenario.radiusMaximum;
    settings.defaultMaximumSpeed = scenario.speedMaximum;
    LocalAvoidanceSystem avoidance(settings);
    if (!avoidance.valid()) {
        result.valid = false;
        result.failure = "invalid avoidance settings";
        return result;
    }

    std::vector<AgentId> ids;
    ids.reserve(fixtures.size());
    for (const auto& fixture : fixtures) {
        AvoidanceAgentSettings agent;
        agent.neighbourDistance = scenario.neighbourDistance;
        agent.maximumNeighbours = scenario.maximumNeighbours;
        agent.timeHorizon = scenario.timeHorizon;
        agent.radius = fixture.radius;
        agent.maximumSpeed = fixture.maximumSpeed;
        agent.shape = fixture.shape;
        const auto id = avoidance.addAgent(fixture.start, agent);
        if (!id) {
            result.valid = false;
            result.failure = "cannot add an avoidance agent";
            return result;
        }
        ids.push_back(*id);
    }

    std::shared_ptr<Volume> bounds;
    if (scenario.bounded) {
        beyond_the_stars::VolumeBuildSettings volumeSettings;
        volumeSettings.voxelSize = 1.0F;
        volumeSettings.maximumVoxelCount = 1'000'000U;
        volumeSettings.maximumPropagatedDistanceFieldVoxelCount = 0U;
        volumeSettings.maximumPropagatedDistance = 2.0F;
        auto created =
            Volume::empty({{-scenario.boundsExtent, -scenario.boundsExtent, -scenario.boundsExtent},
                           {scenario.boundsExtent, scenario.boundsExtent, scenario.boundsExtent}},
                          volumeSettings);
        if (!created) {
            result.valid = false;
            result.failure = "cannot build benchmark boundary volume";
            return result;
        }
        bounds = std::move(created.volume);
    }

    double initialDistance{};
    for (const AgentFixture& fixture : fixtures)
        initialDistance +=
            static_cast<double>(beyond_the_stars::distance(fixture.start, fixture.goal));

    for (std::size_t step = 0; step < scenario.steps; ++step) {
        for (std::size_t index = 0; index < ids.size(); ++index) {
            const auto position = avoidance.position(ids[index]);
            if (!position || !position->finite()) {
                result.valid = false;
                result.failure = "non-finite agent position";
                return result;
            }
            const Vec3 remaining = fixtures[index].goal - *position;
            const Vec3 preferred = remaining.length() <= fixtures[index].radius
                                       ? Vec3{}
                                       : remaining.normalized() * fixtures[index].maximumSpeed;
            if (!avoidance.setPreferredVelocity(ids[index], preferred)) {
                result.valid = false;
                result.failure = "cannot update preferred velocity";
                return result;
            }
        }
        const bool stepped = bounds ? avoidance.step(*bounds) : avoidance.step();
        if (!stepped) {
            result.valid = false;
            result.failure = "avoidance step failed";
            return result;
        }

        if (step % scenario.separationStride == 0U) {
            for (std::size_t first = 0; first < ids.size(); ++first) {
                const auto firstPosition = avoidance.position(ids[first]);
                for (std::size_t second = first + 1U; second < ids.size(); ++second) {
                    const auto secondPosition = avoidance.position(ids[second]);
                    if (!firstPosition || !secondPosition)
                        continue;
                    const Vec3 separation = *secondPosition - *firstPosition;
                    const float distance = separation.length();
                    const Vec3 direction =
                        distance > 1.0e-6F ? separation / distance : Vec3{1.0F, 0.0F, 0.0F};
                    const float margin = distance - fixtures[first].shape.supportRadius(direction)
                                         - fixtures[second].shape.supportRadius(-direction);
                    result.minimumSeparationMargin =
                        std::min(result.minimumSeparationMargin, margin);
                    result.maximumPenetration = std::max(result.maximumPenetration, -margin);
                    if (margin < 0.0F)
                        ++result.overlapSamples;
                    ++result.pairSamples;
                }
            }
        }
    }
    result.wallClockMilliseconds =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - begin).count();
    const double elapsedSeconds = result.wallClockMilliseconds / 1'000.0;
    result.agentStepsPerSecond =
        elapsedSeconds > 0.0
            ? static_cast<double>(scenario.agents * scenario.steps) / elapsedSeconds
            : 0.0;

    double finalDistance{};
    std::size_t completed{};
    std::uint64_t hash = 1469598103934665603ULL;
    for (std::size_t index = 0; index < ids.size(); ++index) {
        const auto position = avoidance.position(ids[index]);
        const auto velocity = avoidance.velocity(ids[index]);
        if (!position || !velocity || !position->finite() || !velocity->finite()) {
            result.valid = false;
            result.failure = "non-finite final agent state";
            return result;
        }
        const float remaining = beyond_the_stars::distance(*position, fixtures[index].goal);
        finalDistance += static_cast<double>(remaining);
        if (remaining <= fixtures[index].radius * 2.0F)
            ++completed;
        result.maximumSpeedExcess =
            std::max(result.maximumSpeedExcess, velocity->length() - fixtures[index].maximumSpeed);
        if (bounds && !bounds->contains(*position))
            ++result.outOfBounds;
        hashValue(hash, static_cast<std::int64_t>(std::llround(position->x * 10'000.0F)));
        hashValue(hash, static_cast<std::int64_t>(std::llround(position->y * 10'000.0F)));
        hashValue(hash, static_cast<std::int64_t>(std::llround(position->z * 10'000.0F)));
    }
    result.deterministicHash = hash;
    result.progressRatio =
        initialDistance > 0.0
            ? static_cast<float>((initialDistance - finalDistance) / initialDistance)
            : 1.0F;
    result.completionFraction = static_cast<float>(completed)
                                / static_cast<float>(std::max<std::size_t>(fixtures.size(), 1U));
    if (!std::isfinite(result.minimumSeparationMargin))
        result.minimumSeparationMargin = 0.0F;
    return result;
}

[[nodiscard]] Scenario parseScenario(const nlohmann::json& source) {
    Scenario result;
    result.name = source.at("name").get<std::string>();
    result.category = source.at("category").get<std::string>();
    result.layout = source.at("layout").get<std::string>();
    result.shapeMode = source.value("shape_mode", result.shapeMode);
    result.seed = source.value("seed", result.seed);
    result.agents = source.at("agents").get<std::size_t>();
    result.steps = source.at("steps").get<std::size_t>();
    result.separationStride = source.value("separation_stride", result.separationStride);
    result.timeStep = source.value("time_step", result.timeStep);
    result.extent = source.value("extent", result.extent);
    result.radiusMinimum = source.value("radius_minimum", result.radiusMinimum);
    result.radiusMaximum = source.value("radius_maximum", result.radiusMaximum);
    result.speedMinimum = source.value("speed_minimum", result.speedMinimum);
    result.speedMaximum = source.value("speed_maximum", result.speedMaximum);
    result.neighbourDistance = source.value("neighbour_distance", result.neighbourDistance);
    result.maximumNeighbours = source.value("maximum_neighbours", result.maximumNeighbours);
    result.timeHorizon = source.value("time_horizon", result.timeHorizon);
    result.bounded = source.value("bounded", result.bounded);
    result.boundsExtent = source.value("bounds_extent", result.boundsExtent);
    const auto& expectations = source.at("expectations");
    result.expectations.minimumProgressRatio = expectations.value("minimum_progress_ratio", 0.0F);
    result.expectations.minimumCompletionFraction =
        expectations.value("minimum_completion_fraction", 0.0F);
    result.expectations.maximumPenetration = expectations.value("maximum_penetration", 0.25F);
    result.expectations.maximumOutOfBounds =
        expectations.value("maximum_out_of_bounds", std::size_t{});
    result.expectations.maximumRuntimeMilliseconds =
        expectations.value("maximum_runtime_milliseconds", 60'000.0);
    return result;
}

[[nodiscard]] nlohmann::json resultJson(const Scenario& scenario,
                                        const RunResult& result,
                                        bool deterministic,
                                        bool passed,
                                        const std::vector<std::string>& failures) {
    return {
        {"name", scenario.name},
        {"category", scenario.category},
        {"layout", scenario.layout},
        {"agents", scenario.agents},
        {"steps", scenario.steps},
        {"seed", scenario.seed},
        {"passed", passed},
        {"failures", failures},
        {"checks",
         {{"finite", result.valid},
          {"deterministic", deterministic},
          {"progress", result.progressRatio >= scenario.expectations.minimumProgressRatio},
          {"completion",
           result.completionFraction >= scenario.expectations.minimumCompletionFraction},
          {"penetration", result.maximumPenetration <= scenario.expectations.maximumPenetration},
          {"bounds", result.outOfBounds <= scenario.expectations.maximumOutOfBounds},
          {"runtime",
           result.wallClockMilliseconds <= scenario.expectations.maximumRuntimeMilliseconds}}},
        {"metrics",
         {{"wall_clock_milliseconds", result.wallClockMilliseconds},
          {"agent_steps_per_second", result.agentStepsPerSecond},
          {"progress_ratio", result.progressRatio},
          {"completion_fraction", result.completionFraction},
          {"minimum_separation_margin", result.minimumSeparationMargin},
          {"maximum_penetration", result.maximumPenetration},
          {"maximum_speed_excess", result.maximumSpeedExcess},
          {"overlap_samples", result.overlapSamples},
          {"pair_samples", result.pairSamples},
          {"out_of_bounds", result.outOfBounds},
          {"deterministic_hash", std::to_string(result.deterministicHash)}}}};
}

} // namespace

int main(int argc, char** argv) {
    std::filesystem::path catalogPath;
    std::filesystem::path outputPath;
    for (int index = 1; index < argc; ++index) {
        const std::string argument = argv[index];
        if (argument == "--catalog" && index + 1 < argc)
            catalogPath = argv[++index];
        else if (argument == "--output" && index + 1 < argc)
            outputPath = argv[++index];
        else {
            std::cerr << "unknown or incomplete argument: " << argument << '\n';
            return EXIT_FAILURE;
        }
    }
    if (catalogPath.empty() || outputPath.empty()) {
        std::cerr << "usage: beyond-the-stars.avoidance-benchmarks "
                     "--catalog FILE --output FILE\n";
        return EXIT_FAILURE;
    }

    try {
        std::ifstream input(catalogPath);
        if (!input)
            throw std::runtime_error("cannot open benchmark catalog");
        const nlohmann::json catalog = nlohmann::json::parse(input);
        nlohmann::json scenarios = nlohmann::json::array();
        std::size_t passedCount{};
        for (const auto& definition : catalog.at("scenarios")) {
            const Scenario scenario = parseScenario(definition);
            const RunResult first = runOnce(scenario);
            const RunResult replay = runOnce(scenario);
            const bool deterministic =
                first.valid && replay.valid && first.deterministicHash == replay.deterministicHash;
            std::vector<std::string> failures;
            if (!first.valid)
                failures.push_back(first.failure);
            if (!deterministic)
                failures.emplace_back("deterministic replay diverged");
            if (first.progressRatio < scenario.expectations.minimumProgressRatio)
                failures.emplace_back("minimum progress was not reached");
            if (first.completionFraction < scenario.expectations.minimumCompletionFraction)
                failures.emplace_back("minimum completion was not reached");
            if (first.maximumPenetration > scenario.expectations.maximumPenetration)
                failures.emplace_back("maximum penetration was exceeded");
            if (first.outOfBounds > scenario.expectations.maximumOutOfBounds)
                failures.emplace_back("an agent left the navigation bounds");
            if (first.wallClockMilliseconds > scenario.expectations.maximumRuntimeMilliseconds)
                failures.emplace_back("runtime budget was exceeded");
            const bool passed = failures.empty();
            if (passed)
                ++passedCount;
            scenarios.push_back(resultJson(scenario, first, deterministic, passed, failures));
        }

        nlohmann::json output{{"schema_version", 1},
                              {"suite", catalog.at("suite")},
                              {"scenario_count", scenarios.size()},
                              {"passed_count", passedCount},
                              {"passed", passedCount == scenarios.size()},
                              {"scenarios", std::move(scenarios)}};
        std::error_code error;
        std::filesystem::create_directories(outputPath.parent_path(), error);
        if (error)
            throw std::runtime_error(error.message());
        std::ofstream outputStream(outputPath);
        if (!outputStream)
            throw std::runtime_error("cannot create benchmark output");
        outputStream << output.dump(2) << '\n';
        std::cout << output.dump() << '\n';
        return output.at("passed").get<bool>() ? EXIT_SUCCESS : EXIT_FAILURE;
    } catch (const std::exception& exception) {
        std::cerr << "benchmark_error: " << exception.what() << '\n';
        return EXIT_FAILURE;
    }
}

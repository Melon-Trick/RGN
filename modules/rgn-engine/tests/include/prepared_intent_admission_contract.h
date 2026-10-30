#pragma once
#include "physical_intent_fixture.h"

namespace prepared_intent_admission_test {
using namespace physical_intent_test;

inline auto withFixedNeighbour(Fixture& fixture, float scale, bool rotated, bool reversed) {
    const Vec3 axis = rotated ? Vec3{0, 1, 0} : Vec3{1, 0, 0};
    const Vec3 offset{3 * scale, -2 * scale, scale};
    fixture.profile.radius *= scale;
    fixture.profile.height *= scale;
    fixture.profile.maximumSpeed *= scale;
    fixture.profile.maximumAcceleration *= scale;
    fixture.profile.maximumDeceleration *= scale;
    fixture.profile.maximumJerk *= scale;
    fixture.controller = MovementController(fixture.profile);
    Path path;
    path.points = {{offset}, {offset + axis * (3 * scale)}};
    require(fixture.controller.setMotionPlan(
                MotionPlan::buildConstrained(path, fixture.support, fixture.profile.radius)),
            "transformed native fixture plan");
    auto& moving = fixture.runtime.agents[0];
    moving.state = {};
    moving.state.position = offset;
    moving.profile = intentKinematicProfile(fixture.profile);
    moving.radius = moving.clearanceRadius = fixture.profile.radius;
    moving.effectiveMaximumSpeed = fixture.profile.maximumSpeed;
    fixture.prefer();
    fixture.runtime.count = 2;
    auto& fixed = fixture.runtime.agents[1];
    fixed = fixture.runtime.agents[0];
    fixed.index = 1;
    // Leave the unchanged world-coordinate reserve intact after translation;
    // the gap still excludes the requested first step and forces correction.
    fixed.state.position = offset + axis * (fixture.profile.radius * 2 + .0001F * scale);
    fixed.preferred = {};
    auto sources = std::array{fixture.sources[0], AvoidanceMotionIntent{2, nullptr, 1}};
    if (reversed)
        std::swap(sources[0], sources[1]);
    return sources;
}

inline void correctedInitialCase(float scale, bool rotated, bool reversed) {
    for (const bool mutatePreference : {false, true}) {
        Fixture reference, candidate;
        const auto referenceSources = withFixedNeighbour(reference, scale, rotated, reversed);
        const auto candidateSources = withFixedNeighbour(candidate, scale, rotated, reversed);
        const auto requested = candidate.runtime.agents[0].preferred;
        AvoidanceIntentSettings settings;
        settings.forecast(AvoidanceForecastAlgorithm::stopping);
        MotionIntentAdmission synchronous;
        const auto direct = synchronous.step(reference.runtime, referenceSources, settings);
        if (direct.admission != AvoidanceAdmission::forecast)
            std::cerr << "fixture scale=" << scale << " rotated=" << rotated
                      << " reversed=" << reversed
                      << " status=" << static_cast<unsigned>(direct.status)
                      << " admission=" << static_cast<unsigned>(direct.admission)
                      << " forecast=" << static_cast<unsigned>(direct.forecastStatus)
                      << " requested=" << requested.x << ',' << requested.y << ',' << requested.z
                      << '\n';
        require(direct.admission == AvoidanceAdmission::forecast,
                "native stopping forecast supplies a safe alternative");
        require(reference.runtime.prepared[0] != requested,
                "the certified command corrects the unchanged requested preference");
        auto capture =
            captureIntentPreparation(candidate.runtime, candidateSources, settings, false);
        require(bool(capture.work), "capture before explicit initial admission");
        executeIntentPreparation(*capture.work);
        require(capture.work->diagnostic()->status == AvoidanceIntentStatus::success,
                "private corrected forecast succeeds before physical admission");
        if (mutatePreference)
            candidate.runtime.agents[0].preferred = reference.runtime.prepared[0];
        const auto before = candidate.runtime.agents[0].state;
        MotionIntentAdmission prepared;
        const auto result =
            prepared.adoptPrepared(*capture.work, candidate.runtime, candidateSources, settings, 0);
        if (mutatePreference) {
            require(!result.applied() && result.status == AvoidanceIntentStatus::stale
                        && candidate.runtime.commits == 0,
                    "changing the input to the candidate command still invalidates the read-set");
            require(candidate.runtime.agents[0].state.position == before.position,
                    "a refused read-set publishes no physical prefix");
        } else {
            require(result.admission == AvoidanceAdmission::forecast
                        && candidate.runtime.commits == 1,
                    "unchanged captured preference admits a certified alternative command");
            require(candidate.runtime.prepared == reference.runtime.prepared,
                    "explicit admission publishes the same certified step as synchronous recovery");
        }
    }
}
inline void correctedInitialReadSet() {
    for (const float scale : {.5F, 1.F, 2.F})
        for (const bool rotated : {false, true})
            for (const bool reversed : {false, true})
                correctedInitialCase(scale, rotated, reversed);
    std::cout << "corrected_initial_admission_variants=24\n";
}
} // namespace prepared_intent_admission_test

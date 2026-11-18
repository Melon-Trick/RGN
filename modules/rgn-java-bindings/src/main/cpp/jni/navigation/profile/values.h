// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../configuration/status.h"
#include "../../support/text.h"
#include <rgn/navigation/profile.h>
#include <array>
#include <optional>
namespace rgn_java::jni::profile {
using configuration::Issue;
struct Refusal {
    Issue issue;
};
std::size_t size(jlong);
void require(bool, Issue = Issue::invalidSettings);
void charge(rgn::WorkBudget&, std::size_t);
rgn::NavigationOverridePolicy policy(JNIEnv&, jobject);
jobject policy(JNIEnv&, rgn::NavigationOverridePolicy);
rgn::NavigationResolutionLimits resolution(JNIEnv&, jobject);
jobject origin(JNIEnv&, rgn::ConfigurationOrigin);
rgn::MovementRouteSelection routePreference(JNIEnv&, jobject, std::size_t& remainingControlBytes);
jobject routePreferenceValue(JNIEnv&, const rgn::MovementRouteSelection&);
jobject partialRouteValue(JNIEnv&, const rgn::NavigationPartialSettings&);
enum class AlgorithmRole {
    search,
    repair,
    smoothing
};
struct ConversionCaps {
    std::size_t keys, passes, weights;
    std::size_t corridorControlBytes{};
};
// Borrowed axis/weight views remain valid through capture/resolve only.
class ValuesReader {
public:
    ValuesReader(JNIEnv&,
                 rgn::WorkBudget&,
                 std::pmr::memory_resource&,
                 ConversionCaps&,
                 std::optional<std::size_t> maximumKey = {});
    std::string key(jobject, std::optional<std::size_t> localBytes = {});
    std::string algorithm(jobject,
                          AlgorithmRole,
                          std::optional<std::size_t> localBytes = {},
                          bool allowIncremental = false);
    rgn::NavigationSettings settings(jobject);
    rgn::NavigationOverrides overrides(jobject);

private:
    rgn::NavigationFollowingSettings following(jobject);
    rgn::SmoothingSettings smoothing(jobject);
    JNIEnv& env_;
    rgn::WorkBudget& work_;
    std::pmr::memory_resource& memory_;
    ConversionCaps& caps_;
    std::optional<std::size_t> maximumKey_;
    std::pmr::vector<double> weights_;
    std::array<std::pmr::vector<char>, 3> axes_;
};
// Preflight aggregate copied payload before any Java result graph allocation.
void inspectLimits(const rgn::NavigationSettings&, ConversionCaps, rgn::WorkBudget&);
struct SectionReportLimits {
    std::size_t bytes, keyBytes, passes, weights;
    std::uint64_t steeringWork;
};
struct SectionReportUsage {
    std::size_t bytes{};
    std::uint64_t valuesWork{}, steeringWork{};
};
SectionReportUsage inspectSections(const rgn::NavigationProfile&, SectionReportLimits);
jobject settingsValue(JNIEnv&, const rgn::NavigationSettings&);
jobject smoothingValue(JNIEnv&, const rgn::SmoothingSettings&);
rgn::SteeringSettings readSteeringSettings(JNIEnv&, jobject);
rgn::MovementChecks readChecks(JNIEnv&, jobject);
rgn::MovementExecutionSettings readExecution(JNIEnv&, jobject);
rgn::AvoidancePhaseSettings readAvoidance(JNIEnv&, jobject);
jobject steeringValue(JNIEnv&, const rgn::SteeringSettings&);
}

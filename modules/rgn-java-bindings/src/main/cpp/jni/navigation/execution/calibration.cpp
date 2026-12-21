// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "values.h"
#include "../../movement/values.h"
#include "../../geometry/values.h"
#include "../../support/optional_double.h"
#include "rgn_internal_jni_navigation_execution_NativeCalibration.h"
#include <rgn/navigation/calibration.h>

using namespace rgn_java::jni;
namespace execution = rgn_java::jni::navigation::execution;
namespace {
struct CalibrationPeer {
    rgn::MovementCalibration calibration;
    rgn::WorkBudget work;
    bool detailed;
    std::optional<rgn::CalibrationDetail> last;
    CalibrationPeer(rgn::MovementCalibration value, jlong credits, bool detail)
        : calibration(value), work(static_cast<std::uint64_t>(credits)), detailed(detail) {}
};
CalibrationPeer& peer(jlong handle) {
    return *reinterpret_cast<CalibrationPeer*>(static_cast<std::uintptr_t>(handle));
}
jobject status(JNIEnv& env, rgn::CalibrationStatus value) {
    constexpr std::array names{"ACCEPTED",
                               "INVALID_SETTINGS",
                               "INVALID_INPUT",
                               "WRONG_DOMAIN",
                               "UNCONFIRMED",
                               "MISSING_OBSERVATION",
                               "OUT_OF_ORDER",
                               "CLOCK_MISMATCH",
                               "NUMERIC_RANGE",
                               "WORK_LIMIT",
                               "PAIR_LIMIT"};
    return enumValue(env,
                     "rgn/navigation/execution/MovementCalibration$Status",
                     names.at(static_cast<std::size_t>(value)),
                     "Lrgn/navigation/execution/MovementCalibration$Status;");
}
rgn::SourceRevision revision(JNIEnv& env, Record& value, const char* field) {
    return movement::readRevision(env, value.object(field, "Lrgn/support/Revision;"));
}
rgn::CalibrationCommand
commandValue(JNIEnv& env, jobject setup, jobject input, jobject references, jobject clock) {
    Record command(env, input), refs(env, references);
    Record phase(env, command.object("phase", "Lrgn/movement/MovementPhase;"));
    constexpr auto reference = "Lrgn/navigation/execution/MovementExecution$Reference;";
    Record begin(env, refs.object("begin", reference)), end(env, refs.object("end", reference));
    auto vector = [&](Record& sample, const char* name) {
        return geometry::vector(env, sample.object(name, "Lrgn/geometry/Vec3;"));
    };
    std::optional<rgn::CalibrationTiming> timing;
    if (clock) {
        Record times(env, clock);
        timing.emplace(times.number("dispatched"), times.number("applied"));
    }
    return {revision(env, command, "execution"),
            revision(env, phase, "model"),
            movement::readRevision(env, setup),
            std::bit_cast<std::uint64_t>(command.wide("sequence")),
            execution::readKind(
                env,
                command.object("kind", "Lrgn/navigation/execution/MovementExecution$CommandKind;")),
            movement::readObservation(env, command.object("before", "Lrgn/movement/Observation;")),
            command.number("end") - command.number("begin"),
            {vector(begin, "position"),
             vector(end, "position"),
             vector(begin, "velocity"),
             vector(end, "velocity")},
            timing};
}
jobject estimate(JNIEnv& env, const rgn::CalibrationEstimate& metric) {
    auto range = [&](rgn::CalibrationRange value) {
        return construct(env,
                         "rgn/navigation/execution/MovementCalibration$Range",
                         "(DD)V",
                         value.minimum,
                         value.maximum);
    };
    constexpr std::array levels{
        "UNAVAILABLE", "INSUFFICIENT", "UNVERIFIED", "OUTSIDE_RANGE", "REJECTED", "VALIDATED"};
    return construct(env,
                     "rgn/navigation/execution/MovementCalibration$Estimate",
                     "(JJJLrgn/navigation/execution/MovementCalibration$Range;"
                     "Lrgn/navigation/execution/MovementCalibration$Range;"
                     "Lrgn/navigation/execution/MovementCalibration$Range;"
                     "Lrgn/navigation/execution/MovementCalibration$Range;"
                     "DDDLrgn/navigation/execution/MovementCalibration$Confidence;)V",
                     static_cast<jlong>(metric.fitted),
                     static_cast<jlong>(metric.checked),
                     static_cast<jlong>(metric.outside),
                     range(metric.speed),
                     range(metric.duration),
                     range(metric.magnitude),
                     range(metric.values),
                     metric.mean,
                     metric.meanAbsoluteError,
                     metric.maximumAbsoluteError,
                     enumValue(env,
                               "rgn/navigation/execution/MovementCalibration$Confidence",
                               levels.at(static_cast<std::size_t>(metric.confidence)),
                               "Lrgn/navigation/execution/MovementCalibration$Confidence;"));
}
}

JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_execution_NativeCalibration_openValue(JNIEnv* env,
                                                                       jclass,
                                                                       jobject domain,
                                                                       jobject fit,
                                                                       jobject settings,
                                                                       jboolean detail,
                                                                       jlong work,
                                                                       jlong bytes) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        const auto build = [&](jobject result, jobject owner = nullptr) {
            return construct(
                *env,
                "rgn/navigation/execution/MovementCalibration$Build",
                "(Lrgn/navigation/execution/MovementCalibration$Status;Ljava/util/Optional;)V",
                result,
                optional(*env, owner));
        };
        Record scope(*env, domain), limits(*env, settings);
        Record errors(*env,
                      limits.object("maximumAbsoluteError",
                                    "Lrgn/navigation/execution/MovementCalibration$Tolerances;"));
        const auto pairs = limits.wide("maximumPairs"), training = limits.wide("minimumFit"),
                   validation = limits.wide("minimumValidation");
        if (work < 0 || bytes < 0 || pairs < 0 || training < 0 || validation < 0)
            return build(status(*env, rgn::CalibrationStatus::invalidSettings));
        rgn::MovementCalibration calibration({{std::bit_cast<std::uint64_t>(scope.wide("body"))},
                                              revision(*env, scope, "world"),
                                              revision(*env, scope, "model"),
                                              revision(*env, scope, "setup")},
                                             movement::readRevision(*env, fit),
                                             {static_cast<std::uint64_t>(pairs),
                                              static_cast<std::uint64_t>(training),
                                              static_cast<std::uint64_t>(validation),
                                              limits.number("minimumVelocityChange"),
                                              limits.number("minimumTravel"),
                                              limits.number("maximumDurationError"),
                                              {errors.number("response"),
                                               errors.number("braking"),
                                               errors.number("drift"),
                                               errors.number("latency")}});
        if (!calibration.valid())
            return build(status(*env, rgn::CalibrationStatus::invalidSettings));
        if (static_cast<std::uint64_t>(bytes) < sizeof(CalibrationPeer))
            return build(enumValue(*env,
                                   "rgn/navigation/execution/MovementCalibration$Status",
                                   "MEMORY_LIMIT",
                                   "Lrgn/navigation/execution/MovementCalibration$Status;"));
        return publishPeer(
            *env, std::make_unique<CalibrationPeer>(calibration, work, detail), [&](jlong address) {
                return build(status(*env, rgn::CalibrationStatus::accepted),
                             construct(*env,
                                       "rgn/internal/jni/navigation/execution/NativeCalibration",
                                       "(J)V",
                                       address));
            });
    });
}

JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_execution_NativeCalibration_validateValue(JNIEnv* env,
                                                                           jclass,
                                                                           jlong handle,
                                                                           jobject executionId) {
    return invoke<jobject>(*env, [&] {
        auto& owner = peer(handle);
        owner.last.reset();
        return status(*env,
                      owner.calibration.beginValidation(movement::readRevision(*env, executionId)));
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_execution_NativeCalibration_observeValue(JNIEnv* env,
                                                                          jclass,
                                                                          jlong handle,
                                                                          jobject setup,
                                                                          jobject command,
                                                                          jobject reference,
                                                                          jobject receipt,
                                                                          jobject event,
                                                                          jobject timing) {
    return invoke<jobject>(*env, [&] {
        auto& owner = peer(handle);
        owner.last.reset();
        navigation::reserveLocals(*env);
        const auto input = commandValue(*env, setup, command, reference, timing);
        rgn::CalibrationDetail detail;
        const auto result = owner.calibration.observe(input,
                                                      execution::readReceipt(*env, receipt),
                                                      execution::readEvent(*env, event),
                                                      owner.work,
                                                      owner.detailed ? &detail : nullptr);
        if (owner.detailed && result == rgn::CalibrationStatus::accepted)
            owner.last = detail;
        return status(*env, result);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_execution_NativeCalibration_reportValue(
    JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        auto& owner = peer(handle);
        const auto& report = owner.calibration.report();
        const auto& [response, braking, drift, latency] = report.metrics;
        return construct(*env,
                         "rgn/navigation/execution/MovementCalibration$Report",
                         "(Lrgn/support/Revision;Ljava/util/Optional;JJJ"
                         "Lrgn/navigation/execution/MovementCalibration$Estimate;"
                         "Lrgn/navigation/execution/MovementCalibration$Estimate;"
                         "Lrgn/navigation/execution/MovementCalibration$Estimate;"
                         "Lrgn/navigation/execution/MovementCalibration$Estimate;)V",
                         movement::revision(*env, report.fit),
                         optional(*env,
                                  report.validation.identity
                                      ? movement::revision(*env, report.validation)
                                      : nullptr),
                         static_cast<jlong>(report.pairs),
                         static_cast<jlong>(owner.work.used()),
                         static_cast<jlong>(sizeof(CalibrationPeer)),
                         estimate(*env, response),
                         estimate(*env, braking),
                         estimate(*env, drift),
                         estimate(*env, latency));
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_execution_NativeCalibration_detailValue(
    JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&]() -> jobject {
        const auto& last = peer(handle).last;
        if (!last)
            return nullptr;
        const auto& [response, braking, drift, latency] = last->readings;
        return construct(
            *env,
            "rgn/navigation/execution/MovementCalibration$Detail",
            "(Ljava/util/OptionalDouble;Ljava/util/OptionalDouble;Ljava/util/OptionalDouble;Ljava/util/OptionalDouble;)V",
            optionalDouble(*env, response),
            optionalDouble(*env, braking),
            optionalDouble(*env, drift),
            optionalDouble(*env, latency));
    });
}
JNIEXPORT void JNICALL Java_rgn_internal_jni_navigation_execution_NativeCalibration_destroyValue(
    JNIEnv* env, jclass, jlong handle) {
    invoke<bool>(*env, [&] {
        delete &peer(handle);
        return true;
    });
}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/navigation/execution.h>
#include <array>

namespace rgn {
// A diagnostic for one body, world, model and host-defined actuator setup.
// Change the setup revision when clocks, units, axes or controller change.
struct CalibrationDomain {
    MovementBody body;
    SourceRevision world, model, setup;
};
struct CalibrationTiming {
    double dispatched, applied; // same monotonic clock and units as observation.time
};
struct CalibrationReference {
    Vec3 beginPosition, endPosition, beginVelocity, endVelocity;
};
struct CalibrationCommand {
    SourceRevision execution, model, setup;
    std::uint64_t sequence;
    MovementCommandKind kind;
    MovementObservation before;
    double duration;
    CalibrationReference reference;
    std::optional<CalibrationTiming> timing{};

    // Reuse the actuator's already sampled reference. No model callback.
    static CalibrationCommand from(const MovementCommand&,
                                   SourceRevision setup,
                                   CalibrationReference,
                                   std::optional<CalibrationTiming> = {}) noexcept;
};

enum class CalibrationMetric {
    response,
    braking,
    drift,
    latency
};
template <class T>
using CalibrationValues = std::array<T, 4>;
struct CalibrationSettings {
    std::uint64_t maximumPairs, minimumFit, minimumValidation;
    double minimumVelocityChange, minimumTravel, maximumDurationError;
    CalibrationValues<double> maximumAbsoluteError;
};
enum class CalibrationStatus {
    accepted,
    invalidSettings,
    invalidInput,
    wrongDomain,
    unconfirmed,
    missingObservation,
    outOfOrder,
    clockMismatch,
    numericRange,
    workLimit,
    pairLimit
};
enum class CalibrationConfidence {
    unavailable,
    insufficient,
    unverified,
    outsideRange,
    rejected,
    validated
};
struct CalibrationRange {
    double minimum{}, maximum{};
};
struct CalibrationEstimate {
    std::uint64_t fitted{}, checked{}, outside{};
    // Only meaningful when fitted > 0. Magnitude is reference velocity
    // change, speed reduction, travel or planned duration, respectively.
    CalibrationRange speed{}, duration{}, magnitude{}, values{};
    double mean{};
    // Error on a separate execution, meaningful when checked > 0.
    double meanAbsoluteError{}, maximumAbsoluteError{};
    CalibrationConfidence confidence{CalibrationConfidence::unavailable};
};
struct CalibrationReport {
    SourceRevision fit, validation;
    std::uint64_t pairs{};
    CalibrationValues<CalibrationEstimate> metrics{};
    [[nodiscard]] const CalibrationEstimate& metric(CalibrationMetric key) const {
        return metrics.at(static_cast<std::size_t>(key));
    }
};
struct CalibrationDetail {
    CalibrationValues<std::optional<double>> readings{};
    [[nodiscard]] std::optional<double> reading(CalibrationMetric key) const {
        return readings.at(static_cast<std::size_t>(key));
    }
};

// Owner-thread, passive only. No actuation, retained commands or allocations.
// Submit advances after the execution owner has accepted the matching receipt.
// The second execution freezes all fit estimates. No reset or credit renewal.
class MovementCalibration {
public:
    MovementCalibration(CalibrationDomain, SourceRevision fit, CalibrationSettings) noexcept;
    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] CalibrationStatus beginValidation(SourceRevision execution) noexcept;
    [[nodiscard]] CalibrationStatus observe(const CalibrationCommand&,
                                            const ExecutionReceipt&,
                                            ExecutionEvent,
                                            WorkBudget&,
                                            CalibrationDetail* = nullptr) noexcept;
    [[nodiscard]] const CalibrationReport& report() const noexcept {
        return report_;
    }

private:
    CalibrationDomain domain_;
    CalibrationSettings settings_;
    CalibrationReport report_;
    std::uint64_t sequence_{}, version_{};
    double time_{};
};
} // namespace rgn

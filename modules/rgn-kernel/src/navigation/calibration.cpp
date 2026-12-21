// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/calibration.h>
#include <algorithm>
#include <cmath>

namespace rgn {
namespace {
bool identified(SourceRevision value) noexcept {
    return value.identity && value.revision;
}
bool nonnegative(double value) noexcept {
    return value >= 0 && std::isfinite(value);
}
bool covers(CalibrationRange range, double value) noexcept {
    return range.minimum <= value && value <= range.maximum;
}
void include(CalibrationRange& range, double value, bool first) noexcept {
    if (first)
        range = {value, value};
    else {
        range.minimum = std::min(range.minimum, value);
        range.maximum = std::max(range.maximum, value);
    }
}
bool accumulate(CalibrationEstimate& metric,
                double value,
                double speed,
                double duration,
                double magnitude,
                bool validation,
                const CalibrationSettings& settings,
                double tolerance) noexcept {
    if (!std::isfinite(value))
        return false;
    if (!validation) {
        const bool first = !metric.fitted;
        include(metric.speed, speed, first);
        include(metric.duration, duration, first);
        include(metric.magnitude, magnitude, first);
        include(metric.values, value, first);
        // Running mean in O(1) space. Reject unrepresentable deltas before
        // publishing the pair. No sample history or second pass is needed.
        ++metric.fitted;
        metric.mean += (value - metric.mean) / static_cast<double>(metric.fitted);
        metric.confidence = metric.fitted < settings.minimumFit
                                ? CalibrationConfidence::insufficient
                                : CalibrationConfidence::unverified;
        return std::isfinite(metric.mean);
    }
    if (!metric.fitted || !covers(metric.speed, speed) || !covers(metric.duration, duration)
        || !covers(metric.magnitude, magnitude)) {
        ++metric.outside;
    } else {
        ++metric.checked;
        const double error = std::abs(value - metric.mean);
        metric.meanAbsoluteError +=
            (error - metric.meanAbsoluteError) / static_cast<double>(metric.checked);
        metric.maximumAbsoluteError = std::max(metric.maximumAbsoluteError, error);
        if (!std::isfinite(metric.meanAbsoluteError))
            return false;
    }
    if (metric.outside)
        metric.confidence = CalibrationConfidence::outsideRange;
    else if (metric.maximumAbsoluteError > tolerance)
        metric.confidence = CalibrationConfidence::rejected;
    else if (metric.fitted >= settings.minimumFit && metric.checked >= settings.minimumValidation)
        metric.confidence = CalibrationConfidence::validated;
    return true;
}
}

CalibrationCommand CalibrationCommand::from(const MovementCommand& command,
                                            SourceRevision setup,
                                            CalibrationReference reference,
                                            std::optional<CalibrationTiming> timing) noexcept {
    return {command.execution(),
            command.candidate().modelRevision(),
            setup,
            command.sequence(),
            command.kind(),
            command.before(),
            command.end() - command.begin(),
            reference,
            timing};
}

MovementCalibration::MovementCalibration(CalibrationDomain domain,
                                         SourceRevision fit,
                                         CalibrationSettings settings) noexcept
    : domain_(domain), settings_(settings), report_{fit, {}} {}

bool MovementCalibration::valid() const noexcept {
    return identified(domain_.world) && identified(domain_.model) && identified(domain_.setup)
           && identified(report_.fit) && settings_.minimumFit && settings_.minimumValidation
           && settings_.minimumFit <= settings_.maximumPairs
           && settings_.minimumValidation <= settings_.maximumPairs - settings_.minimumFit
           && nonnegative(settings_.minimumVelocityChange) && nonnegative(settings_.minimumTravel)
           && nonnegative(settings_.maximumDurationError)
           && std::ranges::all_of(settings_.maximumAbsoluteError, nonnegative);
}

CalibrationStatus MovementCalibration::beginValidation(SourceRevision execution) noexcept {
    if (!valid())
        return CalibrationStatus::invalidSettings;
    if (!report_.pairs || !identified(execution) || execution == report_.fit
        || identified(report_.validation))
        return CalibrationStatus::invalidInput;
    report_.validation = execution;
    sequence_ = version_ = 0;
    time_ = 0;
    return CalibrationStatus::accepted;
}

CalibrationStatus MovementCalibration::observe(const CalibrationCommand& command,
                                               const ExecutionReceipt& receipt,
                                               ExecutionEvent event,
                                               WorkBudget& budget,
                                               CalibrationDetail* detail) noexcept {
    using Status = CalibrationStatus;
    if (detail)
        *detail = {};
    if (!valid())
        return Status::invalidSettings;
    if (report_.pairs == settings_.maximumPairs)
        return Status::pairLimit;
    if (!budget.consume(1))
        return Status::workLimit;
    const bool validation = identified(report_.validation);
    const auto& before = command.before;
    if (command.execution != (validation ? report_.validation : report_.fit)
        || before.body.value != domain_.body.value || before.source != domain_.world
        || command.model != domain_.model || command.setup != domain_.setup)
        return Status::wrongDomain;
    if (command.kind != MovementCommandKind::advance || receipt.execution != command.execution
        || receipt.sequence != command.sequence || receipt.status != ExecutionReceiptStatus::applied
        || (event != ExecutionEvent::advanced && event != ExecutionEvent::completed))
        return Status::unconfirmed;
    if (!receipt.observation)
        return Status::missingObservation;
    const auto& after = *receipt.observation;
    if (after.source != domain_.world || after.body.value != domain_.body.value
        || before.owner != command.execution
        || (event == ExecutionEvent::completed ? after.owner.has_value()
                                               : after.owner != before.owner))
        return Status::wrongDomain;
    if (!command.sequence || command.sequence <= sequence_ || before.version < version_
        || after.version <= before.version || (sequence_ && before.time < time_))
        return Status::outOfOrder;
    const double dt = after.time - before.time;
    if (!nonnegative(dt) || !dt || !nonnegative(command.duration) || !command.duration
        || std::abs(dt - command.duration) > settings_.maximumDurationError)
        return Status::clockMismatch;
    const auto& reference = command.reference;
    const auto delta = reference.endVelocity - reference.beginVelocity;
    const auto travel = reference.endPosition - reference.beginPosition;
    const double change = delta.length(), distance = travel.length();
    const double drop = reference.beginVelocity.length() - reference.endVelocity.length();
    const double speed = before.state.velocity.length();
    const double endSpeed = after.state.velocity.length();
    if (!std::isfinite(change) || !std::isfinite(distance) || !std::isfinite(drop)
        || !std::isfinite(speed) || !std::isfinite(endSpeed) || !before.state.position.finite()
        || !after.state.position.finite())
        return Status::numericRange;
    CalibrationDetail sample;
    auto& [response, braking, drift, latency] = sample.readings;
    if (change > settings_.minimumVelocityChange)
        response = dot(after.state.velocity - before.state.velocity, *delta.unit()) / change;
    if (drop > settings_.minimumVelocityChange)
        braking = (speed - endSpeed) / dt;
    if (distance > settings_.minimumTravel)
        drift = cross(after.state.position - before.state.position, *travel.unit()).length() / dt;
    if (command.timing) {
        const auto [sent, applied] = *command.timing;
        if (!(before.time <= sent && sent <= applied && applied <= after.time))
            return Status::clockMismatch;
        latency = applied - sent;
    }

    // Four fixed metrics, O(1) time and space. Publish all or none, including
    // the cursor. An invalid last metric cannot partially train the first.
    auto next = report_.metrics;
    const CalibrationValues<double> magnitudes{change, drop, distance, command.duration};
    for (std::size_t i = 0; i < next.size(); ++i)
        if (sample.readings[i]
            && !accumulate(next[i],
                           *sample.readings[i],
                           speed,
                           dt,
                           magnitudes[i],
                           validation,
                           settings_,
                           settings_.maximumAbsoluteError[i]))
            return Status::numericRange;
    report_.metrics = next;
    ++report_.pairs;
    sequence_ = command.sequence;
    version_ = after.version;
    time_ = after.time;
    if (detail)
        *detail = sample;
    return Status::accepted;
}
} // namespace rgn

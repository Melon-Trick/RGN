// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/calibration.h>
#include <cmath>
#include <cstdio>
#include <limits>
#include <stdexcept>
#include <string_view>

namespace {
using namespace rgn;
using Status = CalibrationStatus;
using Confidence = CalibrationConfidence;
using Metric = CalibrationMetric;
constexpr CalibrationDomain domain{{1}, {2, 1}, {3, 1}, {4, 1}};
constexpr SourceRevision train{5, 1}, test{5, 2};
constexpr CalibrationSettings settings{12, 3, 3, .01, .01, 0., {.125, .25, .125, .03125}};

void require(bool ok, const char* message) {
    if (!ok)
        throw std::runtime_error(message);
}

// One half-second braking interval, with known longitudinal gain, lateral
// drift and an independently timestamped actuator application.
struct Pair {
    CalibrationCommand command{};
    ExecutionReceipt receipt{};
    explicit Pair(std::uint64_t number,
                  SourceRevision run = train,
                  double speed = 4,
                  double response = .75,
                  Vec3 axis = {1, 0, 0},
                  Vec3 lateral = {0, 1, 0}) {
        const auto start = static_cast<double>(number);
        const Vec3 origin{100000., 8., -16.};
        const auto before = MovementObservation{
            domain.body, domain.world, number * 2, start, {origin, axis * speed, {}, 0}, run};
        command = {run,
                   domain.model,
                   domain.setup,
                   number,
                   MovementCommandKind::advance,
                   before,
                   .5,
                   {origin, origin + axis, axis * speed, axis * (speed - 1)},
                   CalibrationTiming{start, start + .0625}};
        auto after = before;
        after.time += .5;
        ++after.version;
        after.state.position = origin + axis + lateral * .125;
        after.state.velocity = axis * (speed - response);
        receipt = {run, number, ExecutionReceiptStatus::applied, {}, after};
    }

    Status send(MovementCalibration& model,
                WorkBudget& budget,
                CalibrationDetail* detail = nullptr,
                ExecutionEvent event = ExecutionEvent::advanced) const {
        return model.observe(command, receipt, event, budget, detail);
    }
};

void estimates() {
    for (auto axis : {Vec3{1, 0, 0}, Vec3{0, -1, 0}, Vec3{0, 0, 1}}) {
        const Vec3 lateral{axis.z, axis.x, axis.y};
        MovementCalibration model(domain, train, settings);
        WorkBudget work(4);
        for (std::uint64_t n = 1; n <= 3; ++n) {
            CalibrationDetail detail;
            Pair pair(n, train, 4, .75, axis, lateral);
            if (n == 3)
                pair.receipt.observation->owner.reset();
            require(pair.send(model,
                              work,
                              &detail,
                              n == 3 ? ExecutionEvent::completed : ExecutionEvent::advanced)
                        == Status::accepted,
                    "confirmed motion");
            require(detail.reading(Metric::response) == .75
                        && detail.reading(Metric::braking) == 1.5
                        && detail.reading(Metric::drift) == .25
                        && detail.reading(Metric::latency) == .0625,
                    "component estimates are invariant under axis rotation and translation");
        }
        auto quiet = Pair(4);
        quiet.command.reference.endVelocity = quiet.command.reference.beginVelocity;
        quiet.command.reference.endPosition = quiet.command.reference.beginPosition;
        quiet.command.timing.reset();
        CalibrationDetail detail;
        require(quiet.send(model, work, &detail) == Status::accepted, "no excitation");
        for (auto& reading : detail.readings)
            require(!reading, "missing measurements are not zero");
        for (const auto& metric : model.report().metrics)
            require(metric.fitted == 3 && metric.confidence == Confidence::unverified,
                    "fit is descriptive");
    }
}

void validation() {
    for (int scenario : {0, 1, 2}) {
        MovementCalibration model(domain, train, settings);
        WorkBudget work(6);
        for (std::uint64_t n = 1; n <= 3; ++n)
            require(Pair(n, train, 2 + n, .5 + .125 * n).send(model, work) == Status::accepted,
                    "fit");
        require(model.beginValidation(train) == Status::invalidInput
                    && model.beginValidation(test) == Status::accepted
                    && model.beginValidation({5, 3}) == Status::invalidInput,
                "freeze once on a distinct run");
        for (std::uint64_t n = 1; n <= 3; ++n) {
            auto pair = Pair(n,
                             test,
                             scenario == 2 && n == 1 ? 9. : 3.5,
                             scenario == 1 && n == 1 ? .25 : .8125,
                             {0, 0, -1},
                             {1, 0, 0});
            require(pair.send(model, work) == Status::accepted, "separate held-out path");
        }
        unsigned index = 0;
        for (const auto& value : model.report().metrics)
            std::printf("rgn-calibration %d %u %llu %llu %llu %lld %lld %lld %u\n",
                        scenario,
                        index++,
                        static_cast<unsigned long long>(value.fitted),
                        static_cast<unsigned long long>(value.checked),
                        static_cast<unsigned long long>(value.outside),
                        std::llround(value.mean * 1e6),
                        std::llround(value.meanAbsoluteError * 1e6),
                        std::llround(value.maximumAbsoluteError * 1e6),
                        static_cast<unsigned>(value.confidence));
        const auto& metric = model.report().metric(Metric::response);
        require(metric.fitted == 3 && metric.mean == .75 && metric.speed.minimum == 3.
                    && metric.speed.maximum == 5. && metric.values.minimum == .625
                    && metric.values.maximum == .875,
                "validation does not train");
        if (scenario == 0) {
            require(metric.checked == 3 && metric.meanAbsoluteError == .0625
                        && metric.maximumAbsoluteError == .0625,
                    "held-out absolute errors");
            for (const auto& value : model.report().metrics)
                require(value.confidence == Confidence::validated, "qualified in range");
        } else if (scenario == 1)
            require(metric.confidence == Confidence::rejected && metric.maximumAbsoluteError == .5,
                    "a bad reading is not hidden by later matches");
        else
            require(metric.confidence == Confidence::outsideRange && metric.outside == 1
                        && metric.checked == 2,
                    "extrapolation does not add confidence");
    }
}

void evidence() {
    MovementCalibration model(domain, train, settings);
    WorkBudget work(32);
    Pair initial(1);
    CalibrationDetail detail;
    require(initial.send(model, work, &detail) == Status::accepted, "first");
    require(initial.send(model, work, &detail) == Status::outOfOrder
                && !detail.reading(Metric::response),
            "duplicate cannot leak previous detail");
    for (int n : {0, 1, 2, 3, 4, 5}) {
        Pair rejected(2);
        if (n == 0)
            ++rejected.command.setup.revision;
        if (n == 1)
            ++rejected.command.model.revision;
        if (n == 2)
            ++rejected.receipt.observation->source.revision;
        if (n == 3)
            ++rejected.receipt.observation->body.value;
        if (n == 4)
            rejected.receipt.observation->owner.reset();
        if (n == 5)
            rejected.command.execution = test;
        require(rejected.send(model, work) == Status::wrongDomain, "mixing setups or epochs");
    }
    for (int n : {0, 1, 2, 3, 4}) {
        Pair pair(2);
        if (n == 0)
            pair.receipt.status = ExecutionReceiptStatus::unknown;
        if (n == 1)
            pair.receipt.status = ExecutionReceiptStatus::declined;
        if (n == 2)
            ++pair.receipt.sequence;
        if (n == 3)
            pair.command.kind = MovementCommandKind::transition;
        require(pair.send(model,
                          work,
                          nullptr,
                          n == 4 ? ExecutionEvent::awaitingReceipt : ExecutionEvent::advanced)
                    == Status::unconfirmed,
                "no uncertainty or foreign receipt in the fit");
    }
    Pair pair(2);
    pair.receipt.observation.reset();
    require(pair.send(model, work) == Status::missingObservation, "missing observation");
    require(Pair(3).send(model, work) == Status::accepted
                && Pair(2).send(model, work) == Status::outOfOrder && model.report().pairs == 2,
            "gaps allowed, older pair refused");
}

void clocks() {
    MovementCalibration model(domain, train, settings);
    WorkBudget work(10);
    for (int k : {0, 1, 2, 3, 4}) {
        Pair pair(1);
        if (k == 0)
            pair.command.timing->dispatched = .875;
        if (k == 1)
            pair.command.timing->applied = .875;
        if (k == 2)
            pair.command.timing->applied = 2;
        if (k == 3)
            pair.receipt.observation->time = 1.75;
        if (k == 4)
            pair.command.timing->dispatched = std::numeric_limits<double>::quiet_NaN();
        require(pair.send(model, work) == Status::clockMismatch, "inconsistent clocks");
    }
    Pair invalid(1);
    invalid.receipt.observation->state.position.x = std::numeric_limits<double>::infinity();
    require(invalid.send(model, work) == Status::numericRange && !model.report().pairs,
            "no partial update");
    Pair valid(1);
    valid.command.timing.reset();
    require(valid.send(model, work) == Status::accepted
                && !model.report().metric(Metric::latency).fitted,
            "receipt interval cannot prove physical latency");
}

void limits() {
    for (int k : {0, 1, 2, 3}) {
        auto invalid = settings;
        if (k == 0)
            invalid.minimumFit = 0;
        if (k == 1)
            invalid.minimumValidation = 10;
        if (k == 2)
            invalid.maximumAbsoluteError[0] = -1;
        if (k == 3)
            invalid.minimumTravel = std::numeric_limits<double>::infinity();
        require(!MovementCalibration(domain, train, invalid).valid(), "invalid limits");
    }
    MovementCalibration model(domain, train, settings);
    WorkBudget zero(0), allowed(13);
    require(Pair(1).send(model, zero) == Status::workLimit && !model.report().pairs, "no grant");
    for (unsigned n = 1; n <= 12; ++n)
        require(Pair(n).send(model, allowed) == Status::accepted, "exact quota");
    require(Pair(13).send(model, allowed) == Status::pairLimit && allowed.used() == 12,
            "fixed capacity");
}
}
int main(int argc, char** argv) {
    try {
        require(argc == 2, "category");
        const std::string_view category = argv[1];
        if (category == "estimates")
            estimates();
        else if (category == "validation")
            validation();
        else if (category == "evidence")
            evidence();
        else if (category == "clocks")
            clocks();
        else if (category == "limits")
            limits();
        else
            return 2;
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}

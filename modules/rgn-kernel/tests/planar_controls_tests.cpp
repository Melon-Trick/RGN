// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/motion/planar_drive.h>
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <stdexcept>
#include <string_view>

namespace {
using namespace rgn;
constexpr Vec3 x{1, 0, 0}, up{0, 1, 0}, z{0, 0, 1};
constexpr PlanarControlSettings layout{up, .001, 1e-12, true};
constexpr std::array rates{20, 40, 80};
using Gate = PlanarControlGate;
struct Frame {
    Vec3 forward, right;
    Vec3 world(double longitudinal, double lateral) const {
        return forward * longitudinal + right * lateral;
    }
};
constexpr std::array frames{Frame{x, z}, Frame{z, x * -1}, Frame{x * -1, z * -1}};
struct Metrics {
    int changes{}, reversals{}, isolated{}, stops{}, arrivals{}, steps{};
    double peak{}, finalError{}, checksum{};
    bool isolatedCandidate{};
    double previousLateral{}, previousForward{};
    void count(double forward, double lateral) {
        const auto sign = [](double v) { return (v > 0) - (v < 0); };
        const int before = sign(previousLateral), after = sign(lateral);
        if (steps) {
            changes += before != after || sign(forward) != sign(previousForward);
            reversals += (before * after < 0) + (previousForward * forward < 0);
            isolated += isolatedCandidate && after == 0;
        }
        isolatedCandidate = before == 0 && after != 0;
        previousLateral = lateral;
        previousForward = forward;
        stops += forward == 0 && lateral == 0;
        checksum += (steps + 1) * (forward + 2 * lateral);
        ++steps;
    }
};

void require(bool ok, const char* message) {
    if (!ok)
        throw std::runtime_error(message);
}

// The old projector has no authority or freshness input. Model the required
// host veto independently, including on the very first interrupted tick.
Vec3 instantaneous(Frame frame, Vec3 desired, bool analog, Gate gate) {
    if (gate == Gate::manual || gate == Gate::stale || gate == Gate::danger)
        return {};
    if (analog)
        return desired / std::max(1.0, desired.length());
    const auto selection = selectPlanarControls(desired, frame.forward, layout);
    require(selection.status == PlanarControlStatus::ready, "valid discrete reference");
    return selection.frame.direction(selection.axes);
}

PlanarDriveSettings policy(bool analog) {
    return {layout,
            analog ? PlanarActuation::analog : PlanarActuation::discrete,
            {1, 160, 4, 10, analog ? .02 : 0},
            {.2, 1, 0, 0, analog ? .00002 : .09, .1, .25}};
}

PlanarDriveInput sample(Frame frame, Vec3 desired) {
    return {{{1}, {2, 3}, 1, 1, {{}, {}, MovementSupport{4}, 0}, SourceRevision{8, 9}},
            frame.forward,
            0,
            .05,
            {desired * .05, desired, frame.forward, {}, 1, 0, {}},
            Gate::active,
            {}};
}
AppliedPlanarControl
confirm(const MovementObservation& observed, PlanarDriveAxes axes, double since) {
    return {observed.body, observed.source, *observed.owner, observed.version, axes, since};
}
PlanarDriveCommand drive(const PlanarDriveSettings& settings, const PlanarDriveInput& in) {
    const auto result = selectPlanarDrive(settings, in);
    require(result.status == PlanarDriveStatus::ready && result.command.has_value(),
            "expected a drive command");
    return *result.command;
}

Metrics route(int hz, Frame frame, bool analog, bool stable = false, bool trace = false) {
    auto input = sample(frame, frame.forward);
    input.step = 1.0 / hz;
    const auto settings = policy(analog);
    Metrics metrics;
    Vec3 position{}, guide{};
    const double dt = 1.0 / hz;
    const auto diagonal = frame.world(1, 1).unit().value();
    const auto bisector = (frame.forward + diagonal) * .5;
    // One second straddling a quantization boundary, one second on a
    // straight with noisy lateral correction, then an exact protected exit.
    for (int tick = 0; tick < 3 * hz; ++tick) {
        const bool exit = tick >= 2 * hz;
        const double noise = (tick % 2 == 0 ? -.015 : .015);
        const auto reference = exit ? frame.right : tick < hz ? bisector : frame.forward;
        guide = guide + reference * dt;
        const auto desired = exit ? reference : reference + frame.right * noise;
        const auto gate = exit ? Gate::protectedPhase : Gate::active;
        Vec3 velocity;
        if (stable) {
            input.gate = gate;
            input.target.position = guide;
            input.target.velocity = desired;
            input.target.exitVelocity = exit ? frame.right : Vec3{};
            input.target.minimumExitSpeed = exit ? 1 : 0;
            auto& observed = input.observed;
            observed.state.position = position;
            const auto command = drive(settings, input);
            if (trace)
                std::printf("rgn-planar %d %d %d %lld %lld %lld %d\n",
                            hz,
                            analog,
                            tick,
                            std::llround(command.axes.longitudinal * 1e9),
                            std::llround(command.axes.lateral * 1e9),
                            std::llround(command.turnRate * 1e9),
                            command.retained);
            // Independent plant with enough acceleration to reach the input
            // this tick. Reconstruct actual motion from axes, never prediction.
            const auto requested = frame.world(command.axes.longitudinal, command.axes.lateral);
            velocity = requested / std::max(1.0, requested.length());
            require((command.predictedVelocity - velocity).length() < 1e-12,
                    "prediction vs applied input");
            const auto since = input.applied && input.applied->axes == command.axes
                                   ? input.applied->heldSince
                                   : observed.time;
            observed.state.velocity = velocity;
            ++observed.version;
            observed.time += dt;
            input.applied = confirm(observed, command.axes, since);
        } else
            velocity = instantaneous(frame, desired, analog, gate);
        if (exit)
            require(velocity == frame.right, "no delayed protected turn");
        metrics.count(dot(velocity, frame.forward), dot(velocity, frame.right));
        position = position + velocity * dt;
        metrics.peak = std::max(metrics.peak, (position - guide).length());
    }
    metrics.finalError = (position - guide).length();
    metrics.arrivals = metrics.finalError <= .005;
    return metrics;
}

void boundary() {
    for (const auto frame : frames)
        for (const int hz : rates)
            for (bool analog : {false, true}) {
                const auto m = route(hz, frame, analog);
                require(m.arrivals && !m.stops, "baseline endpoint and continuity");
                require(analog ? m.reversals == hz : m.reversals == 0,
                        "count inversions separately");
                require(analog ? m.isolated == 0 : m.isolated == hz / 2,
                        "count isolated lateral presses");
                require(m.changes > hz && m.peak > 0, "boundary noise must be measurable");
            }
}
void turn() {
    for (const auto frame : frames)
        for (bool analog : {false, true})
            for (Vec3 target : {frame.forward, frame.right, frame.forward * -1, frame.right * -1})
                require(instantaneous(frame, target, analog, Gate::active) == target,
                        "respond on current tick");
}
void handoff() {
    for (const auto frame : frames)
        for (bool analog : {false, true})
            for (auto gate : {Gate::manual, Gate::danger})
                require(instantaneous(frame, frame.forward, analog, gate) == Vec3{},
                        "veto before effect");
}
void freshness() {
    for (const auto frame : frames) {
        for (bool analog : {false, true})
            require(instantaneous(frame, frame.right, analog, Gate::stale) == Vec3{},
                    "ignore expired input");
        require(selectPlanarControls(frame.forward, up, layout).status
                    == PlanarControlStatus::invalidView,
                "vertical view has no axes");
    }
}
void protectedExit() {
    for (const auto frame : frames)
        for (bool analog : {false, true})
            require(instantaneous(frame, frame.right, analog, Gate::protectedPhase) == frame.right,
                    "preserve mandatory exit direction");
}
void tracking() {
    for (const auto frame : frames)
        for (const int hz : rates)
            for (bool analog : {false, true}) {
                const auto before = route(hz, frame, analog);
                const auto after = route(hz, frame, analog, true);
                require(after.arrivals && after.steps == before.steps && !after.stops,
                        "maintain arrival and progress");
                require(after.peak <= before.peak + 1e-12 && after.finalError <= .0004,
                        "bounded tracking drift");
                require(!after.isolated && !after.reversals && after.changes < before.changes,
                        "reduce oscillation");
            }
}

void feedback() {
    const auto frame = frames.front();
    const auto diagonal = frame.world(1, 1).unit().value();
    auto input = sample(frame, (x + diagonal) * .5 + z * .015);
    auto settings = policy(false);
    const auto original = drive(settings, input);
    require(original.axes == PlanarDriveAxes{1, 1}, "fresh direction");
    const auto confirmed = confirm(input.observed, {1, 0}, .95);
    input.applied = confirmed;
    require(drive(settings, input).retained && drive(settings, input).axes == PlanarDriveAxes{1, 0},
            "confirmed history only");
    for (int variation = 0; variation < 8; ++variation) {
        auto changed = input;
        auto& receipt = *changed.applied;
        switch (variation) {
            case 0:
                ++receipt.body.value;
                break;
            case 1:
                ++receipt.source.revision;
                break;
            case 2:
                ++receipt.owner.identity;
                break;
            case 3:
                ++receipt.version;
                break;
            case 4:
                receipt.heldSince = 1.1;
                break;
            case 5:
                receipt.heldSince = .75;
                break;
            case 6:
                receipt.axes = {.5, 0};
                break;
            case 7:
                changed.applied.reset();
                break;
        }
        const auto next = drive(settings, changed);
        require(!next.retained && next.axes == original.axes,
                "no stale, delayed or refused history");
    }
    for (auto gate : {Gate::protectedPhase, Gate::discontinuity}) {
        input.gate = gate;
        const auto next = drive(settings, input);
        require(!next.retained && next.axes == original.axes, "reset at a hard boundary");
    }
}

void refuse(const PlanarDriveSettings& settings,
            const PlanarDriveInput& in,
            PlanarDriveStatus expected) {
    const auto result = selectPlanarDrive(settings, in);
    require(result.status == expected && !result.command, "refusal cannot carry a command");
}
void safety() {
    using enum PlanarDriveStatus;
    for (bool analog : {false, true}) {
        auto settings = policy(analog);
        auto input = sample(frames.front(), x);
        input.applied = confirm(input.observed, {1, 0}, .9);
        input.gate = Gate::manual;
        refuse(settings, input, manual);
        input.gate = Gate::danger;
        refuse(settings, input, danger);
        input.gate = Gate::stale;
        refuse(settings, input, stale);
        input.gate = Gate::active;
        input.observed.owner.reset();
        refuse(settings, input, manual);
        input = sample(frames.front(), x);
        input.target.position = z;
        input.target.maximumPositionError = .01;
        refuse(settings, input, unreachable);
        input.viewForward = up;
        refuse(settings, input, invalidView);
        input.step = 0;
        refuse(settings, input, invalidInput);
        settings.weights.switchCost = -1;
        refuse(settings, input, invalidSettings);
    }
}

void limits() {
    for (bool analog : {false, true}) {
        auto settings = policy(analog);
        for (int i = 1; i < 360; ++i) {
            const auto view = Vec3{std::cos(i), 0, std::sin(i)};
            auto rotated = sample({view, cross(view, up)}, view);
            const auto forward = drive(settings, rotated);
            require((forward.predictedVelocity - view).length() < 1e-12,
                    "roundoff in a rotated frame must not reject forward motion");
        }
        auto in = sample(frames.front(), x);
        settings.response.acceleration = 2;
        in.target.facing = z;
        auto result = drive(settings, in);
        require(std::abs(result.turnRate - .5) < 1e-12
                    && std::abs(result.predictedVelocity.x - .1) < 1e-12,
                "linear and angular acceleration");
        in.turnRate = 3.9;
        result = drive(settings, in);
        require(result.turnRate == 4, "turn rate cap");
        in.target.alignmentTolerance = .01;
        result = drive(settings, in);
        require(result.axes == PlanarDriveAxes{} && result.turnRate == 4, "align before moving");
        in.observed.state.velocity = x;
        refuse(settings, in, PlanarDriveStatus::unreachable);
        in.target.alignmentTolerance.reset();
        in.turnRate = -9;
        refuse(settings, in, PlanarDriveStatus::unreachable);
        settings = policy(analog);
        settings.weights.reversalCost = 100;
        for (const auto desired : {x * -1, z, z * -1}) {
            in = sample(frames.front(), desired);
            in.applied = confirm(in.observed, {1, 0}, .95);
            require(drive(settings, in).predictedVelocity == desired,
                    "true turn and reversal on first step");
        }
    }
}

void anticipation() {
    for (bool analog : {false, true}) {
        auto settings = policy(analog);
        auto in = sample(frames.front(), x + z * .2);
        in.applied = confirm(in.observed, {1, 0}, .95);
        in.target.exitVelocity = z;
        in.target.minimumExitSpeed = .6;
        if (analog)
            settings.weights.exit = 3;
        const auto next = drive(settings, in);
        require(next.predictedVelocity.z >= .6 && !next.retained, "exit momentum overrides hold");
        in.target.minimumExitSpeed = 1.1;
        refuse(settings, in, PlanarDriveStatus::unreachable);
        in.target.exitVelocity = {};
        refuse(settings, in, PlanarDriveStatus::invalidInput);
        in = sample(frames.front(), x);
        in.observed.state.velocity = up * .5;
        require(drive(settings, in).predictedVelocity.y == .5, "keep vertical motion independent");
    }
}

void measure(int repetitions, bool stable = false) {
    double checksum = 0;
    for (int i = 0; i < repetitions; ++i) {
        auto start = std::chrono::steady_clock::now();
        for (const auto frame : frames)
            for (int hz : rates)
                for (bool analog : {false, true}) {
                    const auto m = route(hz, frame, analog, stable);
                    checksum += m.checksum;
                    if (i == 0 && frame.forward == x)
                        std::printf("route %d %d %d %d %d %d %d %.9f %.9f\n",
                                    hz,
                                    analog,
                                    m.changes,
                                    m.reversals,
                                    m.isolated,
                                    m.stops,
                                    m.arrivals,
                                    m.peak,
                                    m.finalError);
                }
        auto elapsed = std::chrono::steady_clock::now() - start;
        if (i > 0)
            std::printf("sample %lld\n",
                        static_cast<long long>(
                            std::chrono::duration_cast<std::chrono::nanoseconds>(elapsed).count()));
    }
    std::printf("checksum %.9f\n", checksum);
}
}
int main(int argc, char** argv) {
    if (argc != 2)
        return 2;
    const std::string_view category(argv[1]);
    try {
        if (category == "boundary")
            boundary();
        else if (category == "turn")
            turn();
        else if (category == "handoff")
            handoff();
        else if (category == "freshness")
            freshness();
        else if (category == "protected")
            protectedExit();
        else if (category == "tracking")
            tracking();
        else if (category == "feedback")
            feedback();
        else if (category == "limits")
            limits();
        else if (category == "safety")
            safety();
        else if (category == "anticipation")
            anticipation();
        else if (category == "parity") {
            for (auto frame : frames)
                for (auto hz : rates)
                    for (bool analog : {false, true})
                        route(hz, frame, analog, true, true);
        } else if (category == "drive-measure")
            measure(501, true);
        else if (category == "drive-profile")
            measure(2400, true);
        else if (category == "measure")
            measure(501);
        else if (category == "profile")
            measure(2400);
        else
            return 2;
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}

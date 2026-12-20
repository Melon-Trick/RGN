// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/world/planar_controls.h>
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
enum class Gate {
    free,
    manual,
    stale,
    danger,
    protectedPhase
};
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

Metrics route(int hz, Frame frame, bool analog) {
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
        const auto velocity =
            instantaneous(frame, desired, analog, exit ? Gate::protectedPhase : Gate::free);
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
                require(instantaneous(frame, target, analog, Gate::free) == target,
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
void measure(int repetitions) {
    double checksum = 0;
    for (int i = 0; i < repetitions; ++i) {
        auto start = std::chrono::steady_clock::now();
        for (const auto frame : frames)
            for (int hz : rates)
                for (bool analog : {false, true}) {
                    const auto m = route(hz, frame, analog);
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

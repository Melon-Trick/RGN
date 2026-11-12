// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

enum Scene {
    plane,
    stacked,
    ramp
};
typedef struct Rect {
    double left, right, bottom, top;
} Rect;
typedef struct Host {
    enum Scene scene;
    RgnVec3 origin;
    double halfZ;
    unsigned anchors, samples, collisions, normalRefusals;
    uint32_t rotated, seenSupports, omitCapability, overspend, rampClosed;
} Host;

static const Rect obstacle = {6, 12, 3, 9};
static const double halfX = .5, tolerance = 1e-7, tick = .125;
static const double rampGrade = .25, rampShutterX = 9;
static const RgnMove move = {.model = {3, 1},
                             .speed = 32,
                             .acceleration = 64,
                             .range = 16,
                             .maximumDuration = 2,
                             .generationDistance = 5,
                             .duration = 1,
                             .costPerSecond = 1,
                             .metric = rgnGravityPlane,
                             .contact = rgnContinuousSupport,
                             .endpoints = rgnSupportRequired};

static void require(int condition, const char* message) {
    if (!condition) {
        fprintf(stderr, "%s\n", message);
        exit(1);
    }
}

static RgnVec3 world(const Host* host, RgnVec3 p) {
    const RgnVec3 o = host->origin;
    return host->rotated ? (RgnVec3){o.x + p.x, o.y + p.z, o.z - p.y}
                         : (RgnVec3){o.x + p.x, o.y + p.y, o.z + p.z};
}

static RgnVec3 local(const Host* host, RgnVec3 p) {
    const RgnVec3 o = host->origin;
    return host->rotated ? (RgnVec3){p.x - o.x, o.z - p.z, p.y - o.y}
                         : (RgnVec3){p.x - o.x, p.y - o.y, p.z - o.z};
}

static int clip(double point, double delta, double low, double high, double* enter, double* exit) {
    if (delta == 0)
        return point >= low && point <= high;
    const double a = (low - point) / delta, b = (high - point) / delta;
    const double first = a < b ? a : b, last = a < b ? b : a;
    if (first > *enter)
        *enter = first;
    if (last < *exit)
        *exit = last;
    return *enter <= *exit;
}

static int hitsObstacle(const Host* host, RgnVec3 a, RgnVec3 b) {
    // Closed slab intersection of the rest-to-rest chord and expanded
    // obstacle. O(1) time and scratch for this single fixed rectangle.
    double enter = 0, exit = 1;
    return clip(a.x, b.x - a.x, obstacle.left - halfX, obstacle.right + halfX, &enter, &exit)
           && clip(a.z,
                   b.z - a.z,
                   obstacle.bottom - host->halfZ,
                   obstacle.top + host->halfZ,
                   &enter,
                   &exit);
}

static uint64_t support(const Host* host, RgnVec3 p) {
    if (p.x < halfX || p.x > 18 - halfX || p.z < host->halfZ || p.z > 14 - host->halfZ)
        return 0;
    switch (host->scene) {
        case plane:
            return fabs(p.y) <= tolerance && !hitsObstacle(host, p, p) ? 1 : 0;
        case stacked:
            return fabs(p.y - 3) <= tolerance ? 2 : fabs(p.y) <= tolerance ? 1 : 0;
        case ramp:
            return fabs(p.y - p.x * rampGrade) <= tolerance ? 1 : 0;
    }
    return 0;
}

static RgnState at(const Host* host, RgnVec3 p) {
    const uint64_t id = support(host, p);
    return (RgnState){.position = world(host, p), .support = id, .hasSupport = id != 0};
}

static RgnStatus
checkAnchor(void* user, uint64_t body, const RgnState* state, uint64_t available, uint64_t* work) {
    Host* host = user;
    ++host->anchors;
    require(body == 42 && rgnPlanDestroy(NULL) == rgnReentrant, "bounded anchor callback");
    if (!available)
        return rgnWorkLimit;
    *work = host->overspend ? available + 1 : 1;
    const uint64_t id = support(host, local(host, state->position));
    return id && state->hasSupport && state->support == id && state->velocity.x == 0
                   && state->velocity.y == 0 && state->velocity.z == 0
               ? rgnReady
               : rgnInvalid;
}

static RgnStatus sample(void* user,
                        uint32_t polygon,
                        const RgnVec3* point,
                        RgnState* state,
                        uint64_t available,
                        uint64_t* work) {
    Host* host = user;
    (void)polygon;
    ++host->samples;
    if (!available)
        return rgnWorkLimit;
    *work = 1;
    RgnVec3 p = local(host, *point);
    p.y = host->scene == ramp ? p.x * rampGrade : host->scene == stacked && p.y > 1.5 ? 3 : 0;
    *state = at(host, p);
    if (!state->hasSupport)
        return rgnAbsent;
    host->seenSupports |= 1U << state->support;
    return rgnReady;
}

static RgnStatus validate(void* user,
                          uint64_t body,
                          const RgnPhase* phase,
                          const RgnBounds* bounds,
                          uint64_t trajectoryToken,
                          uint64_t available,
                          uint64_t* work) {
    Host* host = user;
    require(body == 42, "whole-body validation sees the requested identity");
    if (!available)
        return rgnWorkLimit;
    *work = 1;
    if (host->omitCapability)
        return rgnUnsupported;
    const RgnVec3 a = local(host, phase->initial.position),
                  b = local(host, phase->terminal.position);
    const uint64_t id = support(host, a);
    if (!id || id != support(host, b) || phase->initial.support != id
        || phase->terminal.support != id)
        return rgnRefused;
    if (host->scene == plane) {
        if (fabs(local(host, bounds->minimum).y) > tolerance
            || fabs(local(host, bounds->maximum).y) > tolerance) {
            ++host->normalRefusals;
            return rgnRefused;
        }
        if (hitsObstacle(host, a, b)) {
            ++host->collisions;
            return rgnCollision;
        }
    }
    // The declared rest-to-rest cubic stays on its chord. Same-height
    // shelves and the ramp are affine surfaces in this fixture.
    double enter = 0, exit = 1;
    if (host->scene == ramp && host->rampClosed
        && clip(a.x, b.x - a.x, rampShutterX - halfX, rampShutterX + halfX, &enter, &exit)) {
        ++host->collisions;
        return rgnCollision;
    }
    return rgnReady;
}

static void rectangle(const Host* host, Rect rect, double y, RgnTriangle* output) {
    const double leftY = host->scene == ramp ? rect.left * rampGrade : y;
    const double rightY = host->scene == ramp ? rect.right * rampGrade : y;
    const RgnVec3 a = world(host, (RgnVec3){rect.left, leftY, rect.bottom});
    const RgnVec3 b = world(host, (RgnVec3){rect.left, leftY, rect.top});
    const RgnVec3 c = world(host, (RgnVec3){rect.right, rightY, rect.top});
    const RgnVec3 d = world(host, (RgnVec3){rect.right, rightY, rect.bottom});
    output[0] = (RgnTriangle){a, b, c};
    output[1] = (RgnTriangle){a, c, d};
}

static RgnGroundInput fixture(const Host* host, RgnVec3 start, RgnVec3 goal) {
    return (RgnGroundInput){.world = {1, 1},
                            .request = {2, 1},
                            .origin = host->origin,
                            .gravity = host->rotated ? (RgnVec3){0, 0, 8} : (RgnVec3){0, -8, 0},
                            .localBounds = {{-1, -1, -1}, {19, 7, 15}},
                            .initial = at(host, start),
                            .terminal = at(host, goal),
                            .body = 42,
                            .up = host->rotated ? rgnNegativeZ : rgnPositiveY,
                            .strategy =
                                host->rotated && host->scene == plane ? rgnDijkstra : rgnAStar,
                            .cellSize = .25,
                            .cellHeight = .25,
                            .bodyHeight = 1,
                            .bodyRadius = .25,
                            .climb = .5,
                            .inputError = .0001,
                            .slopeDegrees = 45,
                            .contourErrorCells = 1.3F,
                            .edgeLengthCells = 12,
                            .verticesPerPolygon = 6,
                            .edgeSpacing = 2,
                            .projectionDistance = .5,
                            .positionError = tolerance,
                            .velocityError = tolerance,
                            .timeError = tolerance,
                            .maximumStep = tick,
                            .work = 4000000,
                            .inputBytes = 4096,
                            .meshTemporaryBytes = 1 << 20,
                            .meshRetainedBytes = 1 << 20,
                            .meshCells = 16384,
                            .sourceStates = 512,
                            .sourceBytes = 1 << 20,
                            .searchStates = 512,
                            .queueEntries = 4096,
                            .searchBytes = 1 << 20,
                            .pathBytes = 1 << 16,
                            .checkBytes = 4096,
                            .sequencePhases = 32,
                            .sequenceScratchBytes = 1 << 18,
                            .sequenceBytes = 1 << 18,
                            .samplingBytes = 4096,
                            .movementChoices = 1};
}

static RgnStatus open(Host* host, RgnGroundInput input, RgnPlan** plan, RgnPlanReport* report) {
    RgnTriangle triangles[8];
    uint64_t count = 2;
    if (host->scene == plane) {
        rectangle(host, (Rect){0, 6, 0, 14}, 0, triangles);
        rectangle(host, (Rect){12, 18, 0, 14}, 0, triangles + 2);
        rectangle(host, (Rect){6, 12, 0, 3}, 0, triangles + 4);
        rectangle(host, (Rect){6, 12, 9, 14}, 0, triangles + 6);
        count = 8;
    } else {
        rectangle(host, (Rect){0, 18, 0, 14}, 0, triangles);
        if (host->scene == stacked) {
            rectangle(host, (Rect){0, 18, 0, 14}, 3, triangles + 2);
            count = 4;
        }
    }
    const RgnGroundHost callbacks = {sample, validate, host};
    RgnMove selected = move;
    if (host->scene == ramp)
        selected.metric = rgnSpatial;
    RgnStatus status = rgnGroundPlanChecked(
        &input, triangles, count, &selected, 1, &callbacks, checkAnchor, plan, report);
    for (unsigned i = 0; status == rgnPlanning && i < 16; ++i)
        status = rgnPlanAdvance(*plan, 512, report);
    require(status == report->status && report->work <= input.work, "bounded dimensional report");
    return status;
}

static RgnVec3 interpolate(RgnVec3 a, RgnVec3 b, double factor) {
    return (RgnVec3){
        a.x + (b.x - a.x) * factor, a.y + (b.y - a.y) * factor, a.z + (b.z - a.z) * factor};
}

static double journey(Host* host, RgnGroundInput input, int expectedPassage) {
    RgnPlan* plan = NULL;
    RgnPlanReport planned;
    const RgnStatus status = open(host, input, &plan, &planned);
    if (status != rgnReady)
        fprintf(stderr,
                "dimension scene=%u status=%u work=%llu\n",
                host->scene,
                status,
                (unsigned long long)planned.work);
    require(status == rgnReady && planned.phases > 0 && host->anchors == 2, "dimensional route");
    const RgnRevision execution = {4, 1};
    RgnObservation observed = {
        .source = input.world, .state = input.initial, .body = input.body, .version = 1};
    RgnExecutionReport report;
    require(rgnExecutionAdmit(plan, &execution, &report) == rgnReady, "one native authority");
    int passage = 0;
    for (unsigned i = 0; i < 256 && report.phase != rgnExecCompleted; ++i) {
        RgnExecutionCommand command;
        require(rgnExecutionPropose(plan, &observed, tick, &command, &report) == rgnReady
                    && command.sequence,
                "dimensional proposal");
        require(command.before.version == observed.version
                    && command.execution.identity == execution.identity,
                "command bound to observed state and owner");
        if (command.kind == rgnCommandBegin) {
            observed.owner = execution;
            observed.hasOwner = 1;
        } else if (command.kind == rgnCommandAdvance) {
            const double f = command.end / command.phase.duration;
            const RgnVec3 a = command.phase.initial.position, b = command.phase.terminal.position;
            const RgnVec3 position = interpolate(a, b, f * f * (3 - 2 * f));
            const double rate = 6 * f * (1 - f) / command.phase.duration;
            const RgnVec3 p = local(host, position);
            observed.state = at(host, p);
            observed.state.velocity =
                (RgnVec3){(b.x - a.x) * rate, (b.y - a.y) * rate, (b.z - a.z) * rate};
            require(observed.state.hasSupport, "integrated body stays in its physical surface");
            if (host->scene == ramp) {
                const RgnVec3 velocity = observed.state.velocity;
                const double vertical = host->rotated ? -velocity.z : velocity.y;
                require(fabs(vertical - velocity.x * rampGrade) <= tolerance,
                        "observed velocity stays tangent to the ramp");
            }
            observed.time += command.end - command.begin;
            if (host->scene == plane && p.x >= obstacle.left && p.x <= obstacle.right) {
                const int side = p.z < obstacle.bottom ? 1 : 2;
                require(!passage || passage == side, "one passage across the obstacle");
                passage = side;
            }
            if (command.phaseFinal && command.releasesAtPhaseEnd)
                observed.hasOwner = 0;
        } else {
            require(command.kind == rgnCommandTransition && observed.hasOwner,
                    "junction keeps authority");
        }
        ++observed.version;
        const RgnExecutionReceipt receipt = {.observation = observed,
                                             .execution = execution,
                                             .sequence = command.sequence,
                                             .disposition = rgnReceiptApplied,
                                             .hasObservation = 1};
        require(rgnExecutionAcknowledge(plan, &receipt, &report) == rgnReady,
                "receipt-backed progress");
    }
    require(report.phase == rgnExecCompleted && report.hasArrival && !report.arrival.hasOwner
                && report.arrival.state.position.x == input.terminal.position.x
                && report.arrival.state.position.y == input.terminal.position.y
                && report.arrival.state.position.z == input.terminal.position.z
                && report.arrival.state.support == input.terminal.support
                && passage == expectedPassage,
            "exact observed dimensional arrival");
    require(rgnPlanDestroy(plan) == rgnReady, "released dimensional plan");
    return observed.time;
}

static void reject(Host* host, RgnGroundInput input, RgnStatus expected) {
    RgnPlan* plan = NULL;
    RgnPlanReport report;
    const RgnStatus status = open(host, input, &plan, &report);
    if (status != expected)
        fprintf(stderr, "expected dimensional refusal=%u got=%u\n", expected, status);
    require(status == expected, "explicit dimensional refusal");
    if (plan)
        require(rgnPlanDestroy(plan) == rgnReady, "refused plan has no authority");
}

static void anchorCases(void) {
    Host host = {.halfZ = .375};
    RgnGroundInput input = fixture(&host, (RgnVec3){2, 0, 4}, (RgnVec3){16, 0, 4});
    input.terminal.position.y = .25;
    reject(&host, input, rgnInvalid);
    require(host.anchors == 2 && !host.samples, "target rejected before source queries");
    host.anchors = 0;
    input.initial = input.terminal;
    reject(&host, input, rgnInvalid);
    require(host.anchors == 1 && !host.samples, "identical invalid anchors are checked once");
    input.initial = input.terminal = at(&host, (RgnVec3){2, 0, 4});
    host.anchors = 0;
    RgnPlan* plan = NULL;
    RgnPlanReport report;
    require(open(&host, input, &plan, &report) == rgnReady && report.phases == 0
                && host.anchors == 1,
            "valid zero-phase request retains its normal result");
    const RgnRevision owner = {4, 1};
    const RgnObservation observed = {
        .source = input.world, .state = input.initial, .body = input.body, .version = 1};
    RgnExecutionReport execution;
    RgnExecutionCommand command;
    require(rgnExecutionAdmit(plan, &owner, &execution) == rgnReady
                && rgnExecutionPropose(plan, &observed, tick, &command, &execution) == rgnReady
                && !command.sequence && execution.phase == rgnExecCompleted && execution.hasArrival
                && execution.authority == rgnAuthorityFree,
            "a valid zero-phase plan observes arrival without taking ownership");
    require(rgnPlanDestroy(plan) == rgnReady, "zero-phase plan is destroyable");
    host.overspend = 1;
    reject(&host, input, rgnWorkLimit);
    host.overspend = 0;
    input.terminal = at(&host, (RgnVec3){16, 0, 4});
    input.sourceStates = 2;
    reject(&host, input, rgnMemoryLimit);
    input.sourceStates = 512;
    host.omitCapability = 1;
    reject(&host, input, rgnUnsupported);
}

static void excursion(void) {
    Host host = {.halfZ = .375};
    RgnGroundInput input = fixture(&host, (RgnVec3){2, 0, 4}, (RgnVec3){4, 0, 4});
    input.inputBytes = 8192;
    const RgnGroundHost callbacks = {NULL, validate, &host};
    const RgnSampledMove sampled = {{5, 1}, input.initial, 0, 1, 4096, 1, 0, rgnContinuousSupport};
    const RgnSampledStep step = {input.terminal, {{2, 0, 4}, {4, .5, 4}}};
    const RgnDeclaredPhase phase = {input.terminal, 1, 0};
    RgnPlan* plan = NULL;
    RgnPlanReport report;
    const RgnStatus status = rgnPrepareGroundSequenceWithSamples(
        &input, NULL, 0, &sampled, 1, &step, 1, &phase, 1, &callbacks, &plan, &report);
    if (status != rgnRefused)
        fprintf(stderr, "off-plane trace status=%u\n", status);
    require(status == rgnRefused && !plan && host.normalRefusals == 1,
            "valid endpoints cannot hide an off-plane swept trace");

    input.terminal = at(&host, (RgnVec3){16, 0, 4});
    const RgnDeclaredPhase shortcut = {input.terminal, 2, 0};
    require(rgnPrepareGroundSequence(&input, &move, 1, &shortcut, 1, &callbacks, &plan, &report)
                    == rgnCollision
                && !plan && host.collisions == 1,
            "closed swept collision is preserved across the C transport");
}

static void reliefFrames(void) {
    const RgnVec3 start = {2, .5, 4}, goal = {16, 4, 4};
    Host reference = {.scene = ramp, .halfZ = .375};
    Host transformed = {.scene = ramp, .origin = {128, -32, 64}, .halfZ = .375, .rotated = 1};
    const RgnGroundInput first = fixture(&reference, start, goal);
    const RgnGroundInput second = fixture(&transformed, start, goal);
    const double time = journey(&reference, first, 0);
    require(time > 0 && fabs(time - journey(&transformed, second, 0)) <= tolerance,
            "equivalent ramp arrival time");
    reference.rampClosed = transformed.rampClosed = 1;
    reject(&reference, first, rgnNoPath);
    reject(&transformed, second, rgnNoPath);
    require(reference.collisions && transformed.collisions, "full-width shutter blocks both ramps");
}

int main(void) {
    const RgnVec3 a = {2, 0, 4}, b = {16, 0, 4};
    Host slim = {.halfZ = .375}, wide = {.halfZ = 1.625};
    const double lower = journey(&slim, fixture(&slim, a, b), 1);
    const double upper = journey(&wide, fixture(&wide, a, b), 2);
    require(upper > lower && slim.collisions && wide.collisions,
            "footprint changes the actual route");
    Host rotated = {.origin = {128, -32, 64}, .halfZ = .375, .rotated = 1};
    journey(&rotated, fixture(&rotated, a, b), 1);
    anchorCases();
    excursion();
    Host levels = {.scene = stacked, .halfZ = .375};
    reject(&levels, fixture(&levels, a, (RgnVec3){2, 3, 4}), rgnNoPath);
    require(levels.seenSupports == 6, "both stacked supports remain distinct in the source");
    reliefFrames();
    printf(
        "dimension C: lower=%.0f upper=%.0f, anchors, swept refusal, frames, stacked levels and ramp\n",
        lower,
        upper);
}

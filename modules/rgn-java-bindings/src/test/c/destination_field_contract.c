// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const RgnGroundInput groundFixture = {
    .world = {1, 1},
    .request = {2, 1},
    .gravity = {0, -10, 0},
    .localBounds = {{-1, -1, -4}, {9, 4, 4}},
    .initial = {.position = {1, .5, 0}, .support = 1, .hasSupport = 1},
    .terminal = {.position = {7, .5, 0}, .support = 1, .hasSupport = 1},
    .body = 42,
    .up = rgnPositiveY,
    .strategy = rgnAStar,
    .cellSize = .25,
    .cellHeight = .125,
    .bodyHeight = 1,
    .bodyRadius = .125,
    .climb = .25,
    .inputError = 1e-5,
    .slopeDegrees = 45,
    .contourErrorCells = 1.3F,
    .edgeLengthCells = 12,
    .verticesPerPolygon = 6,
    .edgeSpacing = 1,
    .projectionDistance = 1,
    .positionError = 1e-6,
    .velocityError = 1e-6,
    .timeError = 1e-6,
    .maximumStep = .125,
    .work = 4000000,
    .inputBytes = 1024,
    .meshTemporaryBytes = 1 << 24,
    .meshRetainedBytes = 1 << 22,
    .meshCells = 1 << 20,
    .sourceStates = 1024,
    .sourceBytes = 1 << 22,
    .searchStates = 1024,
    .queueEntries = 2048,
    .searchBytes = 1 << 22,
    .pathBytes = 1 << 20,
    .checkBytes = 1 << 18,
    .sequencePhases = 64,
    .sequenceScratchBytes = 1 << 20,
    .sequenceBytes = 1 << 20,
    .samplingBytes = 1 << 18,
    .movementChoices = 4,
};
static const RgnMove groundMove = {
    .model = {3, 1},
    .speed = 12,
    .acceleration = 32,
    .range = 8,
    .maximumDuration = 2,
    .generationDistance = 8,
    .duration = 2,
    .costPerSecond = 1,
    .metric = rgnSpatial,
    .contact = rgnContinuousSupport,
    .endpoints = rgnSupportRequired,
};
static const RgnVolumeInput volumeFixture = {
    .world = {1, 1},
    .request = {2, 1},
    .origin = {1000000, -1000000, 2000000},
    .gravity = {0, -10, 0},
    .localBounds = {{0, 0, 0}, {16, 16, 16}},
    .initial = {.position = {2, 4, 4}, .velocity = {.25, 0, 0}, .hostState = 11},
    .terminal = {.position = {14, 4, 4}, .velocity = {.25, 0, 0}, .hostState = 11},
    .body = 42,
    .maximumDepth = 3,
    .strategy = rgnAStar,
    .positionError = 1e-6,
    .velocityError = 1e-6,
    .timeError = 1e-6,
    .maximumStep = .125,
    .work = 4000000,
    .inputBytes = 1024,
    .volumeTemporaryBytes = 1 << 20,
    .volumeRetainedBytes = 1 << 22,
    .volumeCells = 1 << 20,
    .sourceBytes = 1 << 20,
    .sourceScratchBytes = 1 << 20,
    .proposalsPerState = 1024,
    .searchStates = 1024,
    .queueEntries = 2048,
    .searchBytes = 1 << 22,
    .pathBytes = 1 << 20,
    .checkBytes = 1 << 18,
    .sequencePhases = 64,
    .sequenceScratchBytes = 1 << 18,
    .sequenceBytes = 1 << 18,
    .samplingBytes = 1 << 16,
    .movementChoices = 1,
};
static const RgnVolumeMove volumeMove = {
    .movement = {.model = {3, 1},
                 .speed = 100,
                 .acceleration = 100,
                 .range = 100,
                 .maximumDuration = 10,
                 .generationDistance = 100,
                 .duration = 2,
                 .costPerSecond = 1,
                 .metric = rgnSpatial,
                 .contact = rgnEndpointSupport,
                 .endpoints = rgnSupportForbidden},
    .maximumControlAcceleration = 100,
};
static void require(int condition, const char* description) {
    if (!condition) {
        fprintf(stderr, "%s\n", description);
        exit(1);
    }
}
static const RgnTriangle triangles[] = {{{0, 0, -3}, {0, 0, 3}, {8, 0, 3}},
                                        {{0, 0, -3}, {8, 0, 3}, {8, 0, -3}}};
static const RgnSessionRevisions revisions = {{801, 1}, {802, 1}};
typedef struct Host {
    uint64_t validations, samples;
    RgnStatus validation;
    int directed;
} Host;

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
    *state = (RgnState){.position = {point->x, .5, point->z}, .support = 1, .hasSupport = 1};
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
    (void)bounds;
    require(body == 42, "field builder uses the reference body");
    require(rgnDestinationFieldDestroy(NULL) == rgnReentrant, "reentrant callback refused");
    ++host->validations;
    if (!available)
        return rgnWorkLimit;
    *work = 1;
    if (host->validation != rgnReady)
        return host->validation;
    if (host->directed && phase->terminal.position.x < phase->initial.position.x)
        return rgnCollision;
    return rgnReady;
}
static RgnStatus classify(
    void* user, const RgnBounds* bounds, uint32_t* region, uint64_t available, uint64_t* work) {
    (void)user;
    if (!available)
        return rgnWorkLimit;
    *work = 1;
    *region = bounds->maximum.y <= 8   ? rgnVolumeFree
              : bounds->minimum.y >= 8 ? rgnVolumeBlocked
                                       : rgnVolumeMixed;
    return rgnReady;
}
static RgnStatus build(int volume,
                       Host* host,
                       RgnDestinationField** field,
                       RgnDestinationFieldReport* report,
                       int limit) {
    if (volume) {
        RgnVolumeInput input = volumeFixture;
        input.origin = (RgnVec3){0};
        if (limit == 1)
            input.work = 0;
        if (limit == 2)
            input.searchBytes = 1;
        if (limit == 3)
            input.inputBytes = 1;
        if (limit == 4)
            input.sourceBytes = 1;
        if (limit == 5)
            input.proposalsPerState = 1;
        RgnVolumeMove move = volumeMove;
        move.movement.costPerSecond = 0;
        move.movement.generationDistance = 9;
        const RgnVolumeVariant variant = {{0, 0, 0}, 11};
        const RgnVolumeHost callbacks = {classify, validate, host};
        return rgnDestinationFieldVolume(
            &input, &revisions, &variant, 1, &move, 1, &callbacks, field, report);
    }
    RgnGroundInput input = groundFixture;
    input.edgeSpacing = 3;
    if (limit == 1)
        input.work = 0;
    if (limit == 2)
        input.searchBytes = 1;
    if (limit == 3)
        input.inputBytes = 1;
    if (limit == 4)
        input.sourceBytes = 1;
    RgnMove move = groundMove;
    move.costPerSecond = 0;
    move.generationDistance = 3;
    const RgnGroundHost callbacks = {sample, validate, host};
    return rgnDestinationFieldGround(
        &input, &revisions, triangles, 2, &move, 1, &callbacks, field, report);
}
static RgnState canonical(RgnDestinationField* field, uint64_t state) {
    RgnDestinationStateReport report;
    require(rgnDestinationFieldState(field, state, 100000, 1 << 20, &report) == rgnReady
                && report.hasState,
            "canonical physical state retained");
    return report.state;
}
static RgnSteeringFieldObservation observed(RgnState state, uint64_t body) {
    return (RgnSteeringFieldObservation){
        .body = {.source = {1, 1}, .state = state, .body = body, .version = 1, .time = 2},
        .epoch = {.frame = {803, 1}, .time = 2},
        .field = {802, 1}};
}
static void route(int volume) {
    Host host = {.directed = 1};
    RgnDestinationField* field = NULL;
    RgnDestinationFieldReport report;
    require(build(volume, &host, &field, &report, 0) == rgnReady && field,
            "complete zero-cost directed native field");
    printf("domain=%d states=%llu table=%llu source=%llu geometry=%llu initial=%llu goal=%llu\n",
           volume,
           (unsigned long long)report.states,
           (unsigned long long)report.tableBytes,
           (unsigned long long)report.sourceBytes,
           (unsigned long long)report.geometryBytes,
           (unsigned long long)report.initial,
           (unsigned long long)report.destination);
    require(report.states > 1 && report.tableBytes && report.sourceBytes
                && report.geometryControlBytes && report.tablePeakBytes >= report.tableBytes,
            "separate retained owners reported");
    const uint64_t callbacks = host.validations;
    uint64_t state = report.initial, transitions = 0;
    while (state != report.destination) {
        RgnDestinationLookupReport step;
        const RgnStatus status =
            rgnDestinationFieldLookup(field, state, revisions.graph, 100000, &step);
        printf("lookup state=%llu status=%u next=%llu step=%u work=%llu\n",
               (unsigned long long)state,
               status,
               (unsigned long long)step.target,
               step.hasStep,
               (unsigned long long)step.work);
        require(status == rgnReady && step.hasStep && step.work,
                "original directed decision available");
        require(++transitions <= report.states, "zero-cost decisions never cycle");
        const RgnState from = canonical(field, state), to = canonical(field, step.target);
        require(to.position.x >= from.position.x, "one-way physics respected by reverse traversal");
        const double x = to.position.x - from.position.x, y = to.position.y - from.position.y,
                     z = to.position.z - from.position.z;
        const double length = sqrt(x * x + y * y + z * z);
        for (uint64_t body = 42; body <= 43; ++body) {
            RgnSteeringFieldObservation current = observed(from, body);
            current.body.state.position.x += body == 42 ? 0 : .125;
            RgnSteeringSampleReport preference;
            require(rgnDestinationFieldFollow(
                        field, state, &current, &current, .75, 100000, 1 << 20, &preference)
                            == rgnReady
                        && preference.hasPreference,
                    "two compatible bodies read one field independently");
            const RgnVec3 velocity = preference.value.drive.value.velocity;
            require(length > 0 && fabs(velocity.x - .75 * x / length) < 1e-10
                        && fabs(velocity.y - .75 * y / length) < 1e-10
                        && fabs(velocity.z - .75 * z / length) < 1e-10,
                    "preference uses original physical action displacement");
        }
        state = step.target;
    }
    require(transitions >= 2, "field follows multiple original actions, not only a direct edge");
    RgnDestinationLookupReport root;
    require(rgnDestinationFieldLookup(field, state, revisions.graph, 100000, &root) == rgnReady
                && !root.hasStep,
            "root distinguished from missing coverage");
    RgnSteeringFieldObservation current = observed(canonical(field, state), 42);
    RgnSteeringSampleReport preference;
    require(rgnDestinationFieldFollow(
                field, state, &current, &current, .75, 100000, 1 << 20, &preference)
                    == rgnReady
                && preference.hasPreference && preference.value.drive.value.velocity.x == 0
                && preference.value.drive.value.velocity.y == 0
                && preference.value.drive.value.velocity.z == 0,
            "root is zero, without arrival claim");
    require(host.validations == callbacks, "field readers never validate or actuate a body");
    printf("field %s states=%llu work=%llu table=%llu source=%llu geometry=%llu\n",
           volume ? "volume" : "ground",
           (unsigned long long)report.states,
           (unsigned long long)report.work,
           (unsigned long long)report.tableBytes,
           (unsigned long long)report.sourceBytes,
           (unsigned long long)report.geometryBytes);
    require(rgnDestinationFieldDestroy(field) == rgnReady, "field destroyed");
}

static void lifetime(void) {
    for (int volume = 0; volume <= 1; ++volume) {
        Host host = {0};
        RgnDestinationField *first = NULL, *second = NULL;
        RgnDestinationFieldReport report;
        require(build(volume, &host, &first, &report, 0) == rgnReady, "field build");
        const uint64_t callbacks = host.validations;
        require(rgnDestinationFieldShare(first, &second) == rgnReady && second != first,
                "separate handle shares immutable owners");
        require(rgnDestinationFieldDestroy(first) == rgnReady, "construction handle closed");
        RgnState state = canonical(second, report.initial);
        RgnSteeringFieldObservation current = observed(state, 42);
        RgnSteeringSampleReport preference;
        require(rgnDestinationFieldFollow(
                    second, report.initial, &current, &current, 1, 100000, 1 << 20, &preference)
                    == rgnReady,
                "source, callbacks and table survive first handle");
        require(host.validations == callbacks, "sharing does not rebuild global field");
        require(rgnDestinationFieldDestroy(second) == rgnReady, "last handle releases owners");
    }
}
static void validity(void) {
    for (int volume = 0; volume <= 1; ++volume) {
        Host host = {0};
        RgnDestinationField* field = NULL;
        RgnDestinationFieldReport report;
        require(build(volume, &host, &field, &report, 0) == rgnReady, "field build");
        RgnDestinationLookupReport lookup;
        require(
            rgnDestinationFieldLookup(field, report.initial, (RgnRevision){802, 2}, 10000, &lookup)
                    == rgnStale
                && !lookup.hasStep,
            "old graph refused");
        require(rgnDestinationFieldLookup(field, UINT64_MAX, revisions.graph, 10000, &lookup)
                        == rgnNoPath
                    && !lookup.hasStep,
                "uncovered state is not root");
        RgnSteeringFieldObservation current = observed(canonical(field, report.initial), 42);
        RgnSteeringFieldObservation location = current;
        location.body.version = 2;
        RgnSteeringSampleReport preference;
        require(rgnDestinationFieldFollow(
                    field, UINT64_MAX, &current, &current, 1, 10000, 1 << 20, &preference)
                        == rgnMissingData
                    && preference.issue == rgnSteeringMissingFieldSample
                    && !preference.hasPreference,
                "missing field coverage is typed for steering");
        require(rgnDestinationFieldFollow(
                    field, report.initial, &location, &current, 1, 10000, 1 << 20, &preference)
                        == rgnStale
                    && !preference.hasPreference,
                "location of another observation refused");
        ++current.body.source.revision;
        require(rgnDestinationFieldFollow(
                    field, report.initial, &current, &current, 1, 10000, 1 << 20, &preference)
                        == rgnStale
                    && !preference.hasPreference,
                "new world invalidates old physical field");
        require(rgnDestinationFieldDestroy(field) == rgnReady, "field closed");
        host.validation = rgnMissingData;
        require(build(volume, &host, &field, &report, 0) == rgnMissingData && !field,
                "incomplete physical graph never publishes a partial field");
        host.validation = rgnCollision;
        require(build(volume, &host, &field, &report, 0) == rgnReady && field,
                "complete disconnected domain has a root-only field");
        require(rgnDestinationFieldLookup(field, report.initial, revisions.graph, 10000, &lookup)
                        == rgnNoPath
                    && !lookup.hasStep,
                "physical refusal is preserved");
        require(rgnDestinationFieldDestroy(field) == rgnReady, "disconnected field closed");
    }
}

static void resources(void) {
    for (int volume = 0; volume <= 1; ++volume) {
        for (int limit = 1; limit <= (volume ? 5 : 4); ++limit) {
            Host host = {0};
            RgnDestinationField* field = NULL;
            RgnDestinationFieldReport report;
            const RgnStatus status = build(volume, &host, &field, &report, limit);
            printf("quota domain=%d limit=%d status=%u handle=%p\n",
                   volume,
                   limit,
                   status,
                   (void*)field);
            require(status == (limit == 1 ? rgnWorkLimit : rgnMemoryLimit) && !field,
                    "bounded build refuses without publishing");
        }
        Host host = {0};
        RgnDestinationField* field = NULL;
        RgnDestinationFieldReport report;
        require(build(volume, &host, &field, &report, 0) == rgnReady, "field build");
        RgnDestinationLookupReport lookup;
        require(rgnDestinationFieldLookup(field, report.initial, revisions.graph, 0, &lookup)
                        == rgnWorkLimit
                    && !lookup.hasStep,
                "lookup has independent reader budget");
        RgnSteeringFieldObservation current = observed(canonical(field, report.initial), 42);
        RgnSteeringSampleReport preference;
        require(rgnDestinationFieldFollow(
                    field, report.initial, &current, &current, 1, 0, 1 << 20, &preference)
                        == rgnWorkLimit
                    && !preference.hasPreference,
                "flow has independent reader budget");
        require(rgnDestinationFieldFollow(
                    field, report.initial, &current, &current, 1, 100000, 1 << 20, &preference)
                        == rgnReady
                    && preference.hasPreference,
                "reader refusal does not poison the shared field");
        require(rgnDestinationFieldDestroy(field) == rgnReady, "field closed");
    }
}
int main(int argc, char** argv) {
    if (argc != 2)
        return 2;
    if (!strcmp(argv[1], "ground"))
        route(0);
    else if (!strcmp(argv[1], "volume"))
        route(1);
    else if (!strcmp(argv[1], "lifetime"))
        lifetime();
    else if (!strcmp(argv[1], "validity"))
        validity();
    else if (!strcmp(argv[1], "resources"))
        resources();
    else
        return 2;
    printf("destination %s passed\n", argv[1]);
    return 0;
}

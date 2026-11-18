// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/search.h>
#include <stdio.h>

static void retire(void* state) {
    *(bool*)state = true;
}

static RgnSearchChoice
choose(void* state, RgnSearchScope scope, RgnSearchState initial, RgnSearchLimits limits) {
    (void)state;
    (void)scope;
    (void)initial;
    (void)limits;
    return rgnSearchUseDijkstra;
}

static RgnSearchEvaluation evaluate(void* state, RgnSearchScope scope, RgnSearchState vertex) {
    (void)state;
    (void)scope;
    RgnSearchEvaluation result = {rgnSearchSourceReady, vertex.value == 2, 0.0};
    return result;
}

static RgnSearchSourceStatus expand(void* state, RgnSearchScope scope, RgnSearchState vertex) {
    (void)state;
    if (vertex.value >= 2)
        return rgnSearchSourceReady;
    RgnSearchTransition edge = {{vertex.value + 1}, {vertex.value + 10}, 0.5, 0};
    return rgnSearchOffer(scope, edge) ? rgnSearchSourceReady : rgnSearchSourceWorkLimit;
}

int main(void) {
    if (rgnSearchAbiFingerprint() != rgnSearchAbiFingerprintValue) {
        fputs("C search ABI fingerprint mismatch\n", stderr);
        return 1;
    }
    bool retired = false;
    RgnSearchHost host = {0};
    host.state = &retired;
    host.retire = retire;
    host.revision.identity = 1;
    host.revision.revision = 1;
    host.exhaustion = rgnSearchSourceReady;
    host.create = choose;
    host.evaluate = evaluate;
    host.expand = expand;
    RgnSearchState initial = {0};
    RgnSearchLimits limits = {8, 8, 65536};
    RgnSearchOpened opened = rgnSearchOpen(host, initial, limits, rgnSearchHandleBytes(), 1024);
    if (opened.status != rgnSearchInProgress || opened.query == NULL || retired) {
        fprintf(stderr, "C search opening status %u\n", (unsigned)opened.status);
        rgnSearchRelease(opened.query);
        return 2;
    }
    RgnSearchReport report = rgnSearchAdvance(opened.query, 8);
    RgnSearchStep path[3] = {0};
    RgnSearchCopyStatus copied = rgnSearchCopyPath(opened.query, path, 3);
    rgnSearchRelease(opened.query);
    if (!retired || report.status != rgnSearchFound || report.pathSize != 3 || report.cost != 1.0
        || copied != rgnSearchCopyCopied || path[0].state.value != 0 || path[1].state.value != 1
        || path[2].state.value != 2 || !path[2].action.present
        || path[2].action.value.value != 11) {
        fprintf(stderr,
                "C search status %u, copy %u, path size %zu, cost %g\n",
                (unsigned)report.status,
                (unsigned)copied,
                report.pathSize,
                report.cost);
        return 3;
    }
    return 0;
}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.WrongThreadException;
import java.lang.foreign.MemorySegment;
import java.lang.ref.WeakReference;
import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Vec3;
import rgn.internal.jni.navigation.context.NativeContext;
import rgn.movement.Contact;
import rgn.movement.EndpointSupport;
import rgn.movement.HostMovementModel;
import rgn.movement.MovementDescription;
import rgn.movement.MovementMetric;
import rgn.movement.MovementModel;
import rgn.movement.MovementValidator;
import rgn.movement.State;
import rgn.movement.catalogue.MovementCatalogue;
import rgn.movement.preparation.PreparationSettings;
import rgn.navigation.NavigationPlan;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.context.AgentPlanRequest;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.context.NavigationSourceComposition.Domain;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.search.IncrementalStrategy;
import rgn.navigation.search.SearchQuery.SearchException;
import rgn.navigation.search.SearchSpace.Availability;
import rgn.navigation.search.SearchSpace.Context;
import rgn.navigation.search.SearchStrategy;
import rgn.navigation.search.SearchRegistry;
import rgn.navigation.session.NavigationSession;
import rgn.navigation.source.MovementSource;
import rgn.support.Revision;
import rgn.support.Status;

/** Public source callbacks compose native physics, search, repair and one observed authority. */
public final class MovementSourceContract {
    private static final long WORK = 10_000_000;
    private static final long GOAL = Long.MIN_VALUE + 7, ACTION = Long.MIN_VALUE + 91;
    private static final Vec3 ZERO = new Vec3(0, 0, 0);
    static final State INITIAL = new State(ZERO, ZERO, OptionalLong.empty(), 9);
    static final State TERMINAL = new State(new Vec3(2, 0, 0), ZERO, OptionalLong.empty(), 9);
    private static final Revision SOURCE = new Revision(22, 1);
    static final Revision WORLD = new Revision(7, 1);
    static final Revision CATALOGUE_REVISION = new Revision(201, 1);
    static final MovementCatalogue.Limits CATALOGUE_LIMITS =
        new MovementCatalogue.Limits(2, 64, 2, 65536, 65536, WORK, 65536);
    private static final NavigationContext.Limits LIMITS =
        new NavigationContext.Limits(0, 0, 0, 65536, WORK, 4096, 65536);
    private static final IllegalStateException MARKER =
        new IllegalStateException("host source marker");
    private MovementSourceContract() {}
    private static void require(boolean value, String text) {
        if (!value)
            throw new AssertionError(text);
    }
    static List<MovementCatalogue.Entry> catalogueEntries() {
        var physical = new MovementDescription(100, 100, 100, 10, 1, 0, 0, MovementMetric.SPATIAL,
                                               Contact.ENDPOINT_SUPPORT, EndpointSupport.FORBIDDEN,
                                               OptionalDouble.of(100), false, Optional.empty());
        var generation = new MovementCatalogue.Generation(100, List.of(1.0));
        return List.of(
            new MovementCatalogue.Entry(
                "beta", new MovementCatalogue.Declared(new Revision(4, 1), physical), generation),
            new MovementCatalogue.Entry(
                "alpha", new MovementCatalogue.Declared(new Revision(3, 1), physical), generation));
    }
    static MovementCatalogue catalogue() {
        var result =
            MovementCatalogue.create(CATALOGUE_REVISION, catalogueEntries(), CATALOGUE_LIMITS);
        require(result.report().status() == Status.READY, "native directory for physical source");
        return result.catalogue().orElseThrow();
    }
    private enum RefusalSite { STATE, EXPAND, DESCRIBE }
    static final class Host implements MovementSource {
        long version = 1, calls, revisions, validations;
        long model = 1, actionId = ACTION;
        boolean empty, invalidState, missingState, missingAction, blocked, drift, scratchFailure;
        RefusalSite workFailure;
        boolean swallowStaging, stagingRefused, reemit, reentered, sawGoal, sawAction;
        Throwable revisionError, stateError, expandError, describeError;
        Availability completeness = Availability.READY;
        Context saved;
        Sink savedSink;
        MemorySegment scratch;
        Runnable during, duringValidation;
        private boolean exceedsWork(RefusalSite site, Context context) {
            if (workFailure != site)
                return false;
            require(!context.consume(context.remainingWork() + 1), "work refused");
            return true;
        }
        @Override
        public Revision revision() {
            ++revisions;
            if (revisionError != null)
                throw (RuntimeException)revisionError;
            return new Revision(22, version);
        }
        @Override
        public Node state(long id, Context context) {
            ++calls;
            sawGoal |= id == GOAL;
            saved = context;
            boolean refused = exceedsWork(RefusalSite.STATE, context);
            if (stateError != null)
                throw (RuntimeException)stateError;
            if (refused)
                return null;
            if (scratchFailure) {
                try {
                    context.allocate(1 << 24, 8);
                    throw new AssertionError("scratch unexpectedly fit");
                } catch (IllegalStateException expected) {
                    return null;
                }
            } else
                scratch = context.allocate(64, 8);
            var value = id == 0 ? INITIAL : TERMINAL;
            if (invalidState)
                value =
                    new State(new Vec3(Double.NaN, 0, 0), ZERO, value.support(), value.hostState());
            return new Node(Availability.READY, missingState || (id != 0 && id != GOAL)
                                                    ? Optional.empty()
                                                    : Optional.of(value));
        }
        Transition transition() {
            return new Transition(0, GOAL, actionId, model,
                                  new MovementModel.Request(INITIAL, TERMINAL, 42, 2));
        }
        @Override
        public Availability expand(long id, Sink sink, Context context) {
            ++calls;
            saved = context;
            savedSink = sink;
            if (exceedsWork(RefusalSite.EXPAND, context)) {
                require(!sink.offer(null), "a refused scope does not read the offered transition");
                return null;
            }
            if (expandError != null)
                throw (RuntimeException)expandError;
            if (during != null)
                during.run();
            if (drift)
                ++version;
            if (!empty && id == 0) {
                try {
                    if (!sink.offer(transition()) && swallowStaging)
                        stagingRefused = true;
                } catch (SearchException failure) {
                    if (!swallowStaging)
                        throw failure;
                    require(failure.status() == Status.MEMORY_LIMIT, "staging refusal");
                    stagingRefused = true;
                }
            }
            return Availability.READY;
        }
        @Override
        public Lookup describe(long action, Context context) {
            ++calls;
            sawAction |= action == actionId;
            saved = context;
            if (exceedsWork(RefusalSite.DESCRIBE, context))
                return null;
            if (describeError != null)
                throw (RuntimeException)describeError;
            return new Lookup(Availability.READY, action == actionId && !missingAction
                                                      ? Optional.of(transition())
                                                      : Optional.empty());
        }
        @Override
        public Presence presence(long id, Context context) {
            ++calls;
            return new Presence(Availability.READY, id == 0 || id == GOAL);
        }
        @Override
        public Availability incoming(long id, Sink sink, Context context) {
            ++calls;
            if (!empty && id == GOAL)
                sink.offer(transition());
            return Availability.READY;
        }
        @Override
        public Availability exhaustion() {
            return completeness;
        }
        MovementValidator validator(boolean collision) {
            return (body, phase, bounds, work) -> {
                ++validations;
                require(body == 42 && phase.model().equals(new Revision(4, 1)),
                        "sorted model and body");
                if (duringValidation != null)
                    duringValidation.run();
                if (reemit && savedSink != null) {
                    reemit = false;
                    try {
                        savedSink.offer(transition());
                        throw new AssertionError("reentrant sink");
                    } catch (SearchException error) {
                        require(error.status() == Status.REENTRANT,
                                "downstream sink reentry refused");
                        reentered = true;
                    }
                }
                return new MovementValidator.Validation(collision ? Status.COLLISION : Status.READY,
                                                        1);
            };
        }
    }
    private static MovementSource minimal(Host host) {
        return new MovementSource() {
            public Revision revision() { return host.revision(); }
            public Node state(long id, Context context) { return host.state(id, context); }
            public Availability expand(long id, Sink sink, Context context) {
                return host.expand(id, sink, context);
            }
            public Lookup describe(long action, Context context) {
                return host.describe(action, context);
            }
        };
    }
    static NavigationContext context(Host host) { return context(host, 8192, LIMITS); }
    private static NavigationContext context(MovementSource source, long callbackBytes,
                                             NavigationContext.Limits limits) {
        try (var models = catalogue()) {
            return NavigationContext.source(
                new NavigationContext.Source(source, models, 0, GOAL,
                                             new MovementSource.Limits(callbackBytes)),
                limits);
        }
    }
    private static NavigationProfile profile(SearchStrategy search, IncrementalStrategy repair) {
        return profile(search, repair, 65536);
    }
    private static NavigationProfile profile(SearchStrategy search, IncrementalStrategy repair,
                                             long sequenceScratchBytes) {
        try (var builder = NavigationProfile.profile()) {
            builder.routing(search)
                .execution(new PreparationSettings(1e-6, 1e-6, 1e-6, .125))
                .limits(new NavigationProfile.Limits(32, 64, 1 << 20, 65536, 65536, 16,
                                                     sequenceScratchBytes, 65536, 65536));
            if (repair != null)
                builder.repair(new NavigationProfile.RepairSettings(new Revision(800, 1), repair,
                                                                    1 << 20, 16));
            return builder.resolveForSource(
                new Revision(200, 1), new NavigationProfile.SetupLimits(WORK, 65536, 0, 0, 0, 0));
        }
    }
    private static AgentPlanRequest request(NavigationContext context, Host host,
                                            SearchStrategy search, IncrementalStrategy repair) {
        try (var profile = profile(search, repair)) {
            return request(context, host, profile, repair != null);
        }
    }
    static AgentPlanRequest request(NavigationContext context, Host host, NavigationProfile profile,
                                    boolean repairing) {
        var request = context.agent(42, new AgentPlanRequest.Limits(65536));
        boolean transferred = false;
        try {
            request.usingProfile(profile)
                .in(new AgentPlanRequest.World(
                    WORLD, ZERO,
                    (body, phase, bounds,
                     work) -> host.validator(host.blocked).validate(body, phase, bounds, work)))
                .from(INITIAL)
                .goal(TERMINAL);
            if (repairing)
                request.planning(new AgentPlanRequest.World(WORLD, ZERO, host.validator(false)));
            transferred = true;
            return request;
        } finally {
            if (!transferred)
                request.close();
        }
    }
    static NavigationPlan.Report ready(NavigationPlan plan) {
        var report = plan.report();
        for (int i = 0; i < 64 && report.status() == Status.PLANNING; ++i)
            report = plan.advance(4);
        return report;
    }
    private static NavigationPlan.Report ready(NavigationSession session) {
        var report = session.report().plan();
        for (int i = 0; i < 64 && report.status() == Status.PLANNING; ++i)
            report = session.advance(4).plan();
        return report;
    }
    private record Outcome(Status status, long work, Throwable cause) {}
    private static Outcome run(AgentPlanRequest request, long work) {
        try (var plan = request.open(new Revision(30, 1), work)) {
            var report = ready(plan);
            return new Outcome(report.status(), report.work(), null);
        } catch (PlanningException error) {
            return new Outcome(error.report().status(), error.report().work(), error.getCause());
        }
    }
    private static Outcome run(Host host, long callbackBytes) {
        try (var context = context(host, callbackBytes, LIMITS);
             var request = request(context, host, SearchStrategy.A_STAR, null)) {
            return run(request, WORK);
        }
    }
    private static void status(Status expected, Runnable operation) {
        try {
            operation.run();
            throw new AssertionError("Expected " + expected);
        } catch (PlanningException error) {
            require(error.report().status() == expected, "refusal " + error.report());
        } catch (SearchException error) {
            require(error.status() == expected, "search refusal " + error.status());
        }
    }
    private static void drive(MovementExecution execution, Revision world) {
        var driver = new ExecutionDriver(42, world, INITIAL);
        for (int step = 0; step < 32 && execution.report().arrival().isEmpty(); ++step) {
            var command = execution.propose(driver.current, .125).command().orElseThrow();
            execution.acknowledge(
                driver.apply(command, ExecutionDriver.references(execution, command)));
        }
        require(driver.effects > 1 &&
                    execution.report().arrival().orElseThrow().equals(driver.current) &&
                    execution.report().authority() == Authority.FREE,
                "observed effects release the sole authority");
        require(Math.abs(driver.current.state().position().x() - 2) < 1e-6,
                "host endpoint reached");
    }
    private static void registryCapture() {
        var host = new Host();
        try (var models = catalogue();
             var search =
                 SearchRegistry.create(new SearchRegistry.Limits(1, 128, 1000, 8192, 8192, 2))
                     .registry()
                     .orElseThrow();
             var repair = IncrementalContextContract.registry(2, 8192)) {
            var setup = new NavigationContext.Source(host, models, 0, GOAL,
                                                     new MovementSource.Limits(8192));
            try (var context = NavigationContext.source(setup, LIMITS, search);
                 var request = request(context, host, SearchStrategy.A_STAR, null)) {
                status(Status.AUTHORITY_UNRESOLVED, search::close);
                require(run(request, WORK).status() == Status.READY, "captured static registry");
            }
            try (var context = NavigationContext.source(setup, LIMITS, search, repair);
                 var request =
                     request(context, host, SearchStrategy.A_STAR, IncrementalStrategy.LPA_STAR);
                 var session =
                     request.openSession(new AgentPlanRequest.SessionRevisions(
                                             SOURCE, new Revision(24, 1), new Revision(30, 1)),
                                         WORK)) {
                status(Status.AUTHORITY_UNRESOLVED, search::close);
                status(Status.AUTHORITY_UNRESOLVED, repair::close);
                require(ready(session).status() == Status.READY,
                        "captured static/repair registries");
            }
        }
    }
    private static void composition() {
        registryCapture();
        for (var search : SearchStrategy.values()) {
            var host = new Host();
            try (var context = context(host, 8192, LIMITS);
                 var request = request(context, host, search, null);
                 var plan = request.open(new Revision(30, 1), WORK)) {
                require(ready(plan).status() == Status.READY, "physical " + search);
                require(plan.phase(0).orElseThrow().duration() == 2 && host.calls > 0,
                        "host duration outside catalogue generation");
                drive(plan.admit(new Revision(70, 1)), WORLD);
            }
        }
        var host = new Host();
        try (var context = context(minimal(host), 8192, LIMITS);
             var request = request(context, host, SearchStrategy.A_STAR, null)) {
            require(run(request, WORK).status() == Status.READY, "minimal static capabilities");
        }
    }
    private static void contracts() {
        var host = new Host();
        host.model = 99;
        require(run(host, 8192).status() == Status.INVALID, "invalid model index");
        host = new Host();
        host.invalidState = true;
        require(run(host, 8192).status() == Status.INVALID, "invalid canonical state");
        host = new Host();
        host.missingState = true;
        require(run(host, 8192).status() == Status.INVALID, "missing canonical endpoint");
        host = new Host();
        host.missingAction = true;
        require(run(host, 8192).status() == Status.INVALID,
                "describe cannot forget an offered action");
        host = new Host();
        host.blocked = true;
        require(run(host, 8192).status() == Status.NO_PATH,
                "physical rejection cannot publish a path");
        host = new Host();
        host.reemit = true;
        require(run(host, 8192).status() == Status.INVALID && host.reentered,
                "ignored downstream sink reentry remains latched");
        host = new Host();
        host.drift = true;
        require(run(host, 8192).status() == Status.STALE, "source drift refuses search");
        host = new Host();
        host.empty = true;
        require(run(host, 8192).status() == Status.NO_PATH, "finite exhaustion");
        host.completeness = Availability.MISSING_DATA;
        require(run(host, 8192).status() == Status.MISSING_DATA,
                "incomplete source cannot claim NoPath");
        host = new Host();
        host.stateError = MARKER;
        var failure = run(host, 8192);
        require(failure.status() == Status.CALLBACK_FAILURE && failure.cause() == MARKER,
                "state exception cause");
        host = new Host();
        try (var context = context(host, 8192, LIMITS);
             var request = request(context, host, SearchStrategy.A_STAR, null)) {
            host.revisionError = MARKER;
            var first = run(request, WORK);
            long calls = host.revisions;
            host.revisionError = null;
            var second = run(request, WORK);
            require(first.status() == Status.CALLBACK_FAILURE &&
                        second.status() == Status.CALLBACK_FAILURE &&
                        first.cause() == MARKER && second.cause() == MARKER &&
                        host.revisions == calls,
                    "latched revision fault retains cause without another upcall: " + first +
                        ", " + second + ", revisions=" + calls + "/" + host.revisions);
        }
        host = new Host();
        try (var context = context(host, 8192, LIMITS);
             var request = request(context, host, SearchStrategy.A_STAR, null)) {
            host.stateError = MARKER;
            require(run(request, WORK).cause() == MARKER, "transient error observed");
            host.stateError = null;
            var next = run(request, WORK);
            require(next.status() == Status.READY && next.cause() == null,
                    "next query has no stale transient cause");
        }
        host = new Host();
        try (var context = context(host, 8192, LIMITS);
             var request = context.agent(42, new AgentPlanRequest.Limits(65536));
             var builder =
                 ProfileCompositionContract.builder(ProfileCompositionContract.settings());
             var selected = builder.resolve(new Revision(201, 1))) {
            request.usingProfile(selected)
                .in(new AgentPlanRequest.World(WORLD, ZERO, host.validator(false)))
                .from(INITIAL)
                .goal(TERMINAL);
            require(run(request, WORK).status() == Status.UNSUPPORTED && host.calls == 0,
                    "selected profile is never silently stripped to fit an advanced source");
        }
        host = new Host();
        try (var context = context(host, 8192, LIMITS);
             var request =
                 request(context, host, SearchStrategy.A_STAR, IncrementalStrategy.LPA_STAR)) {
            status(Status.STALE,
                   ()
                       -> request.openSession(
                           new AgentPlanRequest.SessionRevisions(
                               new Revision(23, 1), new Revision(24, 1), new Revision(30, 1)),
                           WORK));
            require(host.calls == 0, "unrelated source identity refuses before physical callbacks");
        }
        host = new Host();
        try (var context = context(host, 8192, LIMITS);
             var request = request(context, host, SearchStrategy.A_STAR, null)) {
            request.from(Domain.GROUND, INITIAL);
            require(run(request, WORK).status() == Status.UNSUPPORTED && host.calls == 0,
                    "source context never invents a Ground endpoint capability");
        }
        transientPlanFailure();
        host = new Host();
        try (var context = context(minimal(host), 8192, LIMITS);
             var request =
                 request(context, host, SearchStrategy.A_STAR, IncrementalStrategy.LPA_STAR)) {
            try (var session =
                     request.openSession(new AgentPlanRequest.SessionRevisions(
                                             SOURCE, new Revision(24, 1), new Revision(30, 1)),
                                         WORK)) {
                require(ready(session).status() == Status.UNSUPPORTED,
                        "missing incremental capabilities");
            } catch (PlanningException error) {
                require(error.report().status() == Status.UNSUPPORTED,
                        "unsupported session opening");
            }
        }
    }
    private static void transientPlanFailure() {
        var host = new Host();
        try (var context = context(host, 8192, LIMITS);
             var first = request(context, host, SearchStrategy.A_STAR, null);
             var second = request(context, host, SearchStrategy.A_STAR, null);
             var failed = first.open(new Revision(30, 1), WORK)) {
            host.expandError = MARKER;
            status(Status.CALLBACK_FAILURE, () -> ready(failed));
            host.expandError = null;
            require(run(second, WORK).status() == Status.READY,
                    "independent query clears transient source error");
            try {
                failed.advance(4);
                throw new AssertionError(
                    "Terminal plan lost its callback cause after another query");
            } catch (PlanningException error) {
                require(error.report().status() == Status.CALLBACK_FAILURE &&
                            error.getCause() == MARKER,
                        "terminal plan keeps its own original failure");
            }
        }
    }
    private static Status scratchGrant(AgentPlanRequest request, long bytes) {
        try (var profile = profile(SearchStrategy.A_STAR, null, bytes)) {
            request.usingProfile(profile);
        }
        return run(request, WORK).status();
    }
    private static void scratchBoundary() {
        var host = new Host();
        try (var context = context(host, 8192, LIMITS);
             var request = request(context, host, SearchStrategy.A_STAR, null)) {
            long insufficient = 0, sufficient = 65536;
            require(scratchGrant(request, sufficient) == Status.READY, "scratch baseline");
            require(scratchGrant(request, insufficient) == Status.MEMORY_LIMIT,
                    "zero scratch refuses");
            // Test-only calibration of the smallest explicit native scratch grant for
            // this unchanged allocation trace. Includes PMR block overhead; not RSS,
            // not a runtime retry or budget policy. Never changes the production grant.
            while (sufficient - insufficient > 1) {
                long candidate = insufficient + (sufficient - insufficient) / 2;
                var status = scratchGrant(request, candidate);
                require(status == Status.READY || status == Status.MEMORY_LIMIT,
                        "scratch boundary status");
                if (status == Status.READY)
                    sufficient = candidate;
                else
                    insufficient = candidate;
            }
            require(scratchGrant(request, sufficient) == Status.READY &&
                        scratchGrant(request, sufficient - 1) == Status.MEMORY_LIMIT,
                    "native sequence/source scratch exact grant and one short");
            System.out.println("physical source sequenceScratch minimum=" + sufficient);
        }
    }
    private static void resources() {
        scratchBoundary();
        NavigationContext.Report measured;
        var host = new Host();
        try (var context = context(host, 8192, LIMITS)) {
            measured = context.report();
        }
        require(host.calls == 0 && host.revisions == 0, "capture does not execute topology");
        var exact =
            new NavigationContext.Limits(0, 0, 0, measured.peakBytes(), measured.work(),
                                         0, measured.wireBytes());
        try (var context = context(host, 8192, exact)) {
            require(context.report().status() == Status.READY,
                    "exact context caps with no transient conversion table");
        }
        for (int shortage = 0; shortage < 3; ++shortage) {
            var limits = new NavigationContext.Limits(
                0, 0, 0, measured.peakBytes() - (shortage == 0 ? 1 : 0),
                measured.work() - (shortage == 1 ? 1 : 0),
                0, measured.wireBytes() - (shortage == 2 ? 1 : 0));
            try {
                context(host, 8192, limits);
                throw new AssertionError("context shortage accepted");
            } catch (NavigationContext.CreationException error) {
                require(error.report().status() ==
                            (shortage == 1 ? Status.WORK_LIMIT : Status.MEMORY_LIMIT),
                        "context shortage " + error.report());
            }
        }
        var controls = NativeContext.sourceControls();
        long staging = Math.max(controls.nodeBytes(), Math.max(controls.lookupBytes(),
            controls.statusBytes() + controls.transitionBytes()));
        require(run(new Host(), staging).status() == Status.READY, "exact callback staging");
        require(run(new Host(), staging - 1).status() == Status.MEMORY_LIMIT,
                "callback staging one short");
        for (var site : RefusalSite.values()) {
            var source = new Host();
            source.workFailure = site;
            try (var context = context(source, 8192, LIMITS);
                 var request = request(context, source, SearchStrategy.A_STAR, null)) {
                var failure = run(request, WORK);
                require(failure.status() == Status.WORK_LIMIT && failure.cause() == null,
                        "refused " + site + " cannot replace the work refusal: " + failure);
                if (site == RefusalSite.STATE) {
                    source.stateError = MARKER;
                    var throwable = run(request, WORK);
                    require(throwable.status() == Status.CALLBACK_FAILURE &&
                                throwable.cause() == MARKER,
                            "actual source exception survives the work refusal");
                    source.stateError = null;
                }
                source.workFailure = null;
                require(run(request, WORK).status() == Status.READY,
                        "a separate request can use the same source after " + site);
            }
        }
        host = new Host();
        host.scratchFailure = true;
        var scratchRefusal = run(host, 8192);
        require(scratchRefusal.status() == Status.MEMORY_LIMIT && scratchRefusal.cause() == null,
                "null result cannot replace the scratch refusal: " + scratchRefusal);
        host = new Host();
        host.swallowStaging = true;
        long offerBytes = controls.statusBytes() + controls.transitionBytes();
        require(run(host, offerBytes - 1).status() == Status.MEMORY_LIMIT && host.stagingRefused,
                "ignored offer staging refusal remains latched");
        host = new Host();
        try (var context = context(host, 8192, LIMITS);
             var request = request(context, host, SearchStrategy.A_STAR, null)) {
            var baseline = run(request, WORK);
            require(baseline.status() == Status.READY, "work baseline");
            require(run(request, baseline.work()).status() == Status.READY, "exact query work");
            require(run(request, baseline.work() - 1).status() == Status.WORK_LIMIT,
                    "query work one short");
        }
    }
    private record Detached(NavigationContext context, WeakReference<Host> host) {}
    private static Detached detached() {
        var host = new Host();
        return new Detached(context(host, 8192, LIMITS), new WeakReference<>(host));
    }
    private static void ownership() throws Exception {
        modelOwnership();
        var detached = detached();
        try (var context = detached.context()) {
            System.gc();
            require(detached.host().get() != null,
                    "context arena keeps callback topology strongly reachable");
            try (var request =
                     request(context, detached.host().get(), SearchStrategy.A_STAR, null)) {
                require(run(request, WORK).status() == Status.READY,
                        "source stubs survive caller root retirement");
            }
        }
        var host = new Host();
        try (var context = context(host, 8192, LIMITS);
             var request = request(context, host, SearchStrategy.A_STAR, null)) {
            var failure = new AtomicReference<Throwable>();
            var thread = Thread.ofPlatform().start(() -> {
                try {
                    context.close();
                } catch (Throwable error) {
                    failure.set(error);
                }
            });
            thread.join();
            require(failure.get() instanceof WrongThreadException, "context owner thread");
            host.during = () -> status(Status.REENTRANT, context::close);
            context.close();
            try (var plan = request.open(new Revision(30, 1), WORK)) {
                request.close();
                System.gc();
                require(ready(plan).status() == Status.READY,
                        "callbacks survive both owner closes and GC");
                try {
                    host.saved.remainingWork();
                    throw new AssertionError("expired scope");
                } catch (IllegalStateException expected) {
                }
                require(!host.scratch.scope().isAlive(), "native scratch view expired");
                try {
                    host.savedSink.offer(host.transition());
                    throw new AssertionError("expired sink");
                } catch (IllegalStateException expected) {
                }
                drive(plan.admit(new Revision(70, 1)), WORLD);
            }
        }
    }
    private static void modelOwnership() {
        try (var model = MovementCatalogueContract.unsupported(); var base = catalogue()) {
            var row = new MovementCatalogue.Entry(
                "zeta", new MovementCatalogue.Hosted(new Revision(9, 1), model),
                new MovementCatalogue.Generation(100, List.of(1.0)));
            try (var models =
                     base.derive(new Revision(201, 2), List.of(row), List.of(),
                                 new MovementCatalogue.Limits(3, 64, 3, 65536, 65536, WORK, 65536))
                         .catalogue()
                         .orElseThrow()) {
                var host = new Host();
                try (var context = NavigationContext.source(
                         new NavigationContext.Source(host, models, 0, GOAL,
                                                      new MovementSource.Limits(8192)),
                         LIMITS)) {
                    models.close();
                    base.close();
                    status(Status.AUTHORITY_UNRESOLVED, model::close);
                    try (var request = request(context, host, SearchStrategy.A_STAR, null)) {
                        context.close();
                        status(Status.AUTHORITY_UNRESOLVED, model::close);
                        require(
                            run(request, WORK).status() == Status.READY,
                            "native request retains the unselected model and source after close");
                    }
                }
                model.close();
            }
        }
    }
    private static void episodeDiagnostics() {
        var host = new Host();
        var later = new IllegalArgumentException("later repair episode marker");
        try (var context = context(host, 8192, LIMITS);
             var request =
                 request(context, host, SearchStrategy.A_STAR, IncrementalStrategy.LPA_STAR);
             var session =
                 request.openSession(new AgentPlanRequest.SessionRevisions(
                                         SOURCE, new Revision(24, 1), new Revision(30, 1)),
                                     WORK)) {
            host.describeError = MARKER;
            try {
                ready(session);
                throw new AssertionError("initial describe fault");
            } catch (PlanningException error) {
                require(error.report().status() == Status.CALLBACK_FAILURE &&
                            error.getCause() == MARKER,
                        "first episode cause");
            }
            var refused = session.repair(
                new NavigationSession.Change(SOURCE, new Revision(24, 1), new Revision(24, 2),
                                             new Revision(30, 2), new Revision(0, 0), WORK, 65536),
                new long[] {0, GOAL}, host.validator(false));
            require(!refused.committed() && refused.status() == Status.INVALID,
                    "invalid snapshot refuses before native episode commit");
            try {
                session.advance(4);
                throw new AssertionError("refused repair erased the first fault");
            } catch (PlanningException error) {
                require(error.getCause() == MARKER, "refusal preserves prior cause");
            }
            host.describeError = later;
            var repair = session.repair(
                new NavigationSession.Change(SOURCE, new Revision(24, 1), new Revision(24, 2),
                                             new Revision(30, 2), new Revision(7, 2), WORK, 65536),
                new long[] {0, GOAL}, host.validator(false));
            require(repair.committed(),
                    "physical failed assembly accepts an explicit new episode: " + repair);
            require(session.publishWorld(new Revision(7, 2)) == Status.READY,
                    "publish current episode world explicitly");
            try {
                for (int step = 0; step < 16; ++step)
                    session.advance(4);
                throw new AssertionError("later describe fault: " + session.report());
            } catch (PlanningException error) {
                require(error.report().status() == Status.CALLBACK_FAILURE &&
                            error.getCause() == later,
                        "committed repair must not reuse an earlier episode's cause: " +
                            error.getCause());
            }
            host.describeError = null;
            var recovered = session.repair(
                new NavigationSession.Change(SOURCE, new Revision(24, 2), new Revision(24, 3),
                                             new Revision(30, 3), new Revision(7, 3), WORK, 65536),
                new long[] {0, GOAL}, host.validator(false));
            require(recovered.committed() && recovered.callbackFailure().isEmpty(),
                    "healthy episode has no stale cause");
            require(session.publishWorld(new Revision(7, 3)) == Status.READY,
                    "publish healthy world explicitly");
            require(ready(session).status() == Status.READY &&
                        session.admit(new Revision(70, 1), WORK).committed(),
                    "healthy explicit repair admits");
            drive(session.execution(), new Revision(7, 3));
        }
    }
    private static void publication() {
        episodeDiagnostics();
        var host = new Host();
        try (var context = context(host, 8192, LIMITS);
             var request = request(context, host, SearchStrategy.A_STAR, null);
             var plan = request.open(new Revision(30, 1), WORK)) {
            require(ready(plan).status() == Status.READY, "static prepared");
            long calls = host.calls;
            host.version++;
            drive(plan.admit(new Revision(70, 1)), WORLD);
            require(host.calls == calls, "prepared sequence no longer borrows retired topology");
        }
        for (var strategy :
             List.of(IncrementalStrategy.LPA_STAR, IncrementalStrategy.D_STAR_LITE)) {
            host = new Host();
            if (strategy == IncrementalStrategy.D_STAR_LITE)
                host.actionId = 0;
            try (var context = context(host, 8192, LIMITS);
                 var request = request(context, host, SearchStrategy.A_STAR, strategy);
                 var session =
                     request.openSession(new AgentPlanRequest.SessionRevisions(
                                             SOURCE, new Revision(24, 1), new Revision(30, 1)),
                                         WORK)) {
                require(ready(session).status() == Status.READY,
                        "initial physical session " + strategy);
                require(session.canonicalRange().isEmpty(),
                        "opaque IDs have no invented dense range");
                for (int epoch = 2; epoch <= 3; ++epoch) {
                    boolean blocked = epoch == 2;
                    var world = new Revision(7, epoch);
                    var change = new NavigationSession.Change(
                        SOURCE, new Revision(24, epoch - 1), new Revision(24, epoch),
                        new Revision(30, epoch), world, WORK, 65536);
                    var repair =
                        session.repair(change, new long[] {0, GOAL}, host.validator(blocked));
                    require(repair.committed() && repair.status() == Status.READY,
                            "repair adopted " + repair);
                    require(!session.report().liveWorld().equals(world),
                            "repair never publishes current world");
                    host.blocked = blocked;
                    require(session.publishWorld(world) == Status.READY,
                            "explicit live publication");
                    require(ready(session).status() == (blocked ? Status.NO_PATH : Status.READY),
                            "physical block/reopen " + strategy);
                }
                var path = new NavigationSession.PathStep[2];
                require(session.copyPathSteps(path, 65536).status() == Status.READY &&
                            path[0].state() == 0 && path[0].action().isEmpty() &&
                            path[1].state() == GOAL && path[1].action().orElseThrow() == host.actionId,
                        "opaque path/action copy");
                require(session.admit(new Revision(70, 1), WORK).committed(),
                        "one session authority");
                drive(session.execution(), new Revision(7, 3));
            }
        }
    }
    public static void main(String[] args) throws Exception {
        if (args.length == 3)
            BindingPackageContract.verifyPackage(new String[] {args[0], args[1]});
        NavigationContext.load(Path.of(args[0]));
        String category = args[args.length - 1];
        switch (category) {
        case "composition" -> composition();
        case "contracts" -> contracts();
        case "resources" -> resources();
        case "ownership" -> ownership();
        case "publication" -> publication();
        default -> throw new IllegalArgumentException(category);
        }
        System.out.println("PASS public physical source " + category);
    }
}

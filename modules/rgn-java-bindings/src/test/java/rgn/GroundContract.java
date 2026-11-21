// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.AbstractList;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.dsl.GroundNavigation.World;
import rgn.dsl.GroundNavigation;
import rgn.dsl.GroundProfile;
import rgn.geometry.Bounds;
import rgn.geometry.Triangle;
import rgn.geometry.Vec3;
import rgn.internal.jni.geometry.ground.NativeGroundMesh;
import rgn.internal.jni.navigation.context.NativeContext;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.movement.AnchorValidator;
import rgn.movement.Contact;
import rgn.movement.CubicMovement;
import rgn.movement.EndpointSupport;
import rgn.movement.MovementMetric;
import rgn.movement.MovementPhase;
import rgn.movement.MovementValidator.Validation;
import rgn.movement.State;
import rgn.movement.preparation.MovementPreparation;
import rgn.navigation.NavigationOptions;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.NavigationPlan.Report;
import rgn.navigation.NavigationPlan;
import rgn.navigation.configuration.NavigationSections;
import rgn.navigation.ground.GroundHost;
import rgn.navigation.ground.GroundPlanner;
import rgn.navigation.ground.GroundProfileHandle.NamedMove;
import rgn.navigation.ground.GroundProfileHandle.SetupLimits;
import rgn.navigation.ground.GroundRequest.AttemptLimits;
import rgn.navigation.ground.GroundRequest.Limits;
import rgn.navigation.ground.GroundRequest.Mesh;
import rgn.navigation.ground.GroundRequest.Settings;
import rgn.navigation.ground.GroundRequest.Up;
import rgn.navigation.ground.GroundRequest;
import rgn.navigation.ground.GroundSession;
import rgn.navigation.search.IncrementalStrategy;
import rgn.navigation.search.SearchStrategy;
import rgn.support.Revision;
import rgn.support.Status;

public final class GroundContract {
    private static final Vec3 ZERO = new Vec3(0, 0, 0);
    // The fixture must reach native selection after capturing the composed profile.
    private static final SetupLimits PROFILE_SETUP = new SetupLimits(1024, 8192, 32, 4096, 4096);

    private GroundContract() {}

    public static void main(String[] args) throws Exception {
        var planner = GroundPlanner.load(Path.of(args[0]));
        if (args.length == 2 && args[1].equals("funnel")) {
            groundFunnel(planner);
            return;
        }
        var preparation = MovementPreparation.load(Path.of(args[0]));
        try (var plan = planner.open(request(12, 1024, 4_000_000), new Host(.5))) {
            var report = finish(plan, Status.READY);
            var phase = plan.phase(0).orElseThrow();
            require(report.phases() == 1 && report.cost() == 2 && report.duration() == 2
                    && phase.terminal().position().x() == 7 && plan.phase(1).isEmpty(),
                "C path parity");
            var wrongThread = new AtomicReference<Throwable>();
            var thread = new Thread(() -> {
                try {
                    plan.close();
                } catch (Throwable error) {
                    wrongThread.set(error);
                }
            });
            thread.start();
            thread.join();
            require(wrongThread.get() instanceof WrongThreadException, "owner thread");
        }
        fluentProfile(planner);
        resolvedProfile(planner);
        specializedProfileOpeningScope(planner);
        var tall = new Host(1);
        try (var plan = planner.open(request(12, 1024, 4_000_000), tall)) {
            var failed = finish(plan, Status.NO_PATH);
            require(tall.validations > 0 && plan.phase(0).isEmpty(), "whole-body refusal");
            require(plan.cancel().equals(failed), "cancel leaves a terminal failure inspectable");
            try {
                plan.admit(new Revision(5, 1));
                throw new AssertionError("Refused plan was admitted");
            } catch (IllegalStateException expected) {
                require(plan.report().status() == Status.NO_PATH, "refusal retained");
            }
        }
        var slow = new Host(.5);
        try (var plan = planner.open(request(0, 1024, 4_000_000), slow)) {
            finish(plan, Status.NO_PATH);
            require(slow.validations == 0, "speed refusal before host validation");
        }
        var host = new Host(.5);
        expectFailure(planner, request(12, 0, 4_000_000), host, Status.MEMORY_LIMIT);
        expectFailure(planner, request(12, 1024, 0), host, Status.WORK_LIMIT);
        require(host.samples == 0, "quotas before callback");
        checkedOpening(planner);
        var ordinary = request(12, 1024, 4_000_000);
        long exactInput =
            ordinary.mesh().triangles().size() * NativeGroundMesh.controls().triangleBytes() +
            ordinary.moves().size() * NativeContext.choiceBytes();
        expectFailure(planner, request(12, exactInput - 1, 4_000_000), host, Status.MEMORY_LIMIT);
        require(host.samples == 0, "combined Ground input refused before sampling");
        try (var plan = planner.open(request(12, exactInput, 4_000_000), new Host(.5))) {
            finish(plan, Status.READY);
        }
        host.sampleStatus = Status.MISSING_DATA;
        expectFailure(planner, request(12, 1024, 4_000_000), host, Status.MISSING_DATA);
        host.sampleStatus = Status.STALE;
        expectFailure(planner, request(12, 1024, 4_000_000), host, Status.STALE);

        host = new Host(.5);
        var marker = new IllegalStateException("host query failed");
        try (var plan = planner.open(request(12, 1024, 4_000_000), host)) {
            host.onValidate = () -> {
                try {
                    plan.close();
                    throw new AssertionError("close from callback succeeded");
                } catch (IllegalStateException expected) {
                    throw marker;
                }
            };
            try {
                finish(plan, Status.CALLBACK_FAILURE);
                throw new AssertionError("Callback failure was lost");
            } catch (PlanningException error) {
                require(error.getCause() == marker
                        && error.report().status() == Status.CALLBACK_FAILURE
                        && plan.phase(0).isEmpty(),
                    "callback exception and reentry");
            }
        }
        System.out.println("PASS Java Ground parity, physics, quotas, callbacks, ownership");
        singleSmoothing(planner);
        GroundExecutionContract.run(planner, preparation);
        SampledSearchContract.run(preparation);
        if (args.length == 2 && args[1].equals("measure")) {
            GroundExecutionContract.measure(planner);
        }
    }

    private static void fluentProfile(GroundPlanner planner) {
        var request = request(12, 1024, 4_000_000);
        var navigation = new GroundNavigation(planner);
        var profile = GroundProfile.profile()
                          .movements(request.moves())
                          .routing(request.settings())
                          .limits(request.limits())
                          .build();
        var chain = navigation.agent(request.body())
                        .usingProfile(profile)
                        .in(new World(request.world(), request.mesh(), request.gravity()))
                        .from(request.start());
        var host = new Host(.5);
        try {
            chain.open(request.request(), host);
            throw new AssertionError("Opened an incomplete fluent request");
        } catch (IllegalStateException expected) {
            require(host.validations == 0, "incomplete chain reaches no callbacks");
        }
        chain.goal(request.goal());
        for (int attempt = 0; attempt < 2; ++attempt) {
            var revisions =
                new Revision(request.request().identity(), request.request().revision() + attempt);
            var prior = host.validations;
            try (var plan = chain.open(revisions, host)) {
                var report = finish(plan, Status.READY);
                require(report.phases() == 1 && report.cost() == 2 && report.duration() == 2
                        && plan.phase(0).orElseThrow().terminal().equals(request.goal())
                        && host.validations > prior,
                    "fluent request reaches native plan and host");
            }
        }
        for (boolean prepare : new boolean[] {false, true}) {
            try (var plan = chain.open(request.request(), host)) {
                var before = prepare ? finish(plan, Status.READY) : plan.report();
                var samples = host.samples;
                var validations = host.validations;
                var cancelled = plan.cancel();
                require(cancelled.status() == Status.CANCELLED && cancelled.work() == before.work()
                        && cancelled.phases() == 0 && cancelled.duration() == 0
                        && plan.cancel().equals(cancelled) && plan.report().equals(cancelled)
                        && plan.advance(8).equals(cancelled) && plan.phase(0).isEmpty(),
                    "cancelled plan stays inspectable and releases its prepared sequence");
                try {
                    plan.admit(new Revision(5, 1));
                    throw new AssertionError("Admitted a cancelled plan");
                } catch (IllegalStateException expected) {
                    require(host.samples == samples && host.validations == validations,
                        "cancellation and rejected admission call no host");
                }
            }
        }
        try (var plan = chain.open(request.request(), host)) {
            finish(plan, Status.READY);
            var execution = plan.admit(new Revision(6, 1));
            var before = execution.report();
            try {
                plan.cancel();
                throw new AssertionError("Cancelled after transferring execution");
            } catch (IllegalStateException expected) {
                require(execution.report().equals(before),
                    "plan cancellation cannot interrupt execution");
            }
        }
    }

    private static final class EncodingInterrupted extends RuntimeException {}

    private static void specializedProfileOpeningScope(GroundPlanner planner) {
        var request = request(12, 1024, 4_000_000);
        var setup = PROFILE_SETUP;
        var catalogue = List.of(new NamedMove("floor", request.moves().getFirst()));
        try (var profile = planner.resolveProfile(new Revision(120, 1), new Revision(121, 1),
                 catalogue, List.of("floor"), request.settings(), request.limits(), setup,
                 new NavigationOptions(null, null))) {
            var rejected = new AtomicReference<Status>();
            var interrupted = new EncodingInterrupted();
            var triangles = new AbstractList<Triangle>() {
                @Override
                public Triangle get(int index) {
                    return request.mesh().triangles().get(index);
                }
                @Override
                public int size() {
                    try {
                        profile.close();
                    } catch (PlanningException expected) {
                        require(expected.report().work() == 0, "close refusal before native work");
                        rejected.set(expected.report().status());
                    }
                    // Always abort before the old implementation could pass a freed pointer to C.
                    throw interrupted;
                }
            };
            var mesh = request.mesh();
            var borrowed = new Mesh(triangles, mesh.origin(), mesh.up(), mesh.localBounds(),
                mesh.cellSize(), mesh.cellHeight(), mesh.bodyHeight(), mesh.bodyRadius(),
                mesh.climb(), mesh.inputError(), mesh.slopeDegrees(), mesh.contourErrorCells(),
                mesh.edgeLengthCells(), mesh.minimumRegionCells(), mesh.mergeRegionCells(),
                mesh.verticesPerPolygon());
            var attempt = new GroundRequest.Attempt(request.world(), request.request(),
                request.body(), borrowed, request.gravity(), request.start(), request.goal());
            try (var unexpected = profile.open(attempt, new Host(.5), null)) {
                throw new AssertionError("interrupted encoding was accepted");
            } catch (EncodingInterrupted expected) {
                require(expected == interrupted, "host encoding failure is preserved");
            }
            require(rejected.get() == Status.REENTRANT,
                "specialized profile stays pinned during Java encoding");
            var next = new GroundRequest.Attempt(request.world(), request.request(), request.body(),
                request.mesh(), request.gravity(), request.start(), request.goal());
            var limits = request.limits();
            var noInput = new AttemptLimits(limits.work(), 0, limits.meshTemporaryBytes(),
                limits.meshRetainedBytes(), limits.meshCells());
            try (var unexpected = profile.open(next, new Host(.5), (body, state, work) -> {
                throw new AssertionError("Anchor ran before geometry input admission");
            }, noInput)) {
                throw new AssertionError("Opened without geometry input bytes");
            } catch (PlanningException expected) {
                require(expected.report().status() == Status.MEMORY_LIMIT
                            && expected.report().work() == 0,
                    "geometry input refuses before anchor dispatch or work");
            }
            int[] encodes = {0};
            var guardedTriangles = new AbstractList<Triangle>() {
                @Override
                public Triangle get(int index) {
                    expectProfileReentry(profile::close);
                    expectProfileReentry(() -> profile.open(next, new Host(.5), null));
                    ++encodes[0];
                    return request.mesh().triangles().get(index);
                }
                @Override
                public int size() {
                    return request.mesh().triangles().size();
                }
            };
            var guardedMesh = new Mesh(guardedTriangles, mesh.origin(), mesh.up(),
                mesh.localBounds(), mesh.cellSize(), mesh.cellHeight(), mesh.bodyHeight(),
                mesh.bodyRadius(), mesh.climb(), mesh.inputError(), mesh.slopeDegrees(),
                mesh.contourErrorCells(), mesh.edgeLengthCells(), mesh.minimumRegionCells(),
                mesh.mergeRegionCells(), mesh.verticesPerPolygon());
            var guardedAttempt = new GroundRequest.Attempt(request.world(), request.request(),
                request.body(), guardedMesh, request.gravity(), request.start(), request.goal());
            int[] checks = {0};
            var low = new Host(.5);
            var host = new GroundHost() {
                @Override
                public Sample sample(int polygon, Vec3 point, long availableWork) {
                    return low.sample(polygon, point, availableWork);
                }
                @Override
                public Validation validate(
                    long body, MovementPhase phase, Bounds bounds, long availableWork) {
                    return low.validate(body, phase, bounds, availableWork);
                }
            };
            long setupWork = profile.setupWork();
            var anchors = (AnchorValidator) (body, state, availableWork) -> {
                expectProfileReentry(profile::close);
                expectProfileReentry(() -> profile.open(next, low, null));
                require(availableWork == limits.work() - mesh.triangles().size() - 1 - 2 * checks[0],
                    "anchor work excludes triangle conversion and prior checks");
                ++checks[0];
                return new Validation(Status.READY, 1);
            };
            try (var plan = profile.open(guardedAttempt, host, anchors)) {
                require(checks[0] == 2, "both requested anchors are checked during opening");
                profile.close();
                finish(plan, Status.READY);
                require(encodes[0] == request.mesh().triangles().size() && checks[0] > 0,
                    "encoding and native callbacks use the same pin");
                require(profile.setupWork() == setupWork,
                    "owned setup metadata survives close without renewing work");
            }
        }
        System.out.println(
            "PASS specialized profile pin: encoding, callbacks, restoration and independent plan");
    }

    private static void expectProfileReentry(Runnable operation) {
        try {
            operation.run();
            throw new AssertionError("reentrant profile operation accepted");
        } catch (PlanningException expected) {
            require(expected.report().status() == Status.REENTRANT && expected.report().work() == 0,
                "specialized profile reentry refuses before native work");
        }
    }

    private static void resolvedProfile(GroundPlanner planner) throws InterruptedException {
        var request = request(12, 1024, 4_000_000);
        var catalogue = List.of(new NamedMove("floor", request.moves().getFirst()));
        var profileRevision = new Revision(110, 1);
        var catalogueRevision = new Revision(111, 1);
        var setup = PROFILE_SETUP;
        var builder = GroundProfile.profile().routing(request.settings()).limits(request.limits());
        try (var ignored = builder.movements(catalogue, List.of("unknown"))
                 .resolve(planner, profileRevision, catalogueRevision, setup)) {
            throw new AssertionError("Resolved an unknown movement key");
        } catch (PlanningException error) {
            require(error.report().status() == Status.INVALID && error.report().work() > 0,
                "selection validated by native resolver: " + error.report());
        }
        var exhausted = new SetupLimits(
            setup.work(), setup.inputBytes(), setup.keyBytes(), setup.catalogueBytes(), 0);
        try (var ignored = builder.movements(catalogue, List.of("floor"))
                 .resolve(planner, profileRevision, catalogueRevision, exhausted)) {
            throw new AssertionError("Resolved profile with no selection bytes");
        } catch (PlanningException error) {
            require(error.report().status() == Status.MEMORY_LIMIT && error.report().work() > 0,
                "native selection budget");
        }
        var noSetup = new SetupLimits(
            0, setup.inputBytes(), setup.keyBytes(), setup.catalogueBytes(), setup.selectionBytes());
        var selection = new ArrayList<>(List.of("floor"));
        var moves = new ArrayList<>(catalogue);
        var move = request.moves().getFirst();
        moves.add(new NamedMove("unused", new CubicMovement(
            new Revision(move.model().identity() + 1, move.model().revision()), move.speed(),
            move.acceleration(), move.range(), move.maximumDuration(), move.generationDistance(),
            move.duration(), 0, move.fixedCost(), move.priority(), move.metric(), move.contact(),
            move.endpoints())));
        var options = new NavigationOptions(null, null);
        try (var ignored = planner.resolveProfile(profileRevision, catalogueRevision, moves,
                 selection, request.settings(), request.limits(), noSetup, options)) {
            throw new AssertionError("Resolved profile without setup work");
        } catch (PlanningException error) {
            require(error.report().status() == Status.WORK_LIMIT && error.report().work() == 0,
                "zero setup work is refused without spending credits");
        }

        var navigation = new GroundNavigation(planner);
        var low = new Host(.5);
        var tall = new Host(1);
        try (var profile = planner.resolveProfile(profileRevision, catalogueRevision, moves,
                 selection, request.settings(), request.limits(), setup, options)) {
            require(profile.setupWork() > 0 && profile.setupWork() <= setup.work(),
                "separate setup counter");
            moves.clear();
            selection.set(0, "unused");
            var chain = navigation.agent(request.body())
                            .usingProfile(profile)
                            .in(new World(request.world(), request.mesh(), request.gravity()))
                            .from(request.start())
                            .goal(request.goal());
            var wrongThread = new AtomicReference<Status>();
            var thread = new Thread(() -> {
                try {
                    profile.close();
                } catch (PlanningException error) {
                    wrongThread.set(error.report().status());
                }
            });
            thread.start();
            thread.join();
            require(wrongThread.get() == Status.WRONG_THREAD, "resolved profile thread ownership");
            var limits = request.limits();
            var noWork = new AttemptLimits(0, limits.inputBytes(), limits.meshTemporaryBytes(),
                limits.meshRetainedBytes(), limits.meshCells());
            try (var ignored = chain.open(request.request(), low, noWork)) {
                throw new AssertionError("Opened without attempt work");
            } catch (PlanningException error) {
                require(error.report().status() == Status.WORK_LIMIT && low.samples == 0,
                    "attempt work is independent");
            }
            var next = new Revision(request.request().identity(), request.request().revision() + 1);
            try (var pass = chain.open(request.request(), low);
                var blocked = chain.open(next, tall)) {
                profile.close();
                var report = finish(pass, Status.READY);
                require(report.phases() == 1 && report.cost() == 2
                        && pass.phase(0).orElseThrow().model().equals(
                            request.moves().getFirst().model()),
                    "plan retains the selected model after host mutation and profile close");
                require(pass.preparation().isEmpty(), "specialized Ground has no declaration report");
                finish(blocked, Status.NO_PATH);
                require(
                    low.validations > 0 && tall.validations > 0, "each attempt uses its own host");
            }
            try (var ignored = chain.open(request.request(), low)) {
                throw new AssertionError("Opened from a closed profile");
            } catch (IllegalStateException error) {
                require(!(error instanceof PlanningException),
                    "closed profile refuses before native call");
            }
        }
    }

    private static void groundFunnel(GroundPlanner planner) {
        var limits = new PlanSmoothing.Limits(1, 4096, 8, 16, 1, 0, 1 << 18, 1 << 18);
        var strategy = PlanSmoothing.Strategy.GROUND_FUNNEL;
        var settings = new PlanSmoothing.Settings(List.of(strategy), limits, Optional.empty());
        try (var builder = ProfileCompositionContract.builder(ProfileCompositionContract.settings());
             var profile = builder.smoothing(settings.parameters()).then(strategy).end()
                               .resolve(new Revision(209, 1));
             var child = profile.forRequest(MovementRequestContract.navigation(false),
                                            NavigationSections.builder().build(),
                                            SectionRequestContract.LIMITS)) {
            var configuration = child.sectionRequestReport().orElseThrow().configuration().orElseThrow();
            require(configuration.smoothing().orElseThrow().strategies()
                        .equals(List.of("rgn.ground-funnel")),
                    "the Java DSL selects the native Funnel");
        }
        var fixture = request(12, 1024, 4_000_000, 3.25, 4);
        try (var plan = planner.openWithSmoothing(fixture, new Host(.5), settings)) {
            var before = finish(plan, Status.READY);
            require(before.phases() > 1, "the declared generation radius creates multiple phases");
            var first = plan.phase(0).orElseThrow();
            var last = plan.phase(before.phases() - 1).orElseThrow();
            var version = plan.smoothingRevision().orElseThrow();
            var result = plan.smooth(funnelInput(version));
            require(result.status() == Status.READY && result.committed() &&
                        result.completedPasses() == 1 && result.changed() && result.attempts() > 0,
                    "the Ground owner supplies its retained corridor: " + result);
            require(plan.report().phases() == 1 && plan.phase(0).orElseThrow().initial().equals(first.initial())
                        && plan.phase(0).orElseThrow().terminal().equals(last.terminal()),
                    "the compacted plan preserves the initial and final physical states");
        }
        var input = new GroundSession.Input(fixture, new Revision(30, 1), new Revision(40, 1),
                                            1 << 20, fixture.limits().sourceStates());
        try (var session = planner.openSessionWithSmoothing(
                 input, IncrementalStrategy.LPA_STAR, new Host(.5), new Host(.5)::validate, settings)) {
            var before = session.report();
            for (int i = 0; i < 128 && before.plan().status() == Status.PLANNING; ++i)
                before = session.advance(64);
            require(before.plan().status() == Status.READY && before.plan().phases() > 1,
                    "the Ground repair session publishes a multi-phase plan: " + before);
            var version = session.smoothingRevision().orElseThrow();
            var result = session.smooth(version.episode(), funnelInput(version.sequence()));
            require(result.status() == Status.READY && result.committed() && result.changed()
                        && session.report().plan().phases() == 1,
                    "the Ground repair session retains its corridor: " + result);
        }
        System.out.println("PASS Ground Funnel DSL and native plan/session compaction");
    }

    private static PlanSmoothing.Input funnelInput(Revision sequence) {
        var output = new Revision(sequence.identity(), sequence.revision() + 1);
        return new PlanSmoothing.Input(
            sequence, new Revision(209, 1), output, List.of(0L), List.of(), true, 1 << 20, 4096);
    }

    private static void singleSmoothing(GroundPlanner planner) {
        var request = request(12, 1024, 4_000_000);
        var limits = new PlanSmoothing.Limits(1, 1024, 8, 4, 1, 0, 1 << 18, 1 << 18);
        var strategies = List.of(PlanSmoothing.Strategy.GRADIENT_DESCENT);
        var missingGradient = new PlanSmoothing.Settings(strategies, limits, Optional.empty());
        try (var unexpected = planner.openWithSmoothing(request, new Host(.5), missingGradient)) {
            throw new AssertionError(
                "Accepted incomplete gradient settings " + unexpected.report());
        } catch (PlanningException error) {
            require(error.report().status() == Status.INVALID,
                "incomplete gradient settings are invalid");
        }
        var gradient = new PlanSmoothing.Gradient(1, .125, .25, 1e-6, 8);
        var settings = new PlanSmoothing.Settings(strategies, limits, Optional.of(gradient));
        long passBytes = NativeContext.smoothingSelectionBytes();
        var shortLimit = new PlanSmoothing.Limits(1, passBytes - 1, 8, 4, 1, 0, 1 << 18, 1 << 18);
        try (var unexpected = planner.openWithSmoothing(
                 request, new Host(.5),
                 new PlanSmoothing.Settings(strategies, shortLimit, Optional.of(gradient)))) {
            throw new AssertionError("Accepted a short smoothing input cap " + unexpected.report());
        } catch (PlanningException error) {
            require(error.report().status() == Status.MEMORY_LIMIT, "smoothing admission cap");
        }
        int[] anchors = {0};
        try (var plan = planner.openWithSmoothing(request, new Host(.5), (body, state, work) -> {
            anchors[0]++;
            return new Validation(Status.READY, 0);
        }, settings)) {
            require(anchors[0] == 2, "smoothing opening validates both anchors");
            finish(plan, Status.READY);
            var sequence = plan.smoothingRevision().orElseThrow();
            var output = new Revision(sequence.identity(), sequence.revision() + 1);
            var input = new PlanSmoothing.Input(
                sequence, new Revision(9, 1), output, List.of(0L), List.of(), true, 1 << 18, 1024);
            var original = plan.phase(0).orElseThrow();
            var result = plan.smooth(input);
            require(result.status() == Status.READY && result.committed() && !result.changed()
                    && result.completedPasses() == 1
                    && plan.phase(0).orElseThrow().equals(original),
                "a single gradient pass preserves a phase with no internal junction");
        }
    }
    private static void checkedOpening(GroundPlanner planner) {
        var host = new Host(.5);
        var request = request(12, 1024, 4_000_000);
        long inputWork = request.mesh().triangles().size() + request.moves().size();
        long firstGrant = request.limits().work() - inputWork - 1;
        try (var unexpected = planner.open(request, host, (body, state, available) -> {
            require(available == firstGrant, "explicit anchor sees the remaining grant");
            require(host.samples == 0, "anchor refusal precedes source sampling");
            try (var nested = planner.open(request, host)) {
                throw new AssertionError("Anchor reentrance was admitted " + nested.report());
            } catch (PlanningException rejected) {
                require(rejected.report().status() == Status.REENTRANT, "guarded anchor callback");
            }
            return new Validation(Status.COLLISION, 0);
        })) {
            throw new AssertionError("Accepted a blocked anchor " + unexpected.report());
        } catch (PlanningException error) {
            require(error.report().status() == Status.COLLISION && host.samples == 0,
                    "explicit anchor refusal preserved");
        }
    }

    static Report finish(NavigationPlan plan, Status expected) {
        var report = plan.report();
        for (int slice = 0; slice < 1024 && report.status() == Status.PLANNING; ++slice) {
            report = plan.advance(8);
        }
        require(report.status() == expected, "expected " + expected + ", got " + report);
        System.out.println(report);
        return report;
    }

    private static void expectFailure(
        GroundPlanner planner, GroundRequest request, Host host, Status expected) {
        try (var unexpected = planner.open(request, host)) {
            throw new AssertionError("Accepted " + unexpected.report());
        } catch (PlanningException error) {
            require(error.report().status() == expected, error.toString());
        }
    }

    static GroundRequest request(double speed, long inputBytes, long work) {
        return request(speed, inputBytes, work, 8);
    }

    static GroundRequest request(
        double speed, long inputBytes, long work, double generationDistance) {
        return request(speed, inputBytes, work, generationDistance, 2);
    }

    static GroundRequest request(double speed, long inputBytes, long work,
        double generationDistance, double maximumDuration) {
        var a = new Vec3(0, 0, -3);
        var b = new Vec3(0, 0, 3);
        var c = new Vec3(8, 0, 3);
        var d = new Vec3(8, 0, -3);
        var mesh = new Mesh(List.of(new Triangle(a, b, c), new Triangle(a, c, d)), ZERO,
            Up.POSITIVE_Y, new Bounds(new Vec3(-1, -1, -4), new Vec3(9, 4, 4)), .25, .125, 1, .125,
            .25, 1e-5, 45, 1.3F, 12, 0, 0, 6);
        var move = new CubicMovement(new Revision(3, 1), speed, 32, 8, maximumDuration,
            generationDistance, 2, 1, 0, 0, MovementMetric.SPATIAL, Contact.CONTINUOUS_SUPPORT,
            EndpointSupport.REQUIRED);
        var settings = new Settings(SearchStrategy.A_STAR, 1, 1, 1e-6, 1e-6, 1e-6, .125);
        var limits = new Limits(work, inputBytes, 1 << 24, 1 << 22, 1 << 20, 1024, 1 << 22, 1024,
            2048, 1 << 22, 1 << 20, 1 << 18, 64, 1 << 20, 1 << 20, 1 << 18, 4);
        return new GroundRequest(new Revision(1, 1), new Revision(2, 1), 42, mesh,
            new Vec3(0, -10, 0), state(1, 0), state(7, 0), List.of(move), settings, limits);
    }

    private static State state(double x, double z) {
        return new State(new Vec3(x, .5, z), ZERO, OptionalLong.of(1), 0);
    }

    private static void require(boolean condition, String reason) {
        if (!condition) {
            throw new AssertionError(reason);
        }
    }

    static final class Host implements GroundHost {
        private final double bodyTop;
        private final long bodyId;
        private final long modelId;
        private int samples;
        private int validations;
        private Status sampleStatus = Status.READY;
        Runnable onValidate = () -> {};

        Host(double bodyTop) {
            this(bodyTop, 42);
        }

        Host(double bodyTop, long bodyId) {
            this(bodyTop, bodyId, 3);
        }

        Host(double bodyTop, long bodyId, long modelId) {
            this.bodyTop = bodyTop;
            this.bodyId = bodyId;
            this.modelId = modelId;
        }

        int samples() {
            return samples;
        }

        int validations() {
            return validations;
        }

        @Override
        public Sample sample(int polygon, Vec3 worldPoint, long availableWork) {
            ++samples;
            return availableWork == 0
                ? new Sample(Status.WORK_LIMIT, null, 0)
                : new Sample(sampleStatus, state(worldPoint.x(), worldPoint.z()), 1);
        }

        @Override
        public Validation validate(
            long body, MovementPhase phase, Bounds bounds, long availableWork) {
            ++validations;
            require(body == bodyId && phase.model().identity() == modelId
                    && phase.contact() == Contact.CONTINUOUS_SUPPORT,
                "body/model round trip");
            require(bounds.minimum().y() >= .49 && bounds.maximum().y() <= .51, "support coverage");
            onValidate.run();
            if (availableWork == 0) {
                return new Validation(Status.WORK_LIMIT, 0);
            }
            boolean blocked = bounds.minimum().x() - .125 <= 4 && bounds.maximum().x() + .125 >= 4
                && bounds.maximum().y() + bodyTop >= 1.25;
            return new Validation(blocked ? Status.COLLISION : Status.READY, 1);
        }
    }
}

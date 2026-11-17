// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.concurrent.atomic.AtomicReference;
import rgn.internal.jni.motion.smoothing.NativeSmoothingRegistry;
import rgn.internal.jni.motion.smoothing.NativeSmoothing;
import rgn.internal.jni.motion.smoothing.SmoothingValues;
import rgn.internal.jni.navigation.context.NativeAgentRequest;
import rgn.internal.jni.navigation.context.NativeContext;
import rgn.internal.jni.navigation.plan.NativePlan;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.internal.jni.navigation.session.NativeSession;
import rgn.internal.runtime.NativeLibrary;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.motion.smoothing.SmoothingPass;
import rgn.motion.smoothing.SmoothingRegistry;
import rgn.support.Revision;
import rgn.support.Status;

/** Native integrated/custom passes, physical publication and the existing session authority. */
public final class JniSmoothingContract {
    private static final long BYTES = 1 << 20, WORK = 1000000, BODY = Long.MIN_VALUE + 42;
    private static final Revision WORLD = new Revision(7, 2);
    private static final String CUSTOM = "host.é\u0000pass";
    private static final String HOST = "rgn.binding-host";
    private static void require(boolean condition, String message) {
        if (!condition)
            throw new AssertionError(message);
    }
    private static void expect(Class<? extends Throwable> type, Runnable action) {
        try {
            action.run();
        } catch (Throwable error) {
            if (type.isInstance(error))
                return;
            throw error;
        }
        throw new AssertionError("Expected " + type.getSimpleName());
    }
    @SuppressWarnings({"unchecked", "rawtypes"})
    private static List<Long> polluted() {
        return (List)List.of("not an index");
    }
    private static NativeSmoothingRegistry registry() {
        var result = NativeSmoothingRegistry.create(
            new SmoothingRegistry.Limits(8, 4096, BYTES, WORK, BYTES), BYTES);
        require(result.report().status() == Status.READY, "registry " + result);
        return result.registry().orElseThrow();
    }
    private static SmoothingRegistry publicRegistry() {
        var result =
            SmoothingRegistry.create(new SmoothingRegistry.Limits(8, 4096, BYTES, WORK, BYTES));
        require(result.report().status() == Status.READY, "public registry " + result);
        var registry = result.registry().orElseThrow();
        var inspected = registry.inspect();
        require(inspected.status() == Status.READY && inspected.work() == result.report().work() &&
                    inspected.strategies() == 0 &&
                    inspected.wireBytes() < result.report().wireBytes(),
                "actual public opening counters and operation wire");
        return registry;
    }
    static final class Fixture implements AutoCloseable {
        final NativeContext context =
            JniMovementSourceContract.context(new JniSessionContract.Host());
        final NativeProfile profile;
        final JniSessionContract.World live = new JniSessionContract.World(),
                                       snapshot = new JniSessionContract.World();
        final NativeAgentRequest request;
        NativeSession session;
        NativePlan plan;
        Fixture(List<String> chain, boolean repair) {
            profile = JniMovementSourceContract.smoothingProfile(chain, repair);
            request = context.agent(BODY, BYTES)
                          .request()
                          .orElseThrow()
                          .usingProfile(profile)
                          .in(live)
                          .from(JniMovementSourceContract.state(0))
                          .goal(JniMovementSourceContract.state(2));
            if (repair)
                request.planning(snapshot);
        }
        NativeSession session() { return session(BYTES); }
        NativeSession session(long bytes) {
            session = request
                          .openSession(new NativeSession.Revisions(new Revision(22, 1),
                                                                   new Revision(900, 1),
                                                                   new Revision(17, 1)),
                                       new NativeSession.Limits(WORK, bytes, BYTES))
                          .session()
                          .orElseThrow();
            JniExecutionContract.ready(session);
            return session;
        }
        NativePlan plan() {
            plan = request.open(new Revision(17, 1), new NativePlan.Limits(WORK, BYTES, BYTES))
                       .plan()
                       .orElseThrow();
            var report = plan.report();
            for (int slice = 0; report.status() == Status.PLANNING && slice < 32; slice++)
                report = plan.advance(1024);
            require(report.status() == Status.READY, "static ready " + report);
            return plan;
        }
        @Override
        public void close() {
            if (session != null)
                session.close();
            if (plan != null)
                plan.close();
            request.close();
            profile.close();
            context.close();
        }
    }
    static PlanSmoothing.Input input(NativePlan.Sequence sequence, boolean reshape, long work,
                                     long bytes, List<Long> fixed) {
        var revision = sequence.revision();
        return new PlanSmoothing.Input(revision, new Revision(44, 1),
                                       new Revision(revision.identity(), revision.revision() + 1),
                                       List.of(0L), fixed, reshape, work, bytes);
    }
    static SmoothingPass.Result keep(SmoothingPass pass) {
        for (int i = 0; i < 16 && pass.inspect().position() < pass.inspect().phases(); i++)
            require(pass.keep() == Status.READY, "keep");
        return new SmoothingPass.Result(Status.READY, 1);
    }
    private static NativeSmoothing.Report local(Fixture fixture, PlanSmoothing.Input input,
                                                SmoothingPass.Strategy host) {
        return fixture.session != null
            ? host == null ? fixture.session.smooth(input) : fixture.session.smooth(input, host)
        : host == null ? fixture.plan.smooth(input)
                       : fixture.plan.smooth(input, host);
    }
    private static NativePlan.Sequence prepare(Fixture fixture, boolean repair) {
        return repair ? fixture.session().sequence().orElseThrow()
                      : fixture.plan().sequence().orElseThrow();
    }
    private static void publicReport(NativeSmoothing.Report nativeReport) {
        var report = SmoothingValues.report(nativeReport);
        require(report.status() == nativeReport.status() &&
                    report.committed() == nativeReport.committed() &&
                    report.changed() == nativeReport.changed() &&
                    report.work() == nativeReport.work() &&
                    report.attempts() == nativeReport.statistics().attempts() &&
                    report.completedPasses() == nativeReport.statistics().completedPasses() &&
                    report.peakScratchBytes() == nativeReport.statistics().peakScratchBytes() &&
                    report.outputBytes() == nativeReport.statistics().sequence().retainedBytes(),
                "public report preserves every real native counter");
    }
    private static void composition() {
        for (boolean repair : List.of(false, true)) {
            for (boolean host : List.of(false, true)) {
                try (var fixture = new Fixture(host ? List.of(HOST, "rgn.greedy-shortcut")
                                                    : List.of("rgn.greedy-shortcut"),
                                               repair)) {
                    var sequence = prepare(fixture, repair);
                    int[] calls = {0};
                    var result = local(fixture, input(sequence, false, WORK, BYTES, List.of()),
                                       host ? (pass, work) -> {
                                           calls[0]++;
                                           return keep(pass);
                                       } : null);
                    require(result.status() == Status.READY && result.committed() &&
                                result.statistics().completedPasses() == (host ? 2 : 1) &&
                                calls[0] == (host ? 1 : 0),
                            "default/HOST use the same physical compiler: " + result);
                    publicReport(result);
                }
            }
        }
        for (boolean repair : List.of(false, true)) {
            try (var registry = publicRegistry();
                 var fixture = new Fixture(List.of(CUSTOM, "rgn.greedy-shortcut"), repair)) {
                int[] calls = {0};
                require(
                    registry.add(CUSTOM, (pass, available) -> {
                                calls[0]++;
                                var info = pass.inspect();
                                require(info.phases() == 2 && info.availableWork() > 0 &&
                                            available > 0,
                                        "real pass");
                                var config = pass.configuration(
                                    new SmoothingPass.InspectionLimits(8, 4096, BYTES));
                                require(config.status() == Status.READY &&
                                            config.value().orElseThrow().strategies().equals(
                                                List.of(CUSTOM, "rgn.greedy-shortcut")),
                                        "ordered exact UTF8 keys");
                                require(
                                    pass.phase(0).value().orElseThrow().phase().initial().equals(
                                        JniMovementSourceContract.state(0)),
                                    "real phase");
                                return keep(pass);
                            }).status() == Status.READY, "register");
                var session = repair ? fixture.session() : null;
                var plan = repair ? null : fixture.plan();
                fixture.request.close();
                fixture.profile.close();
                fixture.context.close();
                var sequence =
                    repair ? session.sequence().orElseThrow() : plan.sequence().orElseThrow();
                var result =
                    repair
                        ? session.smooth(registry, input(sequence, false, WORK, BYTES, List.of()))
                        : plan.smooth(registry, input(sequence, false, WORK, BYTES, List.of()));
                require(result.status() == Status.READY && result.committed() &&
                            result.failure().isEmpty() && calls[0] == 1 &&
                            result.statistics().completedPasses() == 2 && result.work() > 0 &&
                            result.statistics().work() > 0,
                        "chain " + result);
                var output =
                    repair ? session.sequence().orElseThrow() : plan.sequence().orElseThrow();
                require(output.revision().equals(result.output()) &&
                            output.cost() <= sequence.cost() && output.phases() == 1,
                        "physical shortcut");
            }
        }
    }
    private static void contracts() {
        for (boolean repair : List.of(false, true)) {
            try (var fixture = new Fixture(List.of(HOST), repair)) {
                var sequence = prepare(fixture, repair);
                var refused = local(fixture, input(sequence, false, WORK, BYTES, List.of()), null);
                require(refused.status() == Status.UNSUPPORTED && !refused.committed(),
                        "HOST is never manufactured by the integrated path: " + refused);
                publicReport(refused);
                var stale =
                    new PlanSmoothing.Input(new Revision(sequence.revision().identity(),
                                                         sequence.revision().revision() + 1),
                                            new Revision(44, 1), new Revision(99, 2), List.of(0L),
                                            List.of(), false, WORK, BYTES);
                int[] calls = {0};
                var result = local(fixture, stale, (pass, work) -> {
                    calls[0]++;
                    return keep(pass);
                });
                require(!result.committed() && result.status() == Status.STALE && calls[0] == 0,
                        "HOST cannot bypass stale permissions: " + result);
                publicReport(result);
            }
        }
        SmoothingRegistry foreign = new SmoothingRegistry() {
            @Override
            public Report add(String key, SmoothingPass.Strategy strategy) {
                throw new AssertionError("A foreign callback owner must not be invoked");
            }
            @Override
            public Report inspect() {
                throw new AssertionError("A foreign registry must not be inspected");
            }
            @Override
            public void close() {
                throw new AssertionError("A foreign registry must not be consumed");
            }
        };
        try (var fixture = new Fixture(List.of("rgn.greedy-shortcut"), false)) {
            var plan = fixture.plan();
            var before = plan.sequence().orElseThrow();
            expect(IllegalArgumentException.class,
                   () -> plan.smooth(foreign, input(before, false, WORK, BYTES, List.of())));
            require(plan.sequence().orElseThrow().equals(before),
                    "foreign registry rejected before publication");
        }
        try (var registry = publicRegistry();
             var fixture = new Fixture(List.of("rgn.greedy-shortcut"), true)) {
            var session = fixture.session();
            var original = session.sequence().orElseThrow();
            var output =
                new Revision(original.revision().identity(), original.revision().revision() + 1);
            var wrongType =
                new PlanSmoothing.Input(original.revision(), new Revision(44, 1), output,
                                        polluted(), List.of(), false, WORK, BYTES);
            expect(ClassCastException.class, () -> session.smooth(registry, wrongType));
            require(session.sequence().orElseThrow().equals(original),
                    "erased index checked before unboxing/publication");
            var stale = new PlanSmoothing.Input(
                new Revision(original.revision().identity(), original.revision().revision() + 1),
                new Revision(44, 1), new Revision(99, 2), List.of(0L), List.of(), false, WORK,
                BYTES);
            var refused = session.smooth(registry, stale);
            require(!refused.committed() && refused.status() == Status.STALE &&
                        session.sequence().orElseThrow().equals(original),
                    "stale permissions binding " + refused);
            var fixed = session.smooth(registry, input(original, false, WORK, BYTES, List.of(1L)));
            require(fixed.status() == Status.READY && fixed.committed() && !fixed.changed() &&
                        session.sequence().orElseThrow().phases() == 2,
                    "protected junction");
            var duplicate = registry.add("rgn.greedy-shortcut", (pass, work) -> keep(pass));
            require(duplicate.status() == Status.INVALID && duplicate.strategies() == 0,
                    "no builtin replacement");
        }
        try (var registry = publicRegistry(); var fixture = new Fixture(List.of(CUSTOM), true)) {
            require(registry.add(CUSTOM, (pass, work) -> {
                                pass.shortcut(99);
                                return new SmoothingPass.Result(Status.READY, 0);
                            }).status() == Status.READY, "custom");
            var session = fixture.session();
            var before = session.sequence().orElseThrow();
            var refused = session.smooth(registry, input(before, false, WORK, BYTES, List.of()));
            require(!refused.committed() && refused.status() == Status.INVALID &&
                        session.sequence().orElseThrow().equals(before),
                    "ignored invalid trial remains refused " + refused);
        }
    }
    private static void ownership() {
        for (boolean repair : List.of(false, true)) {
            try (var fixture = new Fixture(List.of(HOST), repair)) {
                var sequence = prepare(fixture, repair);
                var captured = new AtomicReference<SmoothingPass>();
                var cause = new IllegalArgumentException("direct HOST smoothing cause");
                var result =
                    local(fixture, input(sequence, false, WORK, BYTES, List.of()), (pass, work) -> {
                        captured.set(pass);
                        expect(IllegalStateException.class,
                               repair ? fixture.session::close : fixture.plan::close);
                        throw cause;
                    });
                require(!result.committed() && result.failure().orElseThrow() == cause,
                        "direct HOST retains the actual cause");
                expect(IllegalStateException.class, () -> captured.get().inspect());
                try {
                    SmoothingValues.report(result);
                    throw new AssertionError("Public report discarded the callback cause");
                } catch (IllegalStateException error) {
                    require(error.getCause() == cause, "same public HOST cause");
                }
            }
        }
        var retained = new AtomicReference<SmoothingPass>();
        var first = new IllegalArgumentException("original smoothing cause");
        try (var registry = publicRegistry(); var fixture = new Fixture(List.of(CUSTOM), true)) {
            int[] calls = {0};
            registry.add(CUSTOM, (pass, work) -> {
                retained.set(pass);
                try {
                    registry.close();
                    throw new AssertionError("Reentrant close accepted");
                } catch (SmoothingRegistry.RegistryException refused) {
                    require(refused.status() == Status.REENTRANT, "public reentrant status");
                }
                expect(SmoothingRegistry.RegistryException.class, registry::inspect);
                if (calls[0]++ == 0)
                    throw first;
                return keep(pass);
            });
            var session = fixture.session();
            var initial = session.sequence().orElseThrow();
            var failed = session.smooth(registry, input(initial, false, WORK, BYTES, List.of()));
            require(!failed.committed() && failed.failure().orElseThrow() == first,
                    "same throwable");
            require(retained.get().inspect().status() == Status.STALE, "expired public pass");
            require(session.sequence().orElseThrow().equals(initial),
                    "a failed public pass leaves a current sequence available for retry");
            var retry = session.smooth(registry, input(initial, false, WORK, BYTES, List.of()));
            require(retry.committed() && retry.failure().isEmpty() &&
                        failed.failure().orElseThrow() == first,
                    "explicit retry succeeds without altering the first captured cause: " + retry);
            var error = new AtomicReference<Throwable>();
            var thread = Thread.ofVirtual().start(() -> {
                try {
                    registry.inspect();
                } catch (Throwable failure) {
                    error.set(failure);
                }
            });
            try {
                thread.join();
            } catch (InterruptedException interrupted) {
                throw new AssertionError(interrupted);
            }
            require(error.get() instanceof SmoothingRegistry.RegistryException refused &&
                        refused.status() == Status.WRONG_THREAD,
                    "public Thread confinement");
        }
        var closed = publicRegistry();
        closed.close();
        closed.close();
        expect(IllegalStateException.class, closed::inspect);
        expect(IllegalStateException.class, () -> closed.add(CUSTOM, (pass, work) -> keep(pass)));
    }
    private static void resources() {
        for (boolean repair : List.of(false, true)) {
            long exactWork, exactBytes;
            try (var fixture = new Fixture(List.of(HOST, "rgn.greedy-shortcut"), repair)) {
                var sequence = prepare(fixture, repair);
                var result = local(fixture, input(sequence, false, WORK, BYTES, List.of()),
                                   (pass, work) -> keep(pass));
                require(result.committed(), "direct HOST baseline");
                exactWork = result.work();
                exactBytes = result.conversionPeakBytes();
                require(exactWork > 0 && exactBytes > 0, "real HOST work/permission payload");
            }
            for (int deficit : List.of(0, 1)) {
                try (var fixture = new Fixture(List.of(HOST, "rgn.greedy-shortcut"), repair)) {
                    var sequence = prepare(fixture, repair);
                    var result = local(
                        fixture, input(sequence, false, exactWork - deficit, exactBytes, List.of()),
                        (pass, work) -> keep(pass));
                    require(deficit == 0
                                ? result.committed() && result.work() == exactWork
                                : !result.committed() && result.status() == Status.WORK_LIMIT,
                            "HOST exact/one short work: " + result);
                    publicReport(result);
                }
            }
            try (var fixture = new Fixture(List.of(HOST), repair)) {
                var sequence = prepare(fixture, repair);
                int[] calls = {0};
                var result = local(fixture, input(sequence, false, WORK, exactBytes - 1, List.of()),
                                   (pass, work) -> {
                                       calls[0]++;
                                       return keep(pass);
                                   });
                require(!result.committed() && result.status() == Status.MEMORY_LIMIT &&
                            calls[0] == 0,
                        "HOST permission cap checked before callback");
                publicReport(result);
            }
        }
        long peak;
        try (var probe = new Fixture(List.of("rgn.greedy-shortcut"), true)) {
            peak = probe.session().report().peakBytes();
        }
        try (var registry = registry();
             var fixture = new Fixture(List.of("rgn.greedy-shortcut"), true)) {
            var session = fixture.session(peak);
            var before = session.sequence().orElseThrow();
            long planningWork = session.report().work();
            var limited = session.smooth(registry, input(before, false, WORK, BYTES, List.of()));
            require(
                limited.status() == Status.MEMORY_LIMIT && !limited.committed() &&
                    limited.failure().isEmpty() &&
                    session.sequence().orElseThrow().equals(before) &&
                    session.report().work() == planningWork,
                "aggregate owner quota is memory refusal, not heap failure or renewed planning grant: " +
                    limited);
        }
        var cap = NativeSmoothingRegistry.create(
            new SmoothingRegistry.Limits(1, 1, BYTES, WORK, BYTES), 0);
        require(cap.report().status() == Status.MEMORY_LIMIT && cap.registry().isEmpty(),
                "handle cap");
        long control = NativeSmoothingRegistry.controlBytes();
        require(control == cap.report().handleBytes() && control > 0,
                "structural size without creating an owner or consuming a grant");
        var shortControl = NativeSmoothingRegistry.create(
            new SmoothingRegistry.Limits(0, 0, 0, 1, 0), control - 1);
        require(shortControl.report().status() == Status.MEMORY_LIMIT &&
                    shortControl.report().work() == 0 && shortControl.registry().isEmpty(),
                "one byte short fixed control");
        var noWork = SmoothingRegistry.create(new SmoothingRegistry.Limits(0, 0, 0, 0, BYTES));
        require(noWork.report().status() == Status.WORK_LIMIT && noWork.registry().isEmpty(),
                "public creation does not grow the setup grant");
        try (var exact =
                 SmoothingRegistry
                     .create(new SmoothingRegistry.Limits(0, 0, 0, 1, noWork.report().wireBytes()))
                     .registry()
                     .orElseThrow()) {
            require(exact.inspect().work() == 1 && exact.inspect().wireBytes() > 0,
                    "one setup credit with a fixed inspection prefix");
            require(exact.add(CUSTOM, (pass, work) -> keep(pass)).status() == Status.MEMORY_LIMIT &&
                        exact.inspect().work() == 1,
                    "zero entry cap cannot be bypassed by the public view");
        }
        try (var exact = publicRegistry()) {
            var result = exact.add(CUSTOM, (pass, work) -> keep(pass));
            var inspected = exact.inspect();
            require(result.status() == Status.READY && result.strategies() == 1 &&
                        result.keyBytes() == inspected.keyBytes() &&
                        result.logicalBytes() == inspected.logicalBytes() &&
                        result.work() == inspected.work() && result.wireBytes() > 0,
                    "public reports use the real native counters");
        }
        try (var fixture = new Fixture(List.of(HOST), true)) {
            SmoothingPass.Strategy ignoredInspection = (pass, work) -> {
                require(pass.configuration(new SmoothingPass.InspectionLimits(0, 0, 0)).status() ==
                            Status.MEMORY_LIMIT,
                        "direct session inspection exceeds its cap");
                return null;
            };
            var session = fixture.session();
            var sequence = session.sequence().orElseThrow();
            var work =
                session.smooth(input(sequence, false, 0, BYTES, List.of()), ignoredInspection);
            require(!work.committed() && work.status() == Status.WORK_LIMIT, "work " + work);
            var memory = session.smooth(input(sequence, false, WORK, Long.BYTES, List.of()),
                                        ignoredInspection);
            require(!memory.committed() && memory.status() == Status.MEMORY_LIMIT,
                    "conversion memory " + memory);
            var ignored =
                session.smooth(input(sequence, false, WORK, BYTES, List.of()), ignoredInspection);
            require(!ignored.committed() && ignored.status() == Status.MEMORY_LIMIT &&
                        ignored.failure().isEmpty() &&
                        session.sequence().orElseThrow().equals(sequence),
                    "ignored snapshot refusal latched " + ignored);
        }
        try (var registry =
                 NativeSmoothingRegistry
                     .create(new SmoothingRegistry.Limits(1, 4, BYTES, WORK, BYTES), BYTES)
                     .registry()
                     .orElseThrow()) {
            require(registry.add("12345", (pass, work) -> keep(pass)).status() ==
                        Status.MEMORY_LIMIT,
                    "key cap");
            require(registry.add("abcd", (pass, work) -> keep(pass)).status() == Status.READY &&
                        registry.add("x", (pass, work) -> keep(pass)).status() ==
                            Status.MEMORY_LIMIT,
                    "setup capacity");
        }
    }
    private static void consumers() {
        for (boolean repair : List.of(false, true)) {
            try (var fixture = new Fixture(List.of(HOST, "rgn.greedy-shortcut"), repair)) {
                var sequence = prepare(fixture, repair);
                var result = local(fixture, input(sequence, true, WORK, BYTES, List.of()),
                                   (pass, work) -> keep(pass));
                require(result.committed() &&
                            SmoothingValues.report(result).status() == Status.READY,
                        "HOST physical result");
                var driver = new ExecutionDriver(BODY, WORLD, JniMovementSourceContract.state(0));
                if (repair) {
                    JniExecutionContract.admit(fixture.session);
                    JniExecutionContract.finish(fixture.session, driver);
                } else {
                    require(fixture.plan.admit(new Revision(71, 1)).committed(), "static admit");
                    JniExecutionContract.finish(fixture.plan, driver);
                }
                require(driver.current.state().position().x() == 2,
                        "actual arrival after direct HOST smoothing");
            }
        }
        for (var algorithm : List.of("rgn.greedy-shortcut", "rgn.catmull-rom",
                                     "rgn.gradient-descent", "rgn.natural-cubic")) {
            try (var registry = publicRegistry();
                 var fixture = new Fixture(List.of(algorithm), true)) {
                var session = fixture.session();
                var sequence = session.sequence().orElseThrow();
                var smoothed =
                    session.smooth(registry, input(sequence, true, WORK, BYTES, List.of()));
                require(smoothed.status() == Status.READY && smoothed.committed(),
                        "builtin " + algorithm + smoothed);
                JniExecutionContract.admit(session);
                var driver = new ExecutionDriver(BODY, WORLD, JniMovementSourceContract.state(0));
                JniExecutionContract.finish(session, driver);
                require(driver.current.state().position().x() == 2, "actual arrival");
            }
        }
        try (var registry = registry(); var fixture = new Fixture(List.of(CUSTOM), true)) {
            registry.add(CUSTOM, (pass, work) -> {
                var trial = pass.reshape(
                    List.of(new SmoothingPass.Knot(
                        pass.phase(0).value().orElseThrow().phase().terminal().position(),
                        pass.phase(0).value().orElseThrow().phase().terminal().velocity(), 1)),
                    new SmoothingPass.CurveConstraints(1e-6, true));
                require(trial.status() == Status.READY, "real curve trial " + trial);
                return keep(pass);
            });
            var session = fixture.session();
            var sequence = session.sequence().orElseThrow();
            var result = session.smooth(registry, input(sequence, true, WORK, BYTES, List.of()));
            require(result.committed(), "custom reshape " + result);
        }
    }
    public static void main(String[] args) throws Exception {
        NativeLibrary.load(Path.of(args[0]));
        switch (args[1]) {
        case "composition" -> composition();
        case "contracts" -> contracts();
        case "ownership" -> ownership();
        case "resources" -> resources();
        case "consumers" -> consumers();
        default -> throw new IllegalArgumentException(args[1]);
        }
        System.out.println("JNI smoothing " + args[1] + " passed");
    }
}

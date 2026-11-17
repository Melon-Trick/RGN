// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;
import java.util.concurrent.atomic.AtomicReference;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.motion.smoothing.SmoothingPass;
import rgn.motion.smoothing.SmoothingRegistry;
import rgn.motion.smoothing.SmoothingRegistry.RegistryException;
import rgn.navigation.NavigationPlan;
import rgn.navigation.context.AgentPlanRequest;
import rgn.navigation.ground.GroundPlanner;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.search.IncrementalStrategy;
import rgn.navigation.session.NavigationSession;
import rgn.support.Revision;
import rgn.support.Status;

/** Public bindings drive native passes; all path/curve/physical calculations stay native. */
public final class SmoothingRegistryContract {
    private static final long WORK = 10000000;
    private static final String FIRST = "host.first", LAST = "host.last";
    private static final List<String> KEYS = List.of(FIRST, "rgn.greedy-shortcut", LAST, FIRST);
    private static final PlanSmoothing.Parameters PARAMETERS = new PlanSmoothing.Parameters(
        new PlanSmoothing.Limits(4, 8192, 64, 128, 8, 8, 1 << 20, 1 << 20),
        Optional.of(new PlanSmoothing.Gradient(1, .1, 2, .01, 4)),
        Optional.of(new PlanSmoothing.Natural(4, 1e-6)));
    private static final SmoothingPass.InspectionLimits INSPECTION =
        new SmoothingPass.InspectionLimits(4, 512, 8192);
    private static final AgentPlanRequest.SessionRevisions REVISIONS =
        new AgentPlanRequest.SessionRevisions(new Revision(23, 1), new Revision(24, 1),
                                              new Revision(22, 1));
    private SmoothingRegistryContract() {}
    private static void require(boolean value, String why) {
        if (!value)
            throw new AssertionError(why);
    }
    private static void rejected(Status expected, Runnable operation) {
        try {
            operation.run();
            throw new AssertionError("Missing refusal " + expected);
        } catch (RegistryException refused) {
            require(refused.status() == expected, "registry status " + refused.status());
        }
    }
    private static final class Callback implements SmoothingPass.Strategy {
        final String name;
        final List<String> order;
        SmoothingPass retained;
        PlanSmoothing.Configuration saved;
        long keyBytes, wireBytes, availableWork;
        Runnable inside;
        boolean overspend, inspectCaps, omitRefusedResult;
        Callback(String name, List<String> order) {
            this.name = name;
            this.order = order;
        }
        public SmoothingPass.Result run(SmoothingPass pass, long available) {
            retained = pass;
            availableWork = available;
            order.add(name);
            var configuration = pass.configuration(INSPECTION);
            require(configuration.status() == Status.READY,
                    "bounded settings access " + configuration);
            saved = configuration.value().orElseThrow();
            keyBytes = configuration.keyBytes();
            wireBytes = configuration.wireBytes();
            require(saved.strategies().equals(KEYS) && saved.maximumPasses() == 4 &&
                        saved.maximumAttempts() == 64 && saved.maximumSpan() == 128 &&
                        saved.maximumModels() == 8 && saved.maximumFixedJunctions() == 8 &&
                        saved.scratchBytes() == 1 << 20 && saved.outputBytes() == 1 << 20 &&
                        saved.gradient().equals(PARAMETERS.gradient()) &&
                        saved.natural().equals(PARAMETERS.natural()),
                    "complete native configuration, not transport defaults");
            if (inspectCaps) {
                require(
                    pass.configuration(new SmoothingPass.InspectionLimits(4, keyBytes, wireBytes))
                            .status() == Status.READY,
                    "exact configuration copy caps");
                for (var cap :
                     List.of(new SmoothingPass.InspectionLimits(3, keyBytes, wireBytes),
                             new SmoothingPass.InspectionLimits(4, keyBytes - 1, wireBytes),
                             new SmoothingPass.InspectionLimits(4, keyBytes, wireBytes - 1))) {
                    var shortCopy = pass.configuration(cap);
                    require(shortCopy.status() == Status.MEMORY_LIMIT &&
                                shortCopy.value().isEmpty(),
                            "one less copy cap gives no partial settings");
                }
            }
            if (inside != null)
                inside.run();
            while (true) {
                var info = pass.inspect();
                if (info.status() != Status.READY)
                    return omitRefusedResult ? null : new SmoothingPass.Result(info.status(), 0);
                if (info.position() == info.phases())
                    break;
                require(pass.phase(info.position()).status() == Status.READY,
                        "borrowed physical phase");
                var status = pass.keep();
                if (status != Status.READY)
                    return new SmoothingPass.Result(status, 0);
            }
            return new SmoothingPass.Result(Status.READY, overspend ? available + 1 : 1);
        }
    }
    private static SmoothingRegistry registry(Callback first, Callback last) {
        var registry =
            SmoothingRegistry.create(new SmoothingRegistry.Limits(4, 256, 8192, WORK, 8192))
                .registry()
                .orElseThrow();
        require(registry.add(FIRST, first).status() == Status.READY &&
                    registry.add(LAST, last).status() == Status.READY,
                "two real callbacks");
        return registry;
    }
    private static void configure(NavigationProfile.Builder builder) {
        builder.smoothing(PARAMETERS)
            .then(FIRST)
            .then(PlanSmoothing.Strategy.GREEDY_SHORTCUT)
            .then(LAST)
            .then(FIRST);
    }
    private static NavigationProfile profile(IncrementalContextContract.Mode mode) {
        if (mode == IncrementalContextContract.Mode.MIXED)
            return SourceCompositionContract.profile(42, Optional.empty(), null,
                                                     SmoothingRegistryContract::configure, null);
        try (var builder = NavigationContextContract.profileBuilder(
                 mode == IncrementalContextContract.Mode.VOLUME,
                 NavigationContextContract.chainSettings(WORK, 65536, 4, 65536))) {
            builder.repair(new NavigationProfile.RepairSettings(
                new Revision(202, 1), IncrementalStrategy.D_STAR_LITE, 1 << 20, 128));
            configure(builder);
            return builder.resolve(new Revision(201, 1));
        }
    }
    private static AgentPlanRequest request(IncrementalContextContract.Fixture fixture,
                                            boolean repairing) {
        var request = fixture.context.agent(42, new AgentPlanRequest.Limits(4096));
        boolean retained = false;
        try (var profile = profile(fixture.mode)) {
            request.usingProfile(profile)
                .in(fixture.world(fixture.current()))
                .from(fixture.initial())
                .goal(fixture.terminal());
            if (repairing)
                request.planning(fixture.world(fixture.current()));
            retained = true;
            return request;
        } finally {
            if (!retained)
                request.close();
        }
    }
    private static PlanSmoothing.Input input(Revision sequence, long work) {
        return new PlanSmoothing.Input(sequence, new Revision(80, 1),
                                       new Revision(sequence.identity(), sequence.revision() + 1),
                                       List.of(0L), List.of(), true, work, 8192);
    }
    private static void composition() {
        var order = new ArrayList<String>();
        var first = new Callback(FIRST, order);
        var last = new Callback(LAST, order);
        try (var registry = registry(first, last)) {
            for (var mode : IncrementalContextContract.Mode.values()) {
                try (var fixture = new IncrementalContextContract.Fixture(mode, null, null);
                     var request = request(fixture, false);
                     var plan = request.open(new Revision(22, 1), WORK)) {
                    NavigationContextContract.ready(plan);
                    order.clear();
                    var smoothed = plan.smoothWithRegistry(
                        input(plan.smoothingRevision().orElseThrow(), WORK), registry);
                    require(smoothed.status() == Status.READY && smoothed.committed() &&
                                smoothed.completedPasses() == 4,
                            "native composed smoothing " + mode + " " + smoothed);
                    require(order.equals(List.of(FIRST, LAST, FIRST)),
                            "native order and duplicates");
                }
            }
        }
    }
    private static void contracts() {
        var order = new ArrayList<String>();
        var first = new Callback(FIRST, order);
        var last = new Callback(LAST, order);
        try (var registry = registry(first, last);
             var fixture = new IncrementalContextContract.Fixture(
                 IncrementalContextContract.Mode.VOLUME, null, null);
             var request = request(fixture, false);
             var plan = request.open(new Revision(22, 1), WORK)) {
            NavigationContextContract.ready(plan);
            var original = plan.smoothingRevision().orElseThrow();
            require(registry.add(FIRST, last).status() == Status.INVALID &&
                        registry.inspect().strategies() == 2,
                    "duplicate refuses atomically");
            require(registry.add("rgn.greedy-shortcut", first).status() == Status.INVALID,
                    "builtin cannot be replaced");
            var cause = new IllegalArgumentException("pass fault");
            first.inside = () -> { throw cause; };
            try {
                plan.smoothWithRegistry(input(original, WORK), registry);
                throw new AssertionError("Missing callback error");
            } catch (IllegalStateException error) {
                require(error.getCause() == cause, "exact per-plan callback cause");
            }
            require(plan.smoothingRevision().orElseThrow().equals(original),
                    "error cannot publish a revision");
            first.inside = null;
            first.overspend = true;
            var refused = plan.smoothWithRegistry(input(original, WORK), registry);
            require(refused.status() == Status.WORK_LIMIT && !refused.committed(),
                    "overspend gives no fake success");
            first.overspend = false;
            first.omitRefusedResult = true;
            long inspectionWork = 16;
            long limitedWork = WORK - first.availableWork + inspectionWork;
            first.inside = () -> {
                var observed = Status.READY;
                for (long attempt = 0; attempt <= inspectionWork && observed == Status.READY;
                     ++attempt)
                    observed = first.retained.inspect().status();
                require(observed == Status.WORK_LIMIT, "inspection actually exhausts the grant");
            };
            var noResult = plan.smoothWithRegistry(input(original, limitedWork), registry);
            require(noResult.status() == Status.WORK_LIMIT && !noResult.committed() &&
                        plan.smoothingRevision().orElseThrow().equals(original),
                    "scope refusal keeps the same revision: " + noResult);
            first.inside = null;
            var done = plan.smoothWithRegistry(input(original, WORK), registry);
            require(done.status() == Status.READY && done.committed(),
                    "explicit retry, no poisoned callback cause");
            require(plan.smoothWithRegistry(input(original, WORK), registry).status() ==
                        Status.STALE,
                    "old revision cannot publish");
        }
    }
    private static void resources() {
        var order = new ArrayList<String>();
        var callback = new Callback(FIRST, order);
        callback.inspectCaps = true;
        var generous = new SmoothingRegistry.Limits(1, 256, 8192, WORK, 8192);
        long bytes, work;
        var built = SmoothingRegistry.create(generous);
        try (var registry = built.registry().orElseThrow()) {
            var added = registry.add(FIRST, callback);
            bytes = added.logicalBytes();
            work = added.work();
        }
        long createWire = built.report().wireBytes();
        for (int cap = 0; cap < 4; ++cap) {
            long keyBytes = FIRST.getBytes(StandardCharsets.UTF_8).length;
            var exact = new SmoothingRegistry.Limits(1, keyBytes, bytes, work, createWire);
            try (var registry = SmoothingRegistry.create(exact).registry().orElseThrow()) {
                require(registry.add(FIRST, callback).status() == Status.READY, "exact setup caps");
            }
            var shortCap = new SmoothingRegistry.Limits(
                cap == 0 ? 0 : 1, cap == 1 ? keyBytes - 1 : keyBytes, cap == 2 ? bytes - 1 : bytes,
                cap == 3 ? work - 1 : work, createWire);
            try (var registry = SmoothingRegistry.create(shortCap).registry().orElseThrow()) {
                var result = registry.add(FIRST, callback);
                require(result.status() == (cap == 3 ? Status.WORK_LIMIT : Status.MEMORY_LIMIT) &&
                            result.strategies() == 0,
                        "one less native setup cap cannot insert");
            }
        }
        require(SmoothingRegistry
                    .create(new SmoothingRegistry.Limits(1, 256, 8192, WORK, createWire - 1))
                    .registry()
                    .isEmpty(),
                "bounded create wire");
        String longKey = "host.é".repeat(30);
        long keyBytes = longKey.getBytes(StandardCharsets.UTF_8).length;
        long addWire;
        try (var generousRegistry = SmoothingRegistry.create(generous).registry().orElseThrow()) {
            var result = generousRegistry.add(longKey, callback);
            require(result.status() == Status.READY && result.keyBytes() == keyBytes,
                    "UTF-8 key bytes");
            addWire = result.wireBytes();
        }
        try (var registry =
                 SmoothingRegistry
                     .create(new SmoothingRegistry.Limits(1, keyBytes, 8192, WORK, addWire - 1))
                     .registry()
                     .orElseThrow()) {
            require(registry.add(longKey, callback).status() == Status.MEMORY_LIMIT &&
                        registry.inspect().strategies() == 0,
                    "bounded add wire");
        }
        var first = callback;
        var last = new Callback(LAST, order);
        try (var registry = registry(first, last);
             var fixture = new IncrementalContextContract.Fixture(
                 IncrementalContextContract.Mode.GROUND, null, null)) {
            long operationWork;
            try (var request = request(fixture, false);
                 var plan = request.open(new Revision(22, 1), WORK)) {
                NavigationContextContract.ready(plan);
                var result = plan.smoothWithRegistry(
                    input(plan.smoothingRevision().orElseThrow(), WORK), registry);
                require(result.status() == Status.READY && result.committed(),
                        "full inspection caps retain valid pass");
                operationWork = result.work();
            }
            for (boolean exact : new boolean[] {true, false}) {
                try (var request = request(fixture, false);
                     var plan = request.open(new Revision(22, 1), WORK)) {
                    NavigationContextContract.ready(plan);
                    var result =
                        plan.smoothWithRegistry(input(plan.smoothingRevision().orElseThrow(),
                                                      operationWork - (exact ? 0 : 1)),
                                                registry);
                    require(result.status() == (exact ? Status.READY : Status.WORK_LIMIT) &&
                                result.committed() == exact,
                            "exact cumulative operation grant, no implicit growth");
                }
            }
        }
    }
    private static void ownership() throws InterruptedException {
        var order = new ArrayList<String>();
        var first = new Callback(FIRST, order);
        var last = new Callback(LAST, order);
        var registry = registry(first, last);
        try (registry;
             var other =
                 SmoothingRegistry.create(new SmoothingRegistry.Limits(1, 64, 8192, WORK, 8192))
                     .registry()
                     .orElseThrow();
             var fixture = new IncrementalContextContract.Fixture(
                 IncrementalContextContract.Mode.GROUND, null, null);
             var request = request(fixture, false);
             var plan = request.open(new Revision(22, 1), WORK);
             var second = request(fixture, false);
             var otherPlan = second.open(new Revision(22, 2), WORK)) {
            NavigationContextContract.ready(plan);
            NavigationContextContract.ready(otherPlan);
            var otherInput = input(otherPlan.smoothingRevision().orElseThrow(), WORK);
            long inspectionWire = other.inspect().wireBytes();
            first.inside = () -> {
                rejected(Status.REENTRANT, registry::close);
                rejected(Status.REENTRANT, registry::inspect);
                rejected(Status.REENTRANT, () -> registry.add("nested", last));
                rejected(Status.REENTRANT, other::close);
                rejected(Status.REENTRANT,
                         () -> otherPlan.smoothWithRegistry(otherInput, registry));
                var nestedAdd = other.add("nested", last);
                require(nestedAdd.status() == Status.REENTRANT && nestedAdd.work() == 1 &&
                            nestedAdd.wireBytes() > inspectionWire,
                        "global guard preserves other registry counters");
                var nested =
                    SmoothingRegistry.create(new SmoothingRegistry.Limits(1, 64, 8192, WORK, 8192));
                require(
                    nested.registry().isEmpty() && nested.report().status() == Status.REENTRANT &&
                        nested.report().work() == 0 && nested.report().wireBytes() > inspectionWire,
                    "global guard after admission of the fixed creation prefix");
            };
            var wrong = new AtomicReference<Throwable>();
            var thread = new Thread(() -> {
                try {
                    registry.close();
                } catch (Throwable error) {
                    wrong.set(error);
                }
            });
            thread.start();
            thread.join();
            require(wrong.get() instanceof RegistryException error &&
                        error.status() == Status.WRONG_THREAD,
                    "owner-thread registry lifetime");
            require(plan.smoothWithRegistry(input(plan.smoothingRevision().orElseThrow(), WORK),
                                            registry)
                        .committed(),
                    "nested refusals keep owners live");
            require(other.inspect().strategies() == 0 && other.inspect().work() == 1,
                    "pre-entry refusal did not reset native counters");
            require(first.retained.inspect().status() == Status.STALE &&
                        first.retained.configuration(INSPECTION).status() == Status.STALE,
                    "callback-local tokens cannot escape");
            var saved = first.saved;
            registry.close();
            require(saved.strategies().equals(KEYS), "owned values survive registry and pass");
            try {
                saved.strategies().add("bad");
                throw new AssertionError("mutable snapshot");
            } catch (UnsupportedOperationException expected) {
            }
        }
    }
    private static void publication() {
        for (var mode : IncrementalContextContract.Mode.values()) {
            var order = new ArrayList<String>();
            var first = new Callback(FIRST, order);
            var last = new Callback(LAST, order);
            try (var registry = registry(first, last);
                 var fixture = new IncrementalContextContract.Fixture(mode, null, null);
                 var staticRequest = request(fixture, false);
                 var plan = staticRequest.open(new Revision(22, 1), WORK);
                 var repairRequest = request(fixture, true);
                 var session = repairRequest.openSession(REVISIONS, WORK)) {
                NavigationContextContract.ready(plan);
                NavigationContextContract.ready(session);
                require(plan.smoothWithRegistry(input(plan.smoothingRevision().orElseThrow(), WORK),
                                                registry)
                            .committed(),
                        "smooth physical static proposal");
                var version = session.smoothingRevision().orElseThrow();
                require(session.smoothWithRegistry(version.episode() + 1,
                                                   input(version.sequence(), WORK), registry)
                                .status() == Status.STALE,
                        "session episode retained");
                var smoothed = session.smoothWithRegistry(
                    version.episode(), input(version.sequence(), WORK), registry);
                require(smoothed.status() == Status.READY && smoothed.committed(),
                        "smooth physical incremental proposal " + mode);
                registry.close();
                fixture.drive(plan.admit(new Revision(45, 1)));
                require(session.admit(new Revision(45, 2), WORK).committed(),
                        "admit independent native session authority");
                fixture.drive(session.execution());
            }
        }
    }
    public static void main(String[] args) throws Exception {
        if (args.length == 3)
            BindingPackageContract.verifyPackage(new String[] {args[0], args[1]});
        GroundPlanner.load(Path.of(args[0]));
        var category = args[args.length - 1];
        switch (category) {
        case "composition" -> composition();
        case "contracts" -> contracts();
        case "resources" -> resources();
        case "ownership" -> ownership();
        case "publication" -> publication();
        default -> throw new IllegalArgumentException(category);
        }
        System.out.println("PASS smoothing registry Java " + category);
    }
}

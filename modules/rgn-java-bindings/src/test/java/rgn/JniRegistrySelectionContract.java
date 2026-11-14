// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.Optional;
import java.util.concurrent.atomic.AtomicReference;
import rgn.internal.jni.navigation.context.NativeContext;
import rgn.internal.jni.navigation.plan.NativePlan;
import rgn.internal.jni.navigation.search.FactoryValues.Selection;
import rgn.internal.jni.navigation.search.NativeRegistries;
import rgn.internal.jni.navigation.search.BoundRegistry;
import rgn.internal.jni.navigation.search.BoundSearchRegistry;
import rgn.internal.jni.navigation.search.BoundIncrementalRegistry;
import rgn.internal.jni.navigation.session.NativeSession;
import rgn.internal.runtime.NativeLibrary;
import rgn.navigation.search.SearchRegistry;
import rgn.navigation.search.SearchQuery.SearchException;
import rgn.navigation.search.IncrementalAlgorithm;
import rgn.support.Revision;
import rgn.support.Status;

/** Selected actual registry roles, consumed by physical planning and repair. */
public final class JniRegistrySelectionContract {
    private static final long BYTES = 1 << 20, WORK = 1000000, BODY = Long.MIN_VALUE + 42;
    private static final String KEY = "host.selected";
    private static final SearchRegistry.Limits REGISTRY =
        new SearchRegistry.Limits(8, 4096, WORK, BYTES, BYTES, 8);
    private static final SearchRegistry.DelegationLimits CHILDREN =
        new SearchRegistry.DelegationLimits(16, 4, 128);
    private static final NativeContext.Limits CAPTURE =
        new NativeContext.Limits(16, 16, 16, BYTES, BYTES, WORK, BYTES);
    private static final Selection INTEGRATED = new Selection(Optional.empty(), Optional.empty());
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
    private static void expect(Class<? extends Throwable> type, Runnable action) {
        try {
            action.run();
        } catch (Throwable failure) {
            if (type.isInstance(failure))
                return;
            throw failure;
        }
        throw new AssertionError("Expected " + type.getSimpleName());
    }
    private static NativeRegistries root() {
        return NativeRegistries.custom(REGISTRY, CHILDREN, BYTES).registries().orElseThrow();
    }
    private static Selection selection(NativeRegistries search, NativeRegistries repair) {
        return new Selection(Optional.ofNullable(search), Optional.ofNullable(repair));
    }
    private static Status plan(NativeContext context, String strategy) {
        try (var profile = JniMovementSourceContract.profile(strategy)) {
            var built = JniMovementSourceContract.open(context, profile,
                                                       new JniMovementSourceContract.World(),
                                                       new NativePlan.Limits(WORK, BYTES, BYTES));
            if (built.plan().isEmpty())
                return built.report().status();
            try (var value = built.plan().orElseThrow()) {
                return value.advance(1000).status();
            }
        }
    }
    private static void session(NativeContext context, String strategy) {
        try (var profile = JniMovementSourceContract.repairProfile(strategy);
             var request = context.agent(BODY, BYTES).request().orElseThrow()) {
            var live = new JniSessionContract.World();
            var snapshot = new JniSessionContract.World();
            request.usingProfile(profile)
                .in(live)
                .planning(snapshot)
                .from(JniMovementSourceContract.state(0))
                .goal(JniMovementSourceContract.state(2));
            var built = request.openSession(new NativeSession.Revisions(new Revision(22, 1),
                                                                        new Revision(900, 1),
                                                                        new Revision(17, 1)),
                                            new NativeSession.Limits(WORK, BYTES, BYTES));
            require(built.session().isPresent(), "actual session " + built);
            try (var value = built.session().orElseThrow()) {
                require(JniSessionContract.finish(value).status() == Status.READY,
                        "selected native repair and physical validation");
                require(value.sequence().orElseThrow().phases() == 2 && live.calls > 0 &&
                            snapshot.calls > 0,
                        "prepared physical sequence and distinct worlds");
            }
        }
    }
    private static void composition() {
        try (var search = root(); var repair = root()) {
            var staticProxy = new JniSearchFactoriesContract.Proxy("rgn.astar");
            var repairProxy = new JniIncrementalFactoriesContract.Proxy("rgn.dstarlite");
            require(search.add(KEY, staticProxy).status() == Status.READY, "static registration");
            require(repair.addIncremental(KEY, repairProxy,
                                          new IncrementalAlgorithm.Capabilities(true, true))
                            .status() == Status.READY,
                    "repair registration");
            try (var context = JniMovementSourceContract.context(new JniSessionContract.Host(),
                                                                 selection(search, repair))) {
                require(context.registryControlBytes() == 0,
                        "inherited roots are not new controls");
                require(plan(context, KEY) == Status.READY && staticProxy.creates == 1,
                        "selected static root");
                session(context, KEY);
                require(repairProxy.creates == 1, "selected independent repair root");
            }
            // A custom key present only in the wrong role must never be a fallback.
            try (var context = JniMovementSourceContract.context(new JniSessionContract.Host(),
                                                                 selection(repair, search))) {
                require(plan(context, KEY) != Status.READY, "wrong static root must refuse");
                require(staticProxy.creates == 1 && repairProxy.creates == 1,
                        "no lookup in the other selected role");
            }
        }
    }
    private static void ownership() {
        var search = root();
        var repair = root();
        var staticProxy = new JniSearchFactoriesContract.Proxy("rgn.dijkstra");
        var repairProxy = new JniIncrementalFactoriesContract.Proxy("rgn.lpastar");
        search.add(KEY, staticProxy);
        repair.addIncremental(KEY, repairProxy, new IncrementalAlgorithm.Capabilities(true, true));
        try (search; repair; var context = JniMovementSourceContract.context(
                                 new JniSessionContract.Host(), selection(search, repair));
             var alias = context.share(BYTES).context().orElseThrow()) {
            search.close();
            repair.close();
            context.close();
            require(plan(alias, KEY) == Status.READY, "static captured after roots closed");
            session(alias, KEY);
            require(staticProxy.closes == 1 && repairProxy.closes == 1,
                    "each algorithm retired once");
        }
        try (var publicSearch =
                 BoundSearchRegistry.create(REGISTRY, CHILDREN).registry().orElseThrow();
             var publicRepair =
                 BoundIncrementalRegistry.create(REGISTRY, CHILDREN).registry().orElseThrow()) {
            var s = ((BoundRegistry)publicSearch).nativeValue();
            var r = ((BoundRegistry)publicRepair).nativeValue();
            try (var context = JniMovementSourceContract.context(new JniSessionContract.Host(),
                                                                 selection(s, r));
                 var alias = context.share(BYTES).context().orElseThrow()) {
                context.close();
                for (var registry : new BoundRegistry[] {(BoundRegistry)publicSearch,
                                                         (BoundRegistry)publicRepair}) {
                    try {
                        registry.close();
                        throw new AssertionError("captured public root closed");
                    } catch (SearchException failure) {
                        require(failure.status() == Status.AUTHORITY_UNRESOLVED,
                                "public close retains unresolved capture");
                    }
                }
            }
            require(!s.inspect().captured() && !r.inspect().captured(),
                    "last alias releases both captures");
        }
    }
    private static void resources() {
        try (var context =
                 JniMovementSourceContract.context(new JniSessionContract.Host(), INTEGRATED);
             var alias = context.share(BYTES).context().orElseThrow();
             var integrated = NativeRegistries.integrated(BYTES).registries().orElseThrow()) {
            require(context.registryControlBytes() > 0 &&
                        alias.registryControlBytes() == context.registryControlBytes(),
                    "shared retained integrated controls");
            var first = new JniSessionContract.Host();
            var zero = JniMovementSourceContract.capture(
                first, INTEGRATED, new NativeContext.Limits(16, 16, 16, BYTES, BYTES, 0, BYTES));
            require(zero.report().status() == Status.WORK_LIMIT && zero.context().isEmpty() &&
                        first.revisions == 0,
                    "work refusal before any host callback");
            var small = JniMovementSourceContract.capture(
                first, INTEGRATED,
                new NativeContext.Limits(16, 16, 16, BYTES, BYTES, WORK,
                                         alias.share(0).report().handleBytes() - 1));
            require(small.report().status() == Status.MEMORY_LIMIT && small.context().isEmpty(),
                    "actual owner control preflight");
            try (var staticDefault = JniMovementSourceContract.context(
                     new JniSessionContract.Host(), selection(null, integrated));
                 var repairDefault = JniMovementSourceContract.context(
                     new JniSessionContract.Host(), selection(integrated, null))) {
                require(staticDefault.registryControlBytes() > 0 &&
                            repairDefault.registryControlBytes() > 0 &&
                            staticDefault.registryControlBytes() +
                                    repairDefault.registryControlBytes() ==
                                context.registryControlBytes(),
                        "only actually created roles counted");
            }
        }
    }
    @SuppressWarnings({"rawtypes", "unchecked"})
    private static void failures() throws Exception {
        expect(NullPointerException.class, () -> new Selection(null, Optional.empty()));
        // Deliberately erased input: JNI must validate the actual owner type.
        Selection erased = new Selection((Optional)Optional.of("wrong owner"), Optional.empty());
        var host = new JniSessionContract.Host();
        expect(IllegalArgumentException.class,
               () -> JniMovementSourceContract.context(host, erased));
        require(host.revisions == 0, "malformed role refused before callbacks");
        var closed = root();
        closed.close();
        expect(IllegalStateException.class,
               () -> JniMovementSourceContract.context(host, selection(closed, null)));
        try (var search = root()) {
            var failure = new AtomicReference<Throwable>();
            Thread.ofVirtual()
                .start(() -> {
                    try (var context =
                             JniMovementSourceContract.context(host, selection(search, null))) {
                        throw new AssertionError("foreign role accepted");
                    } catch (Throwable value) {
                        failure.set(value);
                    }
                })
                .join();
            require(failure.get() instanceof WrongThreadException, "foreign selected owner");
            var proxy = new JniSearchFactoriesContract.Proxy("rgn.astar");
            proxy.nested = () -> {
                try {
                    JniMovementSourceContract.context(host, selection(search, null)).close();
                } catch (RuntimeException value) {
                    failure.set(value);
                }
            };
            search.add(KEY, proxy);
            failure.set(null);
            try (var context = JniMovementSourceContract.context(host, selection(search, null))) {
                plan(context, KEY);
                require(failure.get() != null, "nested context capture refused");
            }
        }
    }
    private static void consumers() {
        try (var search = root(); var repair = root()) {
            var s = new JniSearchFactoriesContract.Proxy("rgn.dijkstra");
            var r = new JniIncrementalFactoriesContract.Proxy("rgn.dstar");
            search.add(KEY, s);
            repair.addIncremental(KEY, r, new IncrementalAlgorithm.Capabilities(true, true));
            try (var context = JniMovementSourceContract.context(new JniSessionContract.Host(),
                                                                 selection(search, null))) {
                require(plan(context, KEY) == Status.READY, "custom static, builtin repair");
                session(context, "rgn.lpastar");
            }
            try (var context = JniMovementSourceContract.context(new JniSessionContract.Host(),
                                                                 selection(null, repair))) {
                require(plan(context, "rgn.astar") == Status.READY,
                        "builtin static, custom repair");
                session(context, KEY);
            }
            try (var context =
                     JniMovementSourceContract.context(new JniSessionContract.Host(), INTEGRATED)) {
                require(plan(context, "rgn.dijkstra") == Status.READY, "both integrated");
                session(context, "rgn.dstarlite");
            }
        }
    }
    public static void main(String[] args) throws Exception {
        NativeLibrary.load(Path.of(args[0]));
        switch (args[1]) {
        case "composition" -> composition();
        case "ownership" -> ownership();
        case "resources" -> resources();
        case "failures" -> failures();
        case "consumers" -> consumers();
        default -> throw new IllegalArgumentException("Unknown registry selection category");
        }
        System.out.println("JNI registry selection " + args[1] + ": passed");
    }
}

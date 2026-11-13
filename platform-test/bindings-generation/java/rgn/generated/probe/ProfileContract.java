// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.generated.probe;

import java.math.BigInteger;
import java.util.List;
import java.util.concurrent.atomic.AtomicReference;
import rgn.internal.jni.support.NativeOwner;

/** C++ supplies common host fixture input; Java composes the real native routing builder. */
public final class ProfileContract {
    private static final BigInteger BYTES = BigInteger.ONE.shiftLeft(20);
    private static final SearchLimits SEARCH = new SearchLimits(number(1024), number(4096), BYTES);
    private static final SourceRevision PROFILE = new SourceRevision(number(2), number(1));
    private static final SourceRevision EFFECTIVE = new SourceRevision(number(3), number(1));
    private static final SourceRevision REPAIR = new SourceRevision(number(5), number(1));
    private static final NavigationResolutionLimits RESOLVE = new NavigationResolutionLimits(
        number(256), new MovementCatalogueLimits(number(16), number(4096), number(64), BYTES),
        number(32), BYTES);
    private static BigInteger number(long value) { return BigInteger.valueOf(value); }
    private static ProfileSetup setup(long work, long storage, long publication, long keyBytes) {
        return new ProfileSetup(
            new NavigationCaptureLimits(number(4096), number(16), number(32), number(16),
                                        number(64), BYTES),
            new NavigationCompositionLimits(number(keyBytes), number(8), number(65536), number(8)),
            PROFILE, EFFECTIVE, number(work), number(storage), number(publication),
            new NavigationOverridePolicy(true, false, false, false, false, false, true, false,
                                         false, false, false, false));
    }
    private static ProfileAssembly assembly() {
        return new ProfileAssembly(setup(1000000, 8L << 20, 1L << 20, 4096));
    }
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
    private static void expect(Class<? extends Throwable> kind, Runnable action) {
        try {
            action.run();
        } catch (Throwable error) {
            if (kind.isInstance(error))
                return;
            throw error;
        }
        throw new AssertionError("Expected " + kind.getSimpleName());
    }
    private static void generation() {
        require(ProfileBuilder.class.getSuperclass() == NativeOwner.View.class &&
                    ProfileRouting.class.getSuperclass() == NativeOwner.View.class,
                "views reuse the parent's checks");
        require(!AutoCloseable.class.isAssignableFrom(ProfileRouting.class) &&
                    ProfileRouting.class.getConstructors().length == 0,
                "view has no public pointer, destructor or peer");
        require(ProfileSetup.class.isRecord() && SearchLimits.class.isRecord(),
                "native limits are generated values");
        try (var root = assembly()) {
            var builder = root.builder();
            var routing = builder.routing();
            require(routing.domains(NavigationRoutingDomains.volume) == routing &&
                        routing.end() == builder,
                    "native return-self and parent identities");
        }
    }
    private static void composition() {
        var permitted = setup(1000000, 8L << 20, 1L << 20, 4096);
        var denied = new ProfileSetup(
            permitted.capture(), permitted.composition(), PROFILE, EFFECTIVE, permitted.work(),
            permitted.storageBytes(), permitted.maximumPeerBytes(),
            new NavigationOverridePolicy(false, false, false, false, false, false, false, false,
                                         false, false, false, false));
        try (var root = new ProfileAssembly(denied)) {
            try (var result =
                     root.builder()
                         .routing()
                         .repair("rgn.dstar", new NavigationIncrementalResources(BYTES, number(32)),
                                 REPAIR)
                         .end()
                         .build(RESOLVE)) {
                require(result.status() == ConfigurationStatus.forbiddenOverride &&
                            !result.hasProfile(),
                        "native repair permission is never supplied implicitly");
            }
        }
        for (var search : List.of("rgn.astar", "rgn.dijkstra")) {
            for (var repair : List.of("rgn.lpastar", "rgn.dstarlite", "rgn.dstar")) {
                try (var root = assembly()) {
                    var builder = root.builder();
                    var route = builder.routing();
                    require(
                        route.commonRepair("rgn.lpastar",
                                           new NavigationIncrementalResources(BYTES, number(32)),
                                           new SourceRevision(number(6), number(1)))
                                .search(search, SEARCH)
                                .repair(repair,
                                        new NavigationIncrementalResources(BYTES, number(32)),
                                        REPAIR)
                                .end() == builder,
                        "real native routing chain");
                    try (var result = builder.build(RESOLVE)) {
                        require(result.status() == ConfigurationStatus.ready &&
                                    result.hasProfile() && result.hasRepair(),
                                "both native profiles resolved: " + result.status() +
                                    ", setup=" + builder.status() + ", work=" + root.workUsed());
                        require(result.strategy().equals(search) &&
                                    result.repairStrategy().equals(repair),
                                "native registry keys retained without Java resolution");
                        require(result.provenance().effective().equals(EFFECTIVE) &&
                                    result.provenance().profile().orElseThrow().equals(PROFILE),
                                "native lineage retained");
                    }
                    route.domains(NavigationRoutingDomains.volume);
                    require(builder.status() == ConfigurationStatus.invalidSettings,
                            "native seal survives old view reuse");
                }
            }
        }
    }
    private static void ownership() throws Exception {
        var root = assembly();
        var builder = root.builder();
        var view = builder.routing().search("rgn.dijkstra", SEARCH);
        var result = builder.build(RESOLVE);
        var resident = result.residentBytes();
        var copy = result.share(BYTES);
        require(result.residentBytes().equals(resident) && copy.storageOwners().equals(number(3)),
                "sharing adds no PMR table or copied configuration");
        root.close();
        root.close();
        require(copy.storageOwners().equals(number(2)),
                "published snapshots do not retain their builder or grant");
        expect(IllegalStateException.class, builder::status);
        expect(IllegalStateException.class, view::end);
        expect(IllegalStateException.class, () -> view.search("rgn.astar", SEARCH));
        result.close();
        require(copy.storageOwners().equals(BigInteger.ONE) &&
                    copy.strategy().equals("rgn.dijkstra"),
                "last snapshot owns its upstream independently");
        expect(OutOfMemoryError.class, () -> copy.share(BigInteger.ZERO));
        require(copy.storageOwners().equals(BigInteger.ONE),
                "refused peer publication does not retain a root");
        var foreign = new AtomicReference<Throwable>();
        Thread.ofVirtual()
            .start(() -> {
                try {
                    copy.strategy();
                } catch (Throwable error) {
                    foreign.set(error);
                }
            })
            .join();
        require(foreign.get() instanceof WrongThreadException,
                "shared C++ data does not invent Java thread rights");
        copy.close();
        expect(IllegalStateException.class, copy::strategy);
    }
    private static void resources() {
        expect(IllegalStateException.class,
               () -> new ProfileAssembly(setup(0, 8L << 20, 1L << 20, 4096)));
        expect(IllegalStateException.class,
               () -> new ProfileAssembly(setup(1000000, 0, 1L << 20, 4096)));
        try (var root = new ProfileAssembly(setup(1000000, 8L << 20, 0, 4096))) {
            var builder = root.builder();
            builder.routing().search("rgn.astar", SEARCH);
            var work = root.workUsed();
            expect(OutOfMemoryError.class, () -> builder.build(RESOLVE));
            require(
                root.workUsed().compareTo(work) > 0 && root.storageOwners().equals(BigInteger.ONE),
                "failed publication preserves native work and releases unpublished storage owners");
            builder.routing().domains(NavigationRoutingDomains.volume);
            require(builder.status() == ConfigurationStatus.invalidSettings,
                    "publication failure cannot reopen native build");
        }
        try (var root = assembly()) {
            var route = root.builder().routing();
            expect(IllegalArgumentException.class,
                   () -> route.search("rgn.astar", new SearchLimits(number(-1), number(1), BYTES)));
            expect(IllegalStateException.class, () -> route.search("\uD800", SEARCH));
            route.search("rgn.astar", SEARCH);
            require(root.builder().status() == ConfigurationStatus.ready,
                    "rejected conversions do not mutate the native builder");
        }
        try (var root = new ProfileAssembly(setup(1000000, 8L << 20, 1L << 20, 2))) {
            expect(IllegalStateException.class,
                   () -> root.builder().routing().search("rgn.astar", SEARCH));
        }
    }
    private static void consumers() throws Exception {
        for (var strategy : List.of("rgn.astar", "rgn.dijkstra")) {
            ProfileResult result;
            try (var root = assembly()) {
                result = root.builder().routing().search(strategy, SEARCH).end().build(RESOLVE);
            }
            try (result) {
                var report = result.solve(number(1000000), BYTES, number(1024));
                require(report.status() == SearchStatus.found && report.cost() == 2 &&
                            report.pathSize().equals(number(3)),
                        "real native search consumes the profile after its builder is gone");
                require(result.solve(BigInteger.ZERO, BYTES, number(1024)).status() ==
                            SearchStatus.workLimit,
                        "fresh query has its explicit zero grant");
                var paused = result.solve(number(1000000), BYTES, BigInteger.ZERO);
                require(paused.status() == SearchStatus.inProgress &&
                            paused.statistics().work().signum() == 0,
                        "zero expansion slice is distinct from exhausted credits");
            }
        }
        var failure = new AtomicReference<Throwable>();
        Thread.ofVirtual()
            .start(() -> {
                try (var root = assembly()) {
                    Thread.sleep(1);
                    try (var result = root.builder()
                                          .routing()
                                          .search("rgn.astar", SEARCH)
                                          .end()
                                          .build(RESOLVE)) {
                        require(result.hasProfile(), "virtual owner after suspension");
                    }
                } catch (Throwable error) {
                    failure.set(error);
                }
            })
            .join();
        require(failure.get() == null, "virtual profile chain: " + failure.get());
    }
    public static void main(String[] args) throws Exception {
        System.load(args[0]);
        switch (args[1]) {
        case "generation" -> generation();
        case "composition" -> composition();
        case "ownership" -> ownership();
        case "resources" -> resources();
        case "consumers" -> consumers();
        default -> throw new IllegalArgumentException(args[1]);
        }
        System.out.println("Generated native profile " + args[1] + " passed");
    }
}

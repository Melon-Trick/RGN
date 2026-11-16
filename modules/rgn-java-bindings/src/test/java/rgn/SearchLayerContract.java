// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.charset.StandardCharsets;
import java.nio.file.Path;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.configuration.MovementRequest;
import rgn.navigation.configuration.NavigationRequest;
import rgn.navigation.configuration.NavigationSections;
import rgn.navigation.configuration.NavigationSections.Section;
import rgn.navigation.context.AgentPlanRequest;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.profile.ProfileComposition;
import rgn.navigation.search.IncrementalStrategy;
import rgn.navigation.search.SearchRegistry;
import rgn.navigation.search.SearchStrategy;
import rgn.support.Revision;
import rgn.support.Status;

/** Layer data is resolved in C++; factories delegate all path calculations to C++. */
public final class SearchLayerContract {
    private static final long WORK = 10000000;
    private static final NavigationProfile.ConfigurationLimits CONFIG =
        new NavigationProfile.ConfigurationLimits(128, 8, 65536);
    private static final NavigationContext.Limits CONTEXT =
        new NavigationContext.Limits(0, 0, 1, 65536, WORK, 1024, 8192);
    private static final NavigationSections EMPTY = NavigationSections.builder().build();
    private SearchLayerContract() {}
    private static void require(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }
    private static PlanningException refused(Status status, Runnable action) {
        try { action.run(); throw new AssertionError("Expected " + status); }
        catch (PlanningException error) {
            require(error.report().status() == status, "actual refusal " + error.report());
            return error;
        }
    }
    private static NavigationRequest query(int version) {
        return new NavigationRequest(new Revision(210, version), Optional.of(new Revision(211, version)),
                                     Optional.empty(), OptionalLong.empty());
    }
    private static NavigationSections key(String value) {
        return NavigationSections.builder().strategy(value).build();
    }
    private static ProfileComposition.Settings settings(long wire) {
        return NavigationContextContract.chainSettings(WORK, wire, 3, 65536);
    }
    private static NavigationProfile.Builder builder(boolean flying, String common, String profile,
                                                       boolean permission, long wire) {
        var builder = NavigationContextContract.profileBuilder(flying, settings(wire));
        builder.repair(new NavigationProfile.RepairSettings(new Revision(203, 1),
                            IncrementalStrategy.LPA_STAR, 1 << 20, 128));
        if (common != null) builder.common(key(common), CONFIG);
        if (profile != null) builder.configuration(key(profile), CONFIG);
        if (permission) builder.requestPolicy(NavigationSections.Policy.allow(Section.STRATEGY));
        return builder;
    }
    private static NavigationSections.Report inspect(NavigationProfile profile) {
        try (var child = profile.forRequest(query(1), EMPTY, SectionRequestContract.LIMITS)) {
            return child.sectionRequestReport().orElseThrow();
        }
    }
    private static void selected(NavigationSections.Report report, String key,
                                 boolean profile, boolean request) {
        var configuration = report.configuration().orElseThrow();
        var origins = configuration.origins();
        require(configuration.strategy().equals(key) && origins.present().contains(Section.STRATEGY) &&
                    origins.profile().contains(Section.STRATEGY) == profile &&
                    origins.request().contains(Section.STRATEGY) == request, "exact key and native origins");
        var repair = report.repair().orElseThrow();
        require(repair.strategy().equals("rgn.lpastar") &&
                    repair.incremental().orElseThrow().scratchBytes() == (1 << 20) &&
                    repair.incremental().orElseThrow().changedStates() == 128,
                "static choice preserves repair algorithm and its quotas");
    }
    private static void composition() {
        for (String common : new String[] {"host.common", "host.é"}) {
            try (var builder = builder(false, common, null, true, 65536);
                 var root = builder.resolve(new Revision(201, 1))) {
                selected(inspect(root), common, false, false);
            }
            try (var builder = builder(false, common, "host.profile", true, 65536);
                 var root = builder.resolve(new Revision(201, 1));
                 var child = root.forRequest(query(1), key("host.request"), SectionRequestContract.LIMITS)) {
                selected(inspect(root), "host.profile", true, false);
                selected(child.sectionRequestReport().orElseThrow(), "host.request", false, true);
                selected(inspect(root), "host.profile", true, false);
                refused(Status.INVALID, () -> child.forRequest(query(2), EMPTY, SectionRequestContract.LIMITS));
            }
        }
        try (var builder = builder(false, "host.common", null, true, 65536)) {
            builder.routing().search(SearchStrategy.DIJKSTRA, new NavigationRequest.Search(1024, 2048, 1 << 22));
            try (var root = builder.resolve(new Revision(201, 1))) {
                selected(inspect(root), "rgn.dijkstra", true, false);
            }
        }
        // The compatibility record constructor and both setter orders remain usable.
        var legacy = new NavigationSections(Optional.of(SearchStrategy.A_STAR), Optional.empty(),
            Optional.empty(), Optional.empty(), Optional.empty(), Optional.empty(), Optional.empty(),
            Optional.empty(), Optional.empty(), Optional.empty());
        require(legacy.strategyKey().isEmpty(), "old record constructor");
        var selection = NavigationSections.builder().strategy("host.custom").strategy(SearchStrategy.DIJKSTRA).build();
        require(selection.strategyKey().isEmpty() && selection.strategy().orElseThrow() == SearchStrategy.DIJKSTRA,
                "built-in replaces key");
        selection = NavigationSections.builder().strategy(SearchStrategy.A_STAR).strategy("host.custom").build();
        require(selection.strategy().isEmpty() && selection.strategyKey().orElseThrow().equals("host.custom"),
                "key replaces built-in");
        try (var builder = NavigationContextContract.profileBuilder(false, null)) {
            builder.configuration(key("host.legacy"), CONFIG);
            try (var root = builder.resolve(new Revision(200, 1), new Revision(201, 1),
                     new NavigationProfile.SetupLimits(WORK, 262144, 1, 64, 8192, 8192));
                 var child = root.forRequest(new NavigationRequest(new Revision(210, 1), Optional.empty(),
                     Optional.empty(), OptionalLong.empty()), EMPTY, SectionRequestContract.LIMITS)) {
                require(child.sectionRequestReport().orElseThrow().configuration().orElseThrow()
                            .strategy().equals("host.legacy"), "legacy profile configuration key");
            }
        }
    }
    private static void contracts() {
        for (boolean allowed : new boolean[] {false, true}) {
            try (var builder = builder(false, "host.common", null, allowed, 65536);
                 var root = builder.resolve(new Revision(201, 1));
                 var inherited = root.forRequest(query(1), EMPTY, SectionRequestContract.LIMITS)) {
                for (String value :
                     new String[] {"host.request", "", "\uD800", "x".repeat(40000)}) {
                    var sections = key(value);
                    var nested =
                        refused(Status.INVALID,
                                ()
                                    -> inherited.forRequest(query(2), sections,
                                                            SectionRequestContract.LIMITS));
                    noConversion(nested,
                                 "resolved request refuses derivation before key conversion");
                    if (!allowed) {
                        var error = refused(Status.REFUSED,
                                            ()
                                                -> root.forRequest(query(2), sections,
                                                                   SectionRequestContract.LIMITS));
                        noConversion(error, "permission precedes key conversion and publication");
                    } else if (value.equals("host.request")) {
                        try (var child = root.forRequest(query(2), sections,
                                                         SectionRequestContract.LIMITS)) {
                            selected(child.sectionRequestReport().orElseThrow(), value, false,
                                     true);
                        }
                    } else {
                        refused(value.length() > 32768 ? Status.MEMORY_LIMIT : Status.INVALID,
                                ()
                                    -> root.forRequest(query(2), sections,
                                                       SectionRequestContract.LIMITS));
                    }
                }
                var conflicting = NavigationSections.builder().strategy("host.request")
                    .incremental(new NavigationSections.Incremental(IncrementalStrategy.LPA_STAR, 65536, 8)).build();
                refused(Status.REFUSED,
                    () -> root.forRequest(query(2), conflicting, SectionRequestContract.LIMITS));
            }
        }
        try {
            new NavigationSections(Optional.of(SearchStrategy.A_STAR), Optional.empty(), Optional.empty(),
                Optional.empty(), Optional.empty(), Optional.empty(), Optional.empty(), Optional.empty(),
                Optional.empty(), Optional.empty(), Optional.of("host.conflict"));
            throw new AssertionError("ambiguous canonical strategy");
        } catch (IllegalArgumentException expected) {}
        try (var builder = builder(false, "host.common", null, true, 65536)) {
            builder.requestPolicy(NavigationSections.Policy.allow(Section.STRATEGY, Section.INCREMENTAL));
            var both = NavigationSections.builder()
                           .strategy("host.request")
                           .incremental(new NavigationSections.Incremental(
                               IncrementalStrategy.D_STAR_LITE, 65536, 8))
                           .build();
            try (var root = builder.resolve(new Revision(201, 1));
                 var child = root.forRequest(query(1), both, SectionRequestContract.LIMITS)) {
                var report = child.sectionRequestReport().orElseThrow();
                var search = report.configuration().orElseThrow();
                var repair = report.repair().orElseThrow();
                require(search.strategy().equals("host.request") &&
                            search.origins().request().contains(Section.STRATEGY) &&
                            repair.strategy().equals("rgn.dstarlite") &&
                            repair.origins().request().contains(Section.INCREMENTAL) &&
                            repair.incremental().orElseThrow().changedStates() == 8,
                        "authorized static and repair requests resolve independently");
            }
        }
        try (var builder = builder(false, "host.common", "host.profile", true, 65536)) {
            builder.routing().search("host.duplicate", new NavigationRequest.Search(1024, 2048, 1 << 22));
            refused(Status.INVALID, () -> builder.resolve(new Revision(201, 1)));
        }
    }
    private static void noConversion(PlanningException error, String message) {
        var report = error.movementRequestReport().orElseThrow();
        require(error.report().work() == 0 && report.inputPeakBytes() == 0 &&
                    report.configuration().isEmpty() && report.repair().isEmpty(),
                message);
    }
    private static NavigationSections.Limits limits(long work, long keyBytes, long wire, long report) {
        var base = SectionRequestContract.LIMITS;
        var nativeLimits = base.movement().navigation();
        return new NavigationSections.Limits(new MovementRequest.Limits(
            new NavigationRequest.Limits(work, keyBytes, nativeLimits.movements(), nativeLimits.movementKeyBytes(),
                                         nativeLimits.durations(), nativeLimits.followingCandidates()),
            wire, base.movement().inputBytes(), base.movement().movementBytes()), base.followingBytes(),
            base.maximumSmoothingPasses(), report, base.maximumSteeringInspectionWork());
    }
    private static void resources() {
        String value = "host.é-long-key";
        long bytes = value.getBytes(StandardCharsets.UTF_8).length;
        try (var builder = builder(false, "host.common", null, true, 65536);
             var root = builder.resolve(new Revision(201, 1))) {
            long work, wire, report;
            try (var child = root.forRequest(query(1), key(value), SectionRequestContract.LIMITS)) {
                var measured = child.sectionRequestReport().orElseThrow();
                work = measured.movement().work();
                wire = measured.movement().inputPeakBytes();
                report = measured.copiedReportBytes();
                require(wire > 0, "native conversion records the search key footprint");
                selected(measured, value, false, true);
            }
            try (var exact = root.forRequest(query(1), key(value), limits(work, bytes, wire, report))) {
                selected(exact.sectionRequestReport().orElseThrow(), value, false, true);
            }
            refused(Status.WORK_LIMIT, () -> root.forRequest(query(1), key(value), limits(work - 1, bytes, wire, report)));
            var tooLong = refused(Status.MEMORY_LIMIT,
                () -> root.forRequest(query(1), key(value), limits(work, bytes - 1, wire, report)));
            var refusedKey = tooLong.movementRequestReport().orElseThrow();
            require(refusedKey.inputPeakBytes() == wire && refusedKey.work() > 0 &&
                        refusedKey.configuration().isEmpty() && refusedKey.repair().isEmpty(),
                    "per-key cap refuses after conversion without publishing a profile");
            refused(Status.MEMORY_LIMIT, () -> root.forRequest(query(1), key(value), limits(work, bytes, wire - 1, report)));
            refused(Status.MEMORY_LIMIT, () -> root.forRequest(query(1), key(value), limits(work, bytes, wire, report - 1)));
            selected(inspect(root), "host.common", false, false);
        }
        long exactWire;
        try (var builder = builder(false, "host.common", "host.profile", true, 65536);
             var root = builder.resolve(new Revision(201, 1))) {
            exactWire = root.compositionReport().orElseThrow().wireBytes();
        }
        try (var builder = builder(false, "host.common", "host.profile", true, exactWire);
             var root = builder.resolve(new Revision(201, 1))) {
            selected(inspect(root), "host.profile", true, false);
        }
        try (var builder = builder(false, "host.common", "host.profile", true, exactWire - 1)) {
            refused(Status.MEMORY_LIMIT, () -> builder.resolve(new Revision(201, 1)));
        }
        for (String limited : new String[] {"host.ascii-key", value}) {
            long capBytes = limited.getBytes(StandardCharsets.UTF_8).length - 1;
            for (boolean common : new boolean[] {false, true}) {
                try (var builder = builder(false, null, null, true, 65536)) {
                    var cap = new NavigationProfile.ConfigurationLimits(capBytes, 8, 65536);
                    if (common)
                        builder.common(key(limited), cap);
                    else
                        builder.configuration(key(limited), cap);
                    refused(Status.MEMORY_LIMIT, () -> builder.resolve(new Revision(201, 1)));
                }
            }
        }
    }
    private static void ownership() throws InterruptedException {
        NavigationProfile child;
        try (var builder = builder(false, "host.common", "host.profile", true, 65536);
             var root = builder.resolve(new Revision(201, 1))) {
            child = root.forRequest(query(1), key("host.request"), SectionRequestContract.LIMITS);
        }
        var report = child.sectionRequestReport().orElseThrow();
        try (child) {
            selected(report, "host.request", false, true);
            refused(Status.INVALID, () -> child.forRequest(query(2), key("host.next"), SectionRequestContract.LIMITS));
            var error = new AtomicReference<Throwable>();
            var other = new Thread(() -> {
                try { child.forRequest(query(3), key("host.wrong-thread"), SectionRequestContract.LIMITS); }
                catch (Throwable failure) { error.set(failure); }
            });
            other.start(); other.join();
            require(error.get() instanceof PlanningException failure && failure.report().status() == Status.WRONG_THREAD,
                    "profile thread confinement preserved");
        }
        selected(report, "host.request", false, true);
    }
    private static void publication() {
        var common = new DelegatingSearchFixture();
        var profile = new DelegatingSearchFixture();
        var requestFactory = new DelegatingSearchFixture();
        profile.key = "rgn.dijkstra";
        try (var search = SearchRegistry.create(new SearchRegistry.Limits(4, 256, 10000, 8192, 65536, 4),
                 new SearchRegistry.DelegationLimits(1, 1, 128)).registry().orElseThrow()) {
            require(search.add("host.common", common).status() == Status.READY &&
                    search.add("host.profile", profile).status() == Status.READY &&
                    search.add("host.request", requestFactory).status() == Status.READY, "delegated factories");
            for (boolean flying : new boolean[] {false, true}) {
                for (int layer = 0; layer < 3; ++layer) {
                    var host = new NavigationContextContract.Host();
                    var factory = layer == 0 ? common : layer == 1 ? profile : requestFactory;
                    int before = factory.created;
                    try (var context = NavigationContextContract.selectedContext(flying, host, CONTEXT, search);
                         var builder = builder(flying, "host.common", layer > 0 ? "host.profile" : null, true, 65536);
                         var root = builder.resolve(new Revision(201, 1));
                         var selected = root.forRequest(query(1), layer == 2 ? key("host.request") : EMPTY,
                                                        SectionRequestContract.LIMITS);
                         var request = context.agent(42, new AgentPlanRequest.Limits(4096))) {
                        request.usingProfile(selected).in(NavigationContextContract.world(flying, host))
                            .from(NavigationContextContract.initial(flying)).goal(NavigationContextContract.terminal(flying));
                        try (var plan = request.open(new Revision(22, 1), WORK)) {
                            NavigationContextContract.ready(plan);
                            NavigationContextContract.drive(plan.admit(new Revision(45, 1)),
                                new ExecutionDriver(42, new Revision(7, 1), NavigationContextContract.initial(flying)));
                        }
                        require(factory.created == before + 1 && factory.closed == factory.created,
                                "effective layer selects factory, native solver, commands and retirement");
                        host.validation = Status.COLLISION;
                        try (var plan = request.open(new Revision(23, 1), WORK)) {
                            var result = plan.report();
                            for (int i = 0; i < 10000 && result.status() == Status.PLANNING; ++i) result = plan.advance(64);
                            require(result.status() == Status.NO_PATH && result.phases() == 0,
                                    "physical collision yields NoPath without executable phases: " + result);
                        }
                        try (var unknown = root.forRequest(query(2), key("host.unknown"), SectionRequestContract.LIMITS)) {
                            request.usingProfile(unknown);
                            int calls = common.created + profile.created + requestFactory.created;
                            refused(Status.UNSUPPORTED, () -> {
                                try (var plan = request.open(new Revision(24, 1), WORK)) {
                                    var result = plan.report();
                                    for (int i = 0; i < 10000 && result.status() == Status.PLANNING; ++i) result = plan.advance(64);
                                    if (result.status() != Status.READY) throw new PlanningException(result, null);
                                }
                            });
                            require(common.created + profile.created + requestFactory.created == calls,
                                    "unknown layer key has no integrated or factory fallback");
                        }
                    }
                }
            }
            for (int layer = 0; layer < 3; ++layer) {
                int selectedLayer = layer;
                var factory = layer == 0 ? common : layer == 1 ? profile : requestFactory;
                int before = factory.created;
                SourceCompositionContract.selectedRegistryLayerJourneys(search, builder -> {
                    builder.common(key("host.common"), CONFIG);
                    if (selectedLayer > 0) builder.configuration(key("host.profile"), CONFIG);
                    builder.requestPolicy(NavigationSections.Policy.allow(Section.STRATEGY));
                }, layer == 2);
                require(factory.created == before + 2 && factory.created == factory.closed,
                        "two mixed bodies choose the effective layer and retire independently");
            }
            int before = profile.created;
            SourceCompositionContract.selectedRegistryLayerExtensions(search, builder ->
                builder.common(key("host.common"), CONFIG).configuration(key("host.profile"), CONFIG));
            require(profile.created == before + 1 && profile.closed == profile.created,
                    "profile key composes with model and following-program extensions");
            require(search.inspect().liveJavaQueries() == 0, "no retained VM state after plans close");
        }
    }
    public static void main(String[] args) throws Exception {
        if (args.length == 3)
            BindingPackageContract.verifyPackage(new String[] {args[0], args[1]});
        NavigationContext.load(Path.of(args[0]));
        var category = args[args.length - 1];
        switch (category) {
        case "composition" -> composition();
        case "contracts" -> contracts();
        case "resources" -> resources();
        case "ownership" -> ownership();
        case "publication" -> publication();
        default -> throw new AssertionError("Unknown search layer category");
        }
        System.out.println("PASS layered search " + category);
    }
}

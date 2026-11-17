// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.nio.charset.StandardCharsets;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.configuration.MovementRequest;
import rgn.navigation.configuration.NavigationRequest;
import rgn.navigation.configuration.NavigationRequest.Origin;
import rgn.navigation.configuration.NavigationRequest.Search;
import rgn.navigation.configuration.NavigationSections;
import rgn.navigation.configuration.NavigationSections.Section;
import rgn.navigation.context.AgentPlanRequest;
import rgn.navigation.ground.GroundPlanner;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.profile.NavigationProfile.RepairSelection;
import rgn.navigation.profile.ProfileComposition;
import rgn.navigation.search.IncrementalAlgorithm;
import rgn.navigation.search.IncrementalStrategy;
import rgn.support.Revision;
import rgn.support.Status;

/** Native layer resolution and real delegated incremental solvers, not a Java solver. */
public final class RepairLayerContract {
    private static final long WORK = 10000000;
    private static final Revision COMMON = new Revision(220, 1), PROFILE = new Revision(221, 1),
                                  REQUEST = new Revision(222, 1);
    private static final NavigationSections EMPTY = NavigationSections.builder().build();
    private RepairLayerContract() {}
    private static void require(boolean value, String why) {
        if (!value)
            throw new AssertionError(why);
    }
    private static PlanningException refused(Status status, Runnable action) {
        try {
            action.run();
            throw new AssertionError("Missing refusal " + status);
        } catch (PlanningException error) {
            require(error.report().status() == status,
                    "Expected " + status + ", got " + error.report());
            return error;
        }
    }
    private static NavigationRequest query(boolean repair) {
        return new NavigationRequest(new Revision(223, 1),
                                     repair ? Optional.of(REQUEST) : Optional.empty(),
                                     Optional.empty(), OptionalLong.empty());
    }
    private static NavigationSections key(String value) {
        return NavigationSections.builder()
            .repair(new NavigationSections.Repair(value, 1 << 20, 128))
            .build();
    }
    private static NavigationProfile.Builder builder(String common, String profile) {
        var builder = NavigationContextContract.profileBuilder(
            false, NavigationContextContract.chainSettings(WORK, 65536, 3, 65536));
        if (common != null)
            builder.routing().commonRepair(common, 1 << 20, 128, COMMON).end();
        if (profile != null)
            builder.repair(new RepairSelection(profile, 1 << 20, 128, PROFILE));
        return builder.requestPolicy(NavigationSections.Policy.allow(Section.INCREMENTAL));
    }
    private static void choice(NavigationProfile value, Origin origin, Revision revision) {
        var selected = value.repairChoice().orElseThrow();
        require(selected.origin() == origin && selected.revision().equals(revision),
                "native declaration provenance " + selected);
    }
    private static void selected(NavigationProfile value, String key, long changed) {
        var selected = value.sectionRequestReport().orElseThrow().repair().orElseThrow();
        require(selected.strategy().equals(key) &&
                    selected.incremental().orElseThrow().changedStates() == changed,
                "native repair key and resources " + selected.strategy());
    }
    private static void composition() {
        try (var setup = builder("host.common", "host.profile");
             var root = setup.resolve(new Revision(201, 1));
             var inherited = root.forRequest(query(true), EMPTY, SectionRequestContract.LIMITS);
             var child =
                 root.forRequest(query(true), key("host.request"), SectionRequestContract.LIMITS)) {
            choice(root, Origin.PROFILE, PROFILE);
            choice(inherited, Origin.PROFILE, PROFILE);
            selected(inherited, "host.profile", 128);
            choice(child, Origin.REQUEST, REQUEST);
            selected(child, "host.request", 128);
        }
        try (var setup = builder("host.common", null);
             var root = setup.resolve(new Revision(201, 1));
             var inherited = root.forRequest(query(true), EMPTY, SectionRequestContract.LIMITS)) {
            choice(root, Origin.COMMON, COMMON);
            choice(inherited, Origin.COMMON, COMMON);
            selected(inherited, "host.common", 128);
        }
        try (var setup = builder(null, null); var root = setup.resolve(new Revision(201, 1));
             var child = root.forRequest(query(false), EMPTY, SectionRequestContract.LIMITS)) {
            require(root.repairChoice().isEmpty() && child.repairChoice().isEmpty(),
                    "absence remains unknown");
        }
        try (var setup = builder(null, null)) {
            var routing = setup.routing().commonRepair(new NavigationProfile.RepairSettings(
                COMMON, IncrementalStrategy.LPA_STAR, 1 << 20, 128));
            require(routing.repair("host.profile", 1 << 20, 64, PROFILE).end() == setup,
                    "repair layers return the same profile builder");
            try (var root = setup.resolve(new Revision(201, 1));
                 var child = root.forRequest(query(true), EMPTY, SectionRequestContract.LIMITS)) {
                choice(root, Origin.PROFILE, PROFILE);
                selected(child, "host.profile", 64);
            }
        }
        try (var setup = builder("host.common", null)) {
            setup.commonRepair(new RepairSelection("host.overwritten", 1 << 20, 64, PROFILE));
            setup.routing().commonRepair(new NavigationProfile.RepairSettings(
                COMMON, IncrementalStrategy.LPA_STAR, 1 << 20, 96));
            try (var root = setup.resolve(new Revision(201, 1));
                 var child = root.forRequest(query(true), EMPTY, SectionRequestContract.LIMITS)) {
                choice(root, Origin.COMMON, COMMON);
                selected(child, "rgn.lpastar", 96);
            }
        }
        try (var setup = builder("host.common", null)) {
            setup.requestPolicy(
                NavigationSections.Policy.allow(Section.INCREMENTAL, Section.STRATEGY));
            var both = NavigationSections.builder()
                           .strategy("host.static")
                           .repair(new NavigationSections.Repair("host.repair", 0, 0))
                           .build();
            try (var root = setup.resolve(new Revision(201, 1));
                 var child = root.forRequest(query(true), both, SectionRequestContract.LIMITS)) {
                selected(child, "host.repair", 0);
                var report = child.sectionRequestReport().orElseThrow();
                require(
                    report.configuration().orElseThrow().strategy().equals("host.static") &&
                        report.repair().orElseThrow().incremental().orElseThrow().scratchBytes() ==
                            0,
                    "independent static and repair keys, explicit zero resources");
            }
        }
        try (var setup = NavigationContextContract.profileBuilder(false, null)) {
            setup.commonRepair(new RepairSelection("host.common", 1 << 20, 128, COMMON));
            setup.repair(new RepairSelection("host.profile", 1 << 20, 64, PROFILE));
            try (var root = setup.resolve(
                     new Revision(200, 1), new Revision(201, 1),
                     new NavigationProfile.SetupLimits(WORK, 8192, 1, 64, 8192, 8192));
                 var child = root.forRequest(query(true), EMPTY, SectionRequestContract.LIMITS)) {
                choice(root, Origin.PROFILE, PROFILE);
                selected(child, "host.profile", 64);
            }
        }
    }
    private static void contracts() {
        for (boolean allow : new boolean[] {false, true}) {
            try (var setup = builder("host.common", null)) {
                setup.requestPolicy(allow ? NavigationSections.Policy.allow(Section.INCREMENTAL)
                                          : NavigationSections.Policy.allow(Section.STRATEGY));
                try (var root = setup.resolve(new Revision(201, 1))) {
                    for (String bad : new String[] {"", "bad\ud800", "x".repeat(200000)}) {
                        refused(allow
                                    ? (bad.length() > 32768 ? Status.MEMORY_LIMIT : Status.INVALID)
                                    : Status.REFUSED,
                                ()
                                    -> root.forRequest(query(true), key(bad),
                                                       SectionRequestContract.LIMITS));
                    }
                    if (allow) {
                        var missing =
                            refused(Status.UNSUPPORTED,
                                    ()
                                        -> root.forRequest(query(false), key("host.next"),
                                                           SectionRequestContract.LIMITS));
                        require(
                            missing.report().work() == 0 &&
                                missing.movementRequestReport().isEmpty(),
                            "repair selection without a repair episode stops before conversion");
                    }
                }
            }
        }
        try (var setup = builder(null, null); var root = setup.resolve(new Revision(201, 1))) {
            var unexpectedRevision = refused(
                Status.INVALID,
                () -> root.forRequest(query(true), key("host.new"), SectionRequestContract.LIMITS));
            require(unexpectedRevision.report().work() == 0 &&
                        unexpectedRevision.movementRequestReport().orElseThrow().inputPeakBytes() ==
                            0,
                    "a repair revision requires an existing repair configuration");
        }
        try (var setup = builder(null, "host.profile")) {
            setup.commonRepair(
                new RepairSelection("host.common", 1 << 20, 128, new Revision(0, 0)));
            refused(Status.INVALID, () -> setup.resolve(new Revision(201, 1)));
        }
        try (var setup = builder("host.common", "host.profile")) {
            setup.routing().repair("host.duplicate", 1 << 20, 128, PROFILE);
            refused(Status.INVALID, () -> setup.resolve(new Revision(201, 1)));
        }
        try {
            NavigationSections.builder()
                .incremental(
                    new NavigationSections.Incremental(IncrementalStrategy.LPA_STAR, 65536, 8))
                .repair(new NavigationSections.Repair("host.repair", 65536, 8))
                .build();
            throw new AssertionError("two concurrent declarations");
        } catch (IllegalArgumentException expected) {
        }
        // Length-qualified native keys preserve an interior NUL; they are not C strings.
        try (var setup = builder("host.common", null);
             var root = setup.resolve(new Revision(201, 1));
             var child = root.forRequest(query(true), key("host\0request"),
                                         SectionRequestContract.LIMITS)) {
            selected(child, "host\0request", 128);
        }
        try (var setup = builder(null, null)) {
            setup.common(key("host.no-revision"),
                         new NavigationProfile.ConfigurationLimits(128, 8, 65536));
            refused(Status.INVALID, () -> setup.resolve(new Revision(201, 1)));
        }
    }
    private static NavigationSections.Limits limits(long work, long keys, long wire, long report) {
        var base = SectionRequestContract.LIMITS;
        var caps = base.movement().navigation();
        return new NavigationSections.Limits(
            new MovementRequest.Limits(
                new NavigationRequest.Limits(work, keys, caps.movements(), caps.movementKeyBytes(),
                                             caps.durations(), caps.followingCandidates()),
                wire, base.movement().inputBytes(), base.movement().movementBytes()),
            base.followingBytes(), base.maximumSmoothingPasses(), report,
            base.maximumSteeringInspectionWork());
    }
    private static void resources() {
        String value = "host.é-repair";
        long bytes = value.getBytes(StandardCharsets.UTF_8).length;
        try (var setup = builder("host.common", null);
             var root = setup.resolve(new Revision(201, 1))) {
            long work, wire, report;
            try (var child =
                     root.forRequest(query(true), key(value), SectionRequestContract.LIMITS)) {
                var measured = child.sectionRequestReport().orElseThrow();
                work = measured.movement().work();
                wire = measured.movement().inputPeakBytes();
                report = measured.copiedReportBytes();
                require(wire > 0, "native conversion records the repair key footprint");
                choice(child, Origin.REQUEST, REQUEST);
            }
            try (var exact =
                     root.forRequest(query(true), key(value), limits(work, bytes, wire, report))) {
                selected(exact, value, 128);
            }
            refused(Status.WORK_LIMIT,
                    ()
                        -> root.forRequest(query(true), key(value),
                                           limits(work - 1, bytes, wire, report)));
            refused(Status.MEMORY_LIMIT,
                    ()
                        -> root.forRequest(query(true), key(value),
                                           limits(work, bytes - 1, wire, report)));
            refused(Status.MEMORY_LIMIT,
                    ()
                        -> root.forRequest(query(true), key(value),
                                           limits(work, bytes, wire - 1, report)));
            refused(Status.MEMORY_LIMIT,
                    ()
                        -> root.forRequest(query(true), key(value),
                                           limits(work, bytes, wire, report - 1)));
        }
        long actualWire;
        try (var setup = builder("host.common", "host.profile");
             var root = setup.resolve(new Revision(201, 1))) {
            actualWire = root.compositionReport().orElseThrow().wireBytes();
        }
        for (long offset : new long[] {0, -1}) {
            var settings =
                NavigationContextContract.chainSettings(WORK, actualWire + offset, 3, 65536);
            try (var setup = NavigationContextContract.profileBuilder(false, settings)) {
                setup.routing().commonRepair("host.common", 1 << 20, 128, COMMON).end();
                setup.repair(new RepairSelection("host.profile", 1 << 20, 128, PROFILE));
                setup.requestPolicy(NavigationSections.Policy.allow(Section.INCREMENTAL));
                if (offset < 0)
                    refused(Status.MEMORY_LIMIT, () -> setup.resolve(new Revision(201, 1)));
                else
                    try (var root = setup.resolve(new Revision(201, 1))) {
                        choice(root, Origin.PROFILE, PROFILE);
                    }
            }
        }
        // Both retained literal keys count, including the overridden common declaration.
        var base = NavigationContextContract.chainSettings(WORK, 65536, 3, 65536);
        var bounded = new ProfileComposition.Settings(
            base.revisions(), base.setup(), base.capture(),
            new ProfileComposition.StagingLimits(11, base.staging().maximumPasses(),
                                                 base.staging().maximumBytes(),
                                                 base.staging().maximumFollowingWeights()),
            base.maximumStrategyKeyBytes(), base.maximumWireBytes(),
            base.maximumFollowingCandidates(), base.maximumFollowingBytes());
        try (var setup = NavigationContextContract.profileBuilder(false, bounded)) {
            setup.commonRepair(new RepairSelection("host.common", 65536, 8, COMMON));
            refused(Status.MEMORY_LIMIT,
                    () -> setup.routing().repair("host.profile", 65536, 8, PROFILE));
        }
        try (var setup = NavigationContextContract.profileBuilder(false, bounded)) {
            setup.commonRepair(new RepairSelection("host.common", 65536, 8, COMMON));
            setup.routing().commonRepair("host.better", 65536, 8, PROFILE);
            try (var root = setup.resolve(new Revision(201, 1))) {
                choice(root, Origin.COMMON, PROFILE);
                require(root.compositionReport().orElseThrow().staging().keyBytes() == 11,
                        "replacing the parent's declaration fits the same exact key cap");
            }
        }
        try (var setup = NavigationContextContract.profileBuilder(false, bounded)) {
            refused(Status.MEMORY_LIMIT,
                    () -> setup.routing().commonRepair("host.toolong", 65536, 8, COMMON));
        }
    }
    private static void ownership() throws InterruptedException {
        ownedChoice(false);
        ownedChoice(true);
    }
    private static void ownedChoice(boolean requested) throws InterruptedException {
        String longKey = "host."
                         + "p".repeat(95);
        var origin = requested ? Origin.REQUEST : Origin.PROFILE;
        var revision = requested ? REQUEST : PROFILE;
        NavigationProfile child;
        try (var setup = builder("host.common", requested ? null : longKey);
             var root = setup.resolve(new Revision(201, 1))) {
            child = root.forRequest(query(true), requested ? key(longKey) : EMPTY,
                                    SectionRequestContract.LIMITS);
        }
        var saved = child.repairChoice().orElseThrow();
        var snapshot = child.sectionRequestReport().orElseThrow().repair().orElseThrow();
        try (child) {
            choice(child, origin, revision);
            selected(child, longKey, 128);
            refused(Status.INVALID,
                    () -> child.forRequest(query(true), EMPTY, SectionRequestContract.LIMITS));
            var thrown = new AtomicReference<Throwable>();
            var inspection = new AtomicReference<Throwable>();
            var thread = new Thread(() -> {
                try {
                    child.repairChoice();
                } catch (Throwable error) {
                    inspection.set(error);
                }
                try {
                    child.forRequest(query(true), EMPTY, SectionRequestContract.LIMITS);
                } catch (Throwable error) {
                    thrown.set(error);
                }
            });
            thread.start();
            thread.join();
            require(thrown.get() instanceof PlanningException error &&
                        error.report().status() == Status.WRONG_THREAD &&
                        inspection.get() instanceof PlanningException wrongInspector &&
                        wrongInspector.report().status() == Status.WRONG_THREAD,
                    "native owner confinement covers resolution and provenance");
        }
        require(saved.origin() == origin && saved.revision().equals(revision) &&
                    snapshot.strategy().equals(longKey),
                "copied repair provenance and key survive both owners");
    }
    private static void publication() {
        var capabilities = new IncrementalAlgorithm.Capabilities(true, true);
        for (var mode : IncrementalContextContract.Mode.values()) {
            var common = new IncrementalContextContract.Factory("rgn.lpastar");
            var profile = new IncrementalContextContract.Factory("rgn.dstarlite");
            var requestFactory = new IncrementalContextContract.Factory("rgn.dstar");
            var staticFactory = new DelegatingSearchFixture();
            var searchLimits = new Search(4096, 8192, 1 << 24);
            try (var registry = IncrementalContextContract.registry(16, 65536);
                 var search = IncrementalContextContract.staticRegistry(staticFactory)) {
                require(registry.add("host.common", capabilities, common).status() == Status.READY,
                        "register common");
                require(registry.add("host.profile", capabilities, profile).status() ==
                            Status.READY,
                        "register profile");
                require(registry.add("host.request", capabilities, requestFactory).status() ==
                            Status.READY,
                        "register request");
                try (var fixture = new IncrementalContextContract.Fixture(mode, search, registry)) {
                    for (int layer = 0; layer < 3; ++layer) {
                        final int chosen = layer;
                        NavigationProfile root;
                        if (mode == IncrementalContextContract.Mode.MIXED) {
                            root = SourceCompositionContract.profile(
                                42, Optional.empty(), null, setup -> {
                                    setup.routing().search("host.static", searchLimits).end();
                                    setup.commonRepair(
                                        new RepairSelection("host.common", 1 << 24, 1024, COMMON));
                                    if (chosen > 0)
                                        setup.repair(new RepairSelection("host.profile", 1 << 24,
                                                                         1024, PROFILE));
                                    setup.requestPolicy(
                                        NavigationSections.Policy.allow(Section.INCREMENTAL));
                                }, null, false);
                        } else
                            try (var setup = NavigationContextContract.profileBuilder(
                                     mode == IncrementalContextContract.Mode.VOLUME,
                                     NavigationContextContract.chainSettings(WORK, 65536, 3,
                                                                             65536))) {
                                setup.routing().search("host.static", searchLimits).end();
                                setup.commonRepair(
                                    new RepairSelection("host.common", 1 << 20, 128, COMMON));
                                if (layer > 0)
                                    setup.repair(
                                        new RepairSelection("host.profile", 1 << 20, 128, PROFILE));
                                setup.requestPolicy(
                                    NavigationSections.Policy.allow(Section.INCREMENTAL));
                                root = setup.resolve(new Revision(201, 1));
                            }
                        var factory = layer == 0 ? common : layer == 1 ? profile : requestFactory;
                        int before = factory.created;
                        int staticBefore = staticFactory.created;
                        var requestSections = NavigationSections.builder()
                                                  .repair(new NavigationSections.Repair(
                                                      "host.request", 1 << 24, 1024))
                                                  .build();
                        try (root; var selected = root.forRequest(
                                       query(true), layer == 2 ? requestSections : EMPTY,
                                       SectionRequestContract.LIMITS);
                             var request =
                                 fixture.context.agent(42, new AgentPlanRequest.Limits(4096))) {
                            choice(selected,
                                   layer == 0   ? Origin.COMMON
                                   : layer == 1 ? Origin.PROFILE
                                                : Origin.REQUEST,
                                   layer == 0   ? COMMON
                                   : layer == 1 ? PROFILE
                                                : REQUEST);
                            request.usingProfile(selected)
                                .in(fixture.world(fixture.current()))
                                .from(fixture.initial())
                                .goal(fixture.terminal());
                            var planRevision = new Revision(22, 1);
                            try (var plan = request.open(planRevision, WORK)) {
                                NavigationContextContract.ready(plan);
                                fixture.drive(plan.admit(new Revision(45, 1)));
                            }
                            request.planning(fixture.world(fixture.current()));
                            try (var session = request.openSession(
                                     new AgentPlanRequest.SessionRevisions(
                                         new Revision(23, 1), new Revision(24, 1), planRevision),
                                     WORK)) {
                                NavigationContextContract.ready(session);
                                require(session.admit(new Revision(45, 1), WORK).committed(),
                                        "physical admission");
                                fixture.drive(session.execution());
                            }
                            IncrementalContextContract.repairUnderAuthority(fixture, request,
                                                                            factory);
                        }
                        require(factory.created > before && factory.retired == factory.created,
                                "selected factory owns and retires real solves");
                        require(staticFactory.created > staticBefore &&
                                    staticFactory.created == staticFactory.closed,
                                "the same profile drives and retires its separate static search");
                        if (layer == 0)
                            require(profile.created == 0 && requestFactory.created == 0,
                                    "unselected factories unused");
                        if (layer == 1)
                            require(requestFactory.created == 0, "request factory remains unused");
                    }
                }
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
        default -> throw new IllegalArgumentException("Unknown repair-layer category");
        }
        System.out.println("PASS repair layers " + category);
    }
}

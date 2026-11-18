// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import com.sun.management.ThreadMXBean;
import java.lang.management.ManagementFactory;
import java.nio.file.Path;
import java.util.Arrays;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.movement.Contact;
import rgn.movement.EndpointSupport;
import rgn.movement.MovementMetric;
import rgn.movement.MovementDescription;
import rgn.movement.MovementModel;
import rgn.movement.MovementValidator.Validation;
import rgn.movement.State;
import rgn.movement.catalogue.MovementCatalogue;
import rgn.movement.preparation.PreparationSettings;
import rgn.navigation.NavigationPlan;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.configuration.NavigationRequest;
import rgn.navigation.configuration.NavigationSections;
import rgn.navigation.configuration.NavigationSections.Section;
import rgn.navigation.configuration.PartialRoutePolicy;
import rgn.navigation.context.AgentPlanRequest;
import rgn.navigation.context.AgentPlanRequest.World;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.execution.MovementExecution.ExecutionException;
import rgn.navigation.execution.NavigationStop;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.profile.ProfileComposition;
import rgn.navigation.search.SearchStrategy;
import rgn.navigation.volume.VolumeHost;
import rgn.navigation.volume.VolumeRequest;
import rgn.support.Revision;
import rgn.support.Status;

public final class PartialNavigationContract {
    private static final long WORK = 1_000_000, BODY = 42;
    private static final Revision WORLD = new Revision(7, 1), REQUEST = new Revision(22, 1);
    private static final Revision CATALOGUE = new Revision(201, 1), MODEL = new Revision(11, 1);
    private static final Vec3 ZERO = new Vec3(0, 0, 0);
    private static final State START = state(1), TARGET = state(20);
    private static final String MOTION = "space";
    private static final NavigationStop.Limits PROOF = new NavigationStop.Limits(4096, 4096);
    private static final NavigationStop.SetupLimits STOP_SETUP = new NavigationStop.SetupLimits(64, 64);

    private static void require(boolean condition, String detail) {
        if (!condition)
            throw new AssertionError(detail);
    }
    private static void refuses(Status expected, Runnable action) {
        try {
            action.run();
            throw new AssertionError("Expected " + expected);
        } catch (PlanningException failure) {
            require(failure.report().status() == expected, failure.toString());
        }
    }
    private static State state(double x) {
        return new State(new Vec3(x, 2, 2), ZERO, OptionalLong.empty(), 0);
    }
    private static World world(Revision revision) {
        return new World(revision, ZERO, (body, phase, bounds, available) ->
            new Validation(Status.READY, 1));
    }
    private static NavigationContext volume(double extent, long revision) {
        var domain = new VolumeRequest.Domain(ZERO, new Bounds(ZERO, new Vec3(extent, 4, 4)), 3);
        var setup = new NavigationContext.Volume(
            new Revision(8, revision), domain, List.of(new VolumeRequest.Variant(ZERO, 0)),
            new NavigationContext.VolumeSource(1 << 20, 1 << 20, 128),
            new NavigationContext.GeometryLimits(1 << 20, 1 << 20, 1024));
        return NavigationContext.volume(setup, (bounds, available) ->
            new VolumeHost.Classification(Status.READY, VolumeHost.Region.FREE, 1),
            SourceCompositionContract.LIMITS);
    }
    private static MovementCatalogue catalogue() {
        var description = new MovementDescription(40, 100, 32, 2, 1, 0, 0,
            MovementMetric.SPATIAL, Contact.ENDPOINT_SUPPORT, EndpointSupport.FORBIDDEN,
            OptionalDouble.of(100), false, Optional.empty());
        return MovementCatalogue.create(CATALOGUE,
            List.of(new MovementCatalogue.Entry(MOTION,
                new MovementCatalogue.Declared(MODEL, description),
                new MovementCatalogue.Generation(32, List.of(2.0)))),
            new MovementCatalogue.Limits(4, 128, 8, 8192, 8192, WORK, 8192))
            .catalogue().orElseThrow();
    }
    private static NavigationProfile profile(MovementCatalogue catalogue, PartialRoutePolicy policy,
                                             boolean permitsRequests) {
        var limits = new NavigationProfile.SetupLimits(WORK, 8192, 3, 64, 8192, 8192);
        var settings = new ProfileComposition.Settings(
            new ProfileComposition.Revisions(new Revision(199, 1), new Revision(200, 1),
                                             new Revision(203, 1)),
            limits, new ProfileComposition.CaptureLimits(256, 8, 8, 16, 16, 8192),
            new ProfileComposition.StagingLimits(256, 8, 8192, 8), 128, 8192, 8, 65536);
        try (var selection = catalogue.select(new MovementCatalogue.SelectionLimits(4, 128, 8, 8192),
                                               MOTION);
             var builder = NavigationProfile.profile(settings)) {
            builder.movements(selection)
                .routing(SearchStrategy.A_STAR)
                .execution(new PreparationSettings(1e-6, 1e-6, 1e-6, .125))
                .limits(new NavigationProfile.Limits(4096, 8192, 1 << 24, 1 << 20, 1 << 20, 128,
                                                     1 << 20, 1 << 20, 65536));
            builder.routing().partialRoute(policy);
            if (permitsRequests)
                builder.requestPolicy(NavigationSections.Policy.allow(Section.PARTIAL_ROUTE));
            return builder.resolve(CATALOGUE);
        }
    }
    private static PartialRoutePolicy permit(MovementModel model) {
        return new PartialRoutePolicy(PartialRoutePolicy.Mode.MISSING_DATA, Optional.of(model), 2, .5);
    }
    private static void policy() {
        try (var catalogue = catalogue();
             var hold = catalogue.model(MOTION, new MovementModel.CaptureLimits(4096, 64, 4096))
                            .model().orElseThrow();
             var source = volume(16, 1);
             var denied = profile(catalogue, PartialRoutePolicy.disabled(), false);
             var root = profile(catalogue, PartialRoutePolicy.disabled(), true)) {
            var changes = NavigationSections.builder().partialRoute(permit(hold)).build();
            var input = new NavigationRequest(REQUEST, Optional.empty(), Optional.empty(), OptionalLong.empty());
            refuses(Status.REFUSED, () -> denied.forRequest(input, changes, SectionRequestContract.LIMITS));
            try (var strict = source.agent(BODY, new AgentPlanRequest.Limits(4096))) {
                strict.usingProfile(root).in(world(WORLD)).from(START).goal(TARGET);
                refuses(Status.INVALID, () -> strict.open(REQUEST, WORK));
            }
            try (var child = root.forRequest(input, changes, SectionRequestContract.LIMITS);
                 var request = source.agent(BODY, new AgentPlanRequest.Limits(4096))) {
                var facts = child.sectionRequestReport().orElseThrow().configuration().orElseThrow();
                require(facts.origins().request().contains(Section.PARTIAL_ROUTE) &&
                            facts.partialRoute().orElseThrow().hold().orElseThrow().equals(MODEL),
                        "copied policy reports native origin and captured model revision");
                hold.close();
                request.usingProfile(child).in(world(WORLD)).from(START).goal(TARGET);
                try (var plan = request.open(REQUEST, WORK)) {
                    require(SourceCompositionContract.ready(plan).partialRoute().isPresent(),
                            "resolved config retains its shared hold after handle closure");
                }
            }
        }
    }
    private static void drive(MovementExecution execution, ExecutionDriver driver, boolean partial) {
        for (int step = 0; step < 100; ++step) {
            var command = execution.propose(driver.current, .125).command().orElseThrow();
            require(!partial || execution.partialStop(PROOF).isEmpty(), "unconfirmed stop");
            var report = execution.acknowledge(driver.apply(command,
                ExecutionDriver.references(execution, command)));
            if (report.phase() == MovementExecution.Phase.COMPLETED) {
                require(report.authority() == MovementExecution.Authority.FREE &&
                            report.arrival().isPresent() != partial,
                        "only the exact destination produces an arrival");
                return;
            }
        }
        throw new AssertionError("host cannot finish route");
    }
    private static void journey(boolean testRefusals) {
        var host = new ExecutionDriver(BODY, WORLD, START);
        try (var catalogue = catalogue();
             var hold = catalogue.model(MOTION, new MovementModel.CaptureLimits(4096, 64, 4096))
                            .model().orElseThrow();
             var root = profile(catalogue, permit(hold), false)) {
            NavigationStop proof;
            try (var first = volume(16, 1);
                 var request = first.agent(BODY, new AgentPlanRequest.Limits(4096));
                 var plan = request.usingProfile(root).in(world(WORLD)).from(START).goal(TARGET)
                                .open(REQUEST, WORK)) {
                var prepared = SourceCompositionContract.ready(plan);
                require(plan.report().equals(prepared), "public observation matches planning result");
                var report = prepared.partialRoute().orElseThrow();
                require(report.cause() == Status.MISSING_DATA && report.originalGoal().equals(TARGET) &&
                            report.stop().position().x() > START.position().x(),
                        "partial report projects unavailable goal and physical stop");
                var execution = plan.admit(new Revision(45, 1));
                var transferred = plan.report();
                require(transferred.phases() == prepared.phases() &&
                            transferred.cost() == prepared.cost() &&
                            transferred.duration() == prepared.duration() &&
                            transferred.partialRoute().equals(prepared.partialRoute()) &&
                            transferred.incompleteCoverage() == prepared.incompleteCoverage(),
                        "public partial report remains complete after transfer");
                drive(execution, host, true);
                require(execution.stopped(PROOF).isEmpty(), "planned hold has its own proof");
                if (testRefusals) {
                    try {
                        execution.partialStop(new NavigationStop.Limits(0, 4096));
                        throw new AssertionError("capture cap");
                    } catch (ExecutionException expected) {
                        require(expected.status() == Status.MEMORY_LIMIT, expected.toString());
                    }
                }
                proof = execution.partialStop(PROOF).orElseThrow();
                require(proof.info().observation().equals(host.current) &&
                            proof.info().originalGoal().orElseThrow().equals(TARGET),
                        "captured facts match the actual release and the original goal");
            }
            host.revise();
            try (proof; var expanded = volume(32, 2);
                 var next = expanded.agent(BODY, new AgentPlanRequest.Limits(4096))) {
                next.usingProfile(root).in(world(host.current.source()));
                var connector = Optional.of(new NavigationStop.Connector(root, MOTION, 2));
                if (testRefusals) {
                    next.resume(Optional.of(proof), host.current, Optional.empty(), STOP_SETUP);
                    refuses(Status.STALE, () -> next.open(REQUEST, WORK));
                    refuses(Status.WORK_LIMIT, () -> next.resume(Optional.of(proof), host.current,
                        connector, new NavigationStop.SetupLimits(0, 64)));
                }
                next.resume(Optional.of(proof), host.current, connector, STOP_SETUP);
                proof.close();
                try (var plan = next.open(new Revision(22, 2), WORK)) {
                    require(SourceCompositionContract.ready(plan).partialRoute().isEmpty(),
                            "expanded coverage yields the complete plan");
                    drive(plan.admit(new Revision(46, 1)), host, false);
                    require(Math.abs(host.current.state().position().x() - TARGET.position().x()) < 1e-6,
                            "new authority reaches the original target");
                }
            }
        }
    }
    private static long readReports(NavigationPlan plan, int count) {
        long phases = 0;
        for (int index = 0; index < count; ++index)
            phases += plan.report().phases();
        return phases;
    }
    private static void profileReports(int batches) {
        require(batches > 0 && batches <= 64, "bounded report profile batches");
        var allocation = ManagementFactory.getPlatformMXBean(ThreadMXBean.class);
        require(allocation != null && allocation.isThreadAllocatedMemorySupported()
                    && allocation.isThreadAllocatedMemoryEnabled(),
                "current JVM exposes its allocation counter");
        int reads = 256;
        try (var catalogue = catalogue(); var source = volume(16, 1);
             var hold = catalogue.model(MOTION, new MovementModel.CaptureLimits(4096, 64, 4096))
                            .model().orElseThrow()) {
            for (boolean partial : new boolean[] {false, true}) {
                try (var root = profile(catalogue, partial ? permit(hold) : PartialRoutePolicy.disabled(), false);
                     var request = source.agent(BODY, new AgentPlanRequest.Limits(4096));
                     var plan = request.usingProfile(root).in(world(WORLD)).from(START)
                                    .goal(partial ? TARGET : state(8)).open(REQUEST, WORK)) {
                    var ready = SourceCompositionContract.ready(plan);
                    require(ready.partialRoute().isPresent() == partial, "profile outcome");
                    var last = plan.phase(ready.phases() - 1).orElseThrow();
                    require(last.terminal().equals(state(8)), "same prepared endpoint for both modes");
                    require(readReports(plan, 4096) == ready.phases() * 4096, "report warmup");
                    var elapsed = new double[batches];
                    long bytes = 0;
                    for (int sample = 0; sample < batches; ++sample) {
                        long allocated = allocation.getCurrentThreadAllocatedBytes();
                        long start = System.nanoTime();
                        long phases = readReports(plan, reads);
                        long finish = System.nanoTime();
                        bytes += allocation.getCurrentThreadAllocatedBytes() - allocated;
                        require(phases == ready.phases() * reads, "published report stayed coherent");
                        elapsed[sample] = (double)(finish - start) / reads;
                    }
                    Arrays.sort(elapsed);
                    int p95 = (95 * batches + 99) / 100 - 1;
                    System.out.printf("partial JNI report mode=%s batches=%d reads=%d median_ns=%.1f p95_ns=%.1f jvm_bytes_per_read=%.1f%n",
                        partial ? "missing-data" : "disabled", batches, reads,
                        elapsed[batches / 2], elapsed[p95], (double)bytes / (reads * batches));
                }
            }
        }
    }
    public static void main(String[] args) throws Exception {
        NavigationContext.load(Path.of(args[0]));
        if (args.length == 3 && args[1].equals("profile-report")) {
            profileReports(Integer.parseInt(args[2]));
            return;
        }
        switch (args[1]) {
        case "policy" -> policy();
        case "journey" -> journey(false);
        case "refusals" -> journey(true);
        default -> throw new IllegalArgumentException(args[1]);
        }
        System.out.println("PASS partial navigation " + args[1]);
    }
}

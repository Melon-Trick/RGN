// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.dsl.GroundNavigation;
import rgn.movement.preparation.PreparationSettings;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.NavigationPlan;
import rgn.navigation.configuration.NavigationRequest.Origin;
import rgn.navigation.configuration.NavigationRequest.Policy;
import rgn.navigation.configuration.NavigationRequest.Search;
import rgn.navigation.configuration.NavigationRequest;
import rgn.navigation.ground.GroundPlanner;
import rgn.navigation.ground.GroundRequest.AttemptLimits;
import rgn.navigation.ground.GroundRequest;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.search.IncrementalStrategy;
import rgn.support.Revision;
import rgn.support.Status;

public final class ProfileRequestContract {
    static final NavigationRequest.Limits RESOLUTION =
        new NavigationRequest.Limits(8192, 128, 4, 64, 4, 128);
    static final GroundRequest FIXTURE = GroundContract.request(12, 1024, 4_000_000);
    private ProfileRequestContract() {}

    public static void main(String[] args) throws Exception {
        if (args.length == 2)
            BindingPackageContract.verifyPackage(args);
        var planner = GroundPlanner.load(Path.of(args[0]));
        permissions();
        lifetimes(planner);
        VolumeContract.requestProfile();
        MixedContract.requestProfile();
        resources(planner);
        repair(planner);
        OrientedFollowingContract.requestProfile(planner);
        System.out.println(
            "PASS request profiles: permissions, lifetime/physics, resources, repair, orientation");
    }

    static NavigationProfile.Builder builder() {
        var values = FIXTURE.settings();
        var caps = FIXTURE.limits();
        return NavigationProfile.profile()
            .routing(values.strategy())
            .execution(new PreparationSettings(values.positionError(), values.velocityError(),
                                               values.timeError(), values.maximumStep()))
            .limits(new NavigationProfile.Limits(
                caps.searchStates(), caps.queueEntries(), caps.searchBytes(), caps.pathBytes(),
                caps.checkBytes(), caps.sequencePhases(), caps.sequenceScratchBytes(),
                caps.sequenceBytes(), caps.samplingBytes()))
            .movements(List.of(new NavigationProfile.NamedMove(
                           "surface", FIXTURE.moves().getFirst(), OptionalDouble.empty())),
                       List.of("surface"));
    }

    static NavigationProfile root(NavigationProfile.Builder builder) { return root(builder, 4096); }

    static NavigationProfile root(NavigationProfile.Builder builder, long inputBytes) {
        return builder.resolve(
            new Revision(200, 1), new Revision(201, 1),
            new NavigationProfile.SetupLimits(8192, inputBytes, 4, 64, 8192, 8192));
    }

    private static NavigationRequest request(Optional<Search> search, OptionalLong path,
                                             boolean repair) {
        return new NavigationRequest(new Revision(203, 1),
                                     repair ? Optional.of(new Revision(204, 1)) : Optional.empty(),
                                     search, path);
    }

    private static void permissions() throws InterruptedException {
        var override = request(Optional.of(new Search(17, 31, 4096)), OptionalLong.empty(), false);
        try (var parent = root(builder())) {
            refused(() -> parent.forRequest(override, RESOLUTION), Status.REFUSED);
            try (var inherited = parent.forRequest(
                     request(Optional.empty(), OptionalLong.empty(), false), RESOLUTION)) {
                var info = inherited.requestReport().orElseThrow().configuration();
                require(
                    info.searchOrigin() == Origin.COMMON && info.pathOrigin() == Origin.COMMON &&
                        info.common().equals(new Revision(200, 1)) && info.profile().isEmpty() &&
                        info.request().orElseThrow().equals(override.revision()),
                    "native provenance and inheritance");
            }
        }
        try (var parent = root(builder().requestPolicy(new Policy(true, false)));
             var child = parent.forRequest(override, RESOLUTION)) {
            var info = child.requestReport().orElseThrow().configuration();
            require(info.search().equals(override.search().orElseThrow()) &&
                        info.searchOrigin() == Origin.REQUEST && info.sharedMovementTable() &&
                        info.sharedEntries() == 1,
                    "atomic search replacement and shared models");
            refused(()
                        -> parent.forRequest(request(Optional.empty(), OptionalLong.of(0), false),
                                             RESOLUTION),
                    Status.REFUSED);
            refused(()
                        -> child.forRequest(
                            new NavigationRequest(new Revision(205, 1), Optional.empty(),
                                                  Optional.empty(), OptionalLong.empty()),
                            RESOLUTION),
                    Status.INVALID);
            var wrong = new AtomicReference<Throwable>();
            var thread = new Thread(() -> {
                try {
                    parent.forRequest(override, RESOLUTION);
                } catch (Throwable error) {
                    wrong.set(error);
                }
            });
            thread.start();
            thread.join();
            require(wrong.get() instanceof PlanningException &&
                        ((PlanningException)wrong.get()).report().status() == Status.WRONG_THREAD,
                    "thread confinement");
        }
        try (var parent = root(builder().requestPolicy(new Policy(false, true)));
             var child = parent.forRequest(request(Optional.empty(), OptionalLong.of(0), false),
                                           RESOLUTION)) {
            var info = child.requestReport().orElseThrow().configuration();
            var caps = FIXTURE.limits();
            require(info.pathBytes() == 0 && info.pathOrigin() == Origin.REQUEST &&
                        info.searchOrigin() == Origin.COMMON &&
                        info.search().equals(new Search(caps.searchStates(), caps.queueEntries(),
                                                        caps.searchBytes())),
                    "explicit zero replaces path while search inherits");
        }
    }

    static GroundNavigation.Request chain(GroundPlanner planner, NavigationProfile profile) {
        var values = FIXTURE.settings();
        var caps = FIXTURE.limits();
        return new GroundNavigation(planner)
            .agent(FIXTURE.body())
            .usingProfile(profile, new NavigationProfile.GroundSource(
                                       values.edgeSpacing(), values.projectionDistance(),
                                       caps.sourceStates(), caps.sourceBytes()))
            .in(new GroundNavigation.World(FIXTURE.world(), FIXTURE.mesh(), FIXTURE.gravity()))
            .from(FIXTURE.start())
            .goal(FIXTURE.goal());
    }

    private static void lifetimes(GroundPlanner planner) {
        var parent = root(builder());
        try (parent; var child = parent.forRequest(
                         request(Optional.empty(), OptionalLong.empty(), false), RESOLUTION)) {
            parent.close();
            try (var shortPlan = chain(planner, child)
                                     .open(FIXTURE.request(), new GroundContract.Host(.5),
                                           AttemptLimits.from(FIXTURE.limits()));
                 var tallPlan = chain(planner, child)
                                    .open(FIXTURE.request(), new GroundContract.Host(1),
                                          AttemptLimits.from(FIXTURE.limits()))) {
                child.close();
                finish(shortPlan, Status.READY);
                finish(tallPlan, Status.NO_PATH);
            }
        }
    }

    private static void resources(GroundPlanner planner) {
        try (var parent = root(builder().requestPolicy(new Policy(true, true)))) {
            for (var change : List.of(request(Optional.of(new Search(0, 2048, 1 << 22)),
                                              OptionalLong.empty(), false),
                                      request(Optional.empty(), OptionalLong.of(0), false))) {
                try (var child = parent.forRequest(change, RESOLUTION)) {
                    try (var plan = chain(planner, child)
                                        .open(FIXTURE.request(), new GroundContract.Host(.5),
                                              AttemptLimits.from(FIXTURE.limits()))) {
                        finish(plan, Status.MEMORY_LIMIT);
                    } catch (PlanningException error) {
                        require(error.report().status() == Status.MEMORY_LIMIT,
                                "effective resource limit");
                    }
                }
            }
            var inherited = request(Optional.empty(), OptionalLong.empty(), false);
            refused(()
                        -> parent.forRequest(inherited,
                                             new NavigationRequest.Limits(0, 128, 4, 64, 4, 128)),
                    Status.WORK_LIMIT);
            refused(()
                        -> parent.forRequest(inherited,
                                             new NavigationRequest.Limits(8192, 128, 4, 1, 4, 128)),
                    Status.MEMORY_LIMIT);
            try (var child = parent.forRequest(inherited, RESOLUTION)) {
                require(child.requestReport().orElseThrow().configuration().search().states() ==
                            FIXTURE.limits().searchStates(),
                        "failed attempts leave root intact");
            }
        }
    }

    private static void repair(GroundPlanner planner) {
        for (var strategy : IncrementalStrategy.values()) {
            var b = builder()
                        .requestPolicy(new Policy(true, true))
                        .repair(new NavigationProfile.RepairSettings(new Revision(202, 1), strategy,
                                                                     1 << 22, 1024));
            try (var parent = root(b)) {
                var request =
                    request(Optional.empty(), OptionalLong.of(FIXTURE.limits().pathBytes()), true);
                var duplicate =
                    new NavigationRequest(request.revision(), Optional.of(request.revision()),
                                          request.search(), request.pathBytes());
                refused(() -> parent.forRequest(duplicate, RESOLUTION), Status.INVALID);
                try (var child = parent.forRequest(request, RESOLUTION)) {
                    var report = child.requestReport().orElseThrow();
                    require(
                        report.repair().orElseThrow().effective().equals(new Revision(204, 1)) &&
                            report.repair().orElseThrow().pathOrigin() == Origin.REQUEST,
                        "fresh incremental snapshot");
                    var caps = RESOLUTION;
                    var exact = new NavigationRequest.Limits(
                        report.work(), caps.strategyKeyBytes(), caps.movements(),
                        caps.movementKeyBytes(), caps.durations(), caps.followingCandidates());
                    try (var repeated = parent.forRequest(request, exact)) {
                        require(repeated.requestReport().orElseThrow().equals(report),
                                "exact work preserves the primary and repair reports");
                    }
                    refused(()
                                -> parent.forRequest(
                                    request, new NavigationRequest.Limits(report.work() - 1, 128, 4,
                                                                          64, 4, 128)),
                            Status.WORK_LIMIT);
                    var host = new GroundContract.Host(.5);
                    try (var session =
                             chain(planner, child)
                                 .openSession(FIXTURE.request(),
                                              new NavigationProfile.SessionRevisions(
                                                  new Revision(30, 1), new Revision(31, 1)),
                                              host, host::validate,
                                              AttemptLimits.from(FIXTURE.limits()))) {
                        parent.close();
                        child.close();
                        var state = session.report();
                        for (int step = 0; step < 128 && state.plan().status() == Status.PLANNING;
                             ++step)
                            state = session.advance(64);
                        require(state.plan().status() == Status.READY,
                                "request snapshot uses " + strategy);
                    }
                }
            }
        }
    }

    private static NavigationPlan.Report finish(NavigationPlan plan, Status expected) {
        var report = plan.report();
        for (int step = 0; step < 128 && report.status() == Status.PLANNING; ++step)
            report = plan.advance(64);
        require(report.status() == expected, "expected " + expected + ", got " + report);
        return report;
    }

    private static void refused(Runnable operation, Status status) {
        try {
            operation.run();
            throw new AssertionError("Expected " + status);
        } catch (PlanningException error) {
            require(error.report().status() == status, "refusal: " + error.report());
        }
    }
    private static void require(boolean value, String reason) {
        if (!value)
            throw new AssertionError(reason);
    }
}

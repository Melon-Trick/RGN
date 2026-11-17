// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import static rgn.JniProfileContract.movementAt;

import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import java.util.function.Supplier;
import rgn.internal.jni.motion.steering.NativeChoice;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.internal.runtime.NativeLibrary;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.motion.steering.SteeringChoice;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.configuration.MovementRequest;
import rgn.navigation.configuration.NavigationRequest;
import rgn.navigation.configuration.NavigationSections;
import rgn.navigation.configuration.NavigationSections.Section;
import rgn.navigation.search.IncrementalStrategy;
import rgn.navigation.search.SearchStrategy;
import rgn.support.Revision;
import rgn.support.Status;

/** Complete request values and reports use native resolution, budgets and actual captures. */
public final class JniPublicSectionsRequestContract {
    private static final long BYTES = 1048576, WORK = 1000000;
    private static final NavigationRequest NAV = new NavigationRequest(
        new Revision(20, 1), Optional.empty(),
        Optional.of(new NavigationRequest.Search(32, 64, BYTES)), OptionalLong.of(BYTES));
    private static final NavigationSections.Limits LIMITS =
        limits(WORK, BYTES, BYTES, BYTES, BYTES, WORK, 8);
    private static NavigationSections.Limits limits(long work, long input, long tables,
                                                    long following, long report, long inspection,
                                                    long passes) {
        return new NavigationSections.Limits(
            new MovementRequest.Limits(new NavigationRequest.Limits(work, 4096, 4, 4096, 8, 8),
                                       input, input, tables),
            following, passes, report, inspection);
    }
    private static NavigationSections sections() {
        return NavigationSections.builder()
            .strategy("rgn.dijkstra")
            .checks(new NavigationSections.Checks(BYTES, 1e-6, 1e-6))
            .sequence(new NavigationSections.Sequence(8, BYTES, BYTES))
            .execution(new NavigationSections.Execution(1e-6, 1e-6, 1e-6, .125, BYTES))
            .steering(JniSteeringExecutionContract.steeringSettings())
            .smoothing(new PlanSmoothing.Settings(
                List.of(PlanSmoothing.Strategy.GREEDY_SHORTCUT,
                        PlanSmoothing.Strategy.NATURAL_CUBIC),
                new PlanSmoothing.Limits(8, BYTES, 16, 16, 8, 8, BYTES, BYTES), Optional.empty(),
                Optional.of(new PlanSmoothing.Natural(1, .1))))
            .following(new NavigationSections.Following(Optional.of("rgn.seek"), List.of(1.0, .5),
                                                        2, 100, 4, 4, 8, 4, 256, BYTES, BYTES, 0,
                                                        Optional.empty(), Optional.empty()))
            .build();
    }
    private static MovementRequest movements() {
        return new MovementRequest(
            Optional.empty(),
            List.of(new MovementRequest.Patch(
                "move\u0000é",
                Optional.of(new MovementRequest.Objective(new Revision(13, 2), 3, 7, 2)),
                Optional.empty())));
    }
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
    private static void refused(Supplier<NativeProfile.SectionsBuild> operation, Status expected) {
        try {
            var result = operation.get();
            require(result.report().status() != Status.READY && result.profile().isEmpty() &&
                        result.requestReport().configuration().isEmpty() &&
                        result.requestReport().repair().isEmpty(),
                    "no partial child/report " + result);
            if (expected != null)
                require(result.report().status() == expected, "refusal " + result.report());
        } catch (PlanningException e) {
            if (expected != null)
                require(e.report().status() == expected, "publication refusal " + e.report());
        }
    }
    private static void composition() {
        try (var f = new JniPublicProfileContract.Fixture(null, false, false)) {
            var built = f.profile.request(NAV, sections(), movements(), LIMITS);
            require(built.report().status() == Status.READY, "native sections " + built.report());
            try (var child = built.profile().orElseThrow()) {
                var report = built.requestReport();
                var c = report.configuration().orElseThrow();
                require(c.strategy().equals("rgn.dijkstra") &&
                            c.execution().maximumStep() == .125 &&
                            c.origins().request().containsAll(
                                List.of(Section.STRATEGY, Section.SEARCH, Section.CHECKS,
                                        Section.EXECUTION, Section.SMOOTHING, Section.FOLLOWING)),
                        "whole native sections/origins");
                require(c.smoothing().orElseThrow().strategies().equals(
                            List.of("rgn.greedy-shortcut", "rgn.natural-cubic")) &&
                            c.following().orElseThrow().weights().equals(List.of(1.0, .5)) &&
                            report.following().candidates() == 2 &&
                            report.followingResidentBytes() > 0,
                        "variable native sections and counters");
                require(report.movement().configuration().orElseThrow().changedEntries() == 1 &&
                            movementAt(child, 0, 4096, 8, WORK)
                                .movement()
                                .orElseThrow()
                                .entry()
                                .model()
                                .equals(new Revision(13, 2)),
                        "atomic movement and section request");
                f.profile.close();
                require(child.navigationConfiguration(false).isPresent() &&
                            c.strategy().equals("rgn.dijkstra"),
                        "independent child and copied report");
            }
        }
        repair();
    }
    private static void repair() {
        try (var program = JniPublicProfileContract.program(0)) {
            var base = JniProfileContract.setupInput(Optional.of(program));
            var input = new NativeProfile.Input(base.common(), base.profile(), base.revisions(),
                                                Optional.empty(), Optional.empty(),
                                                base.internalPolicy(), base.externalPolicy(),
                                                Optional.of(new NativeProfile.RepairSelection(
                                                    "rgn.lpastar", BYTES, 16, new Revision(14, 1))),
                                                Optional.empty());
            try (var root = NativeProfile.create(input, JniProfileContract.setupLimits(WORK, BYTES))
                                .profile()
                                .orElseThrow()) {
                program.close();
                var nav = new NavigationRequest(NAV.revision(), Optional.of(new Revision(21, 1)),
                                                NAV.search(), NAV.pathBytes());
                for (var data :
                     List.of(NavigationSections.builder()
                                 .repair(new NavigationSections.Repair("rgn.dstarlite", BYTES, 8))
                                 .build(),
                             NavigationSections.builder()
                                 .incremental(new NavigationSections.Incremental(
                                     IncrementalStrategy.D_STAR_LITE, BYTES, 8))
                                 .build())) {
                    var built = root.request(nav, data, LIMITS);
                    require(built.report().status() == Status.READY,
                            "native repair " + built.report());
                    try (var child = built.profile().orElseThrow()) {
                        var c = built.requestReport().configuration().orElseThrow();
                        var r = built.requestReport().repair().orElseThrow();
                        require(c.strategy().equals("rgn.astar") &&
                                    r.strategy().equals("rgn.dstarlite") &&
                                    r.incremental().orElseThrow().changedStates() == 8,
                                "repair key/resources remain separate");
                        require(c.steeringChoice().orElseThrow() instanceof
                                        SteeringChoice.Program &&
                                    r.steeringChoice().orElseThrow() instanceof
                                        SteeringChoice.Program &&
                                    built.requestReport().steeringInspectionWork() == 62,
                                "both snapshots share the exact inspection cap");
                        long bytes = built.requestReport().copiedReportBytes();
                        var exact = root.request(nav, data,
                                                 limits(WORK, BYTES, BYTES, BYTES, bytes, WORK, 8));
                        exact.profile().orElseThrow().close();
                        refused(()
                                    -> root.request(
                                        nav, data,
                                        limits(WORK, BYTES, BYTES, BYTES, bytes - 1, WORK, 8)),
                                Status.MEMORY_LIMIT);
                    }
                }
            }
        }
    }
    private static void contracts() {
        try (var f = new JniPublicProfileContract.Fixture(null, false, false)) {
            var inherited = f.profile.request(NAV, NavigationSections.builder().build(), LIMITS);
            try (var child = inherited.profile().orElseThrow()) {
                require(inherited.requestReport().configuration().orElseThrow().strategy().equals(
                            "rgn.astar") &&
                            inherited.requestReport().repair().isEmpty(),
                        "absence inherits");
            }
            var builtin = f.profile.request(
                NAV, NavigationSections.builder().strategy(SearchStrategy.DIJKSTRA).build(),
                LIMITS);
            builtin.profile().orElseThrow().close();
            refused(()
                        -> f.profile.request(NAV,
                                             NavigationSections.builder()
                                                 .execution(new NavigationSections.Execution(
                                                     1e-6, 1e-6, 1e-6, -1, BYTES))
                                                 .build(),
                                             movements(), LIMITS),
                    null);
            require(movementAt(f.profile, 0, 4096, 8, WORK)
                        .movement()
                        .orElseThrow()
                        .entry()
                        .model()
                        .equals(new Revision(13, 1)),
                    "failed sections preserve movement root");
            refused(()
                        -> f.profile.request(
                            NAV,
                            NavigationSections.builder()
                                .repair(new NavigationSections.Repair("rgn.dstarlite", BYTES, 8))
                                .build(),
                            LIMITS),
                    Status.INVALID);
            refused(()
                        -> f.profile.request(new NavigationRequest(new Revision(20, 0),
                                                                   Optional.empty(), NAV.search(),
                                                                   NAV.pathBytes()),
                                             sections(), LIMITS),
                    null);
        }
    }
    private static void permissions() {
        var base = JniProfileContract.setupInput(Optional.empty());
        var denied = new NativeProfile.Policy(false, false, false, false, false, false, false,
                                              false, false, false, false, false);
        var input = new NativeProfile.Input(
            base.common(), base.profile(), base.revisions(), Optional.empty(), Optional.empty(),
            base.internalPolicy(), Optional.of(denied), Optional.empty(), Optional.empty());
        try (var root = NativeProfile.create(input, JniProfileContract.setupLimits(WORK, BYTES))
                            .profile()
                            .orElseThrow()) {
            var nav = new NavigationRequest(NAV.revision(), Optional.empty(), Optional.empty(),
                                            OptionalLong.empty());
            var result = root.request(
                nav, NavigationSections.builder().strategy("denied".repeat(10000)).build(),
                limits(0, 0, 0, 0, 0, 0, 0));
            require(result.report().status() != Status.READY && result.profile().isEmpty() &&
                        result.report().statistics().work() == 0 &&
                        result.report().statistics().conversionPeakBytes() == 0,
                    "denied section checked before payload conversion");
        }
    }
    private static void ownership() throws Exception {
        try (var program = JniPublicProfileContract.program(32);
             var f = new JniPublicProfileContract.Fixture(program, true, false)) {
            program.close();
            try (var supplied = f.profile
                                    .choice(false, BYTES,
                                            new NativeChoice.InspectionLimits(4096, 4096, 16, WORK))
                                    .choice()
                                    .orElseThrow()) {
                var requested = f.profile.request(
                    NAV, NavigationSections.builder().steeringChoice(supplied).build(), LIMITS);
                supplied.close();
                try (var child = requested.profile().orElseThrow()) {
                    require(requested.requestReport()
                                .configuration()
                                .orElseThrow()
                                .origins()
                                .request()
                                .contains(Section.STEERING_CHOICE),
                            "explicit choice captured through public values");
                }
            }
            var built = f.profile.request(NAV, NavigationSections.builder().build(), LIMITS);
            try (var child = built.profile().orElseThrow()) {
                var inspected = built.requestReport()
                                    .configuration()
                                    .orElseThrow()
                                    .steeringChoice()
                                    .orElseThrow();
                require(inspected instanceof SteeringChoice.Program p && p.snapshot().nodes() > 32,
                        "inherited captured program copied without recursive evaluation");
                f.profile.close();
                try (var captured = child.choice(false, BYTES).choice().orElseThrow()) {
                    require(captured.report().status() == Status.READY,
                            "child owns actual captured choice");
                }
            }
        }
        try (var f = new JniPublicProfileContract.Fixture(null, false, false)) {
            var error = new AtomicReference<Throwable>();
            var t = new Thread(() -> {
                try {
                    f.profile.request(NAV, sections(), LIMITS);
                } catch (Throwable e) {
                    error.set(e);
                }
            });
            t.start();
            t.join();
            require(error.get() instanceof PlanningException e &&
                        e.report().status() == Status.WRONG_THREAD,
                    "wrong thread");
            f.host.during =
                () -> refused(() -> f.profile.request(NAV, sections(), LIMITS), Status.REENTRANT);
            f.open(null);
            f.finish();
            f.host.during = null;
        }
    }
    private static void resources() {
        try (var program = JniPublicProfileContract.program(0);
             var f = new JniPublicProfileContract.Fixture(program, true, false)) {
            var result = f.profile.request(NAV, sections(), movements(), LIMITS);
            require(result.report().status() == Status.READY, "baseline " + result.report());
            var report = result.requestReport();
            long bytes = report.copiedReportBytes(), inspection = report.steeringInspectionWork(),
                 work = report.movement().work(), input = report.movement().inputPeakBytes();
            result.profile().orElseThrow().close();
            var exact = f.profile.request(NAV, sections(), movements(),
                                          limits(work, input, BYTES, BYTES, bytes, inspection, 8));
            require(exact.report().status() == Status.READY, "exact resource caps");
            exact.profile().orElseThrow().close();
            refused(()
                        -> f.profile.request(NAV, sections(), movements(),
                                             limits(work - 1, BYTES, BYTES, BYTES, BYTES, WORK, 8)),
                    Status.WORK_LIMIT);
            refused(()
                        -> f.profile.request(NAV, sections(), movements(),
                                             limits(WORK, input - 1, BYTES, BYTES, BYTES, WORK, 8)),
                    Status.MEMORY_LIMIT);
            refused(()
                        -> f.profile.request(NAV, sections(), movements(),
                                             limits(WORK, BYTES, BYTES, BYTES, bytes - 1, WORK, 8)),
                    Status.MEMORY_LIMIT);
            refused(()
                        -> f.profile.request(
                            NAV, sections(), movements(),
                            limits(WORK, BYTES, BYTES, BYTES, BYTES, inspection - 1, 8)),
                    Status.WORK_LIMIT);
            refused(()
                        -> f.profile.request(NAV, sections(), movements(),
                                             limits(WORK, BYTES, BYTES, 0, BYTES, WORK, 8)),
                    Status.MEMORY_LIMIT);
            refused(()
                        -> f.profile.request(NAV, sections(), movements(),
                                             limits(WORK, BYTES, BYTES, BYTES, BYTES, WORK, 0)),
                    Status.MEMORY_LIMIT);
            System.out.println("Sections: work=" + work + ", conversionPeak=" + input +
                               ", reportBytes=" + bytes + ", inspectionWork=" + inspection);
        }
    }
    private static void consumers() {
        try (var f = new JniPublicProfileContract.Fixture(null, false, false)) {
            var result = f.profile.request(NAV, sections(), movements(), LIMITS);
            try (var child = result.profile().orElseThrow()) {
                f.profile.close();
                var prepared = child.prepareSteeringPhase(f.request(), f.host);
                require(prepared.diagnostics().status() == Status.READY,
                        "native requested phase " + prepared);
                f.phase = prepared.phase().orElseThrow();
                child.close();
                f.finish();
                require(f.driver.current.time() == 1 &&
                            f.driver.current.state().position().x() == .5,
                        "actual section-configured movement after both profiles close");
            }
        }
    }
    public static void main(String[] args) throws Exception {
        NativeLibrary.load(Path.of(args[0]));
        switch (args[1]) {
        case "composition" -> composition();
        case "contracts" -> {
            contracts();
            permissions();
        }
        case "ownership" -> ownership();
        case "resources" -> resources();
        case "consumers" -> consumers();
        default -> throw new IllegalArgumentException(args[1]);
        }
        System.out.println("JNI public sections request " + args[1] + ": OK");
    }
}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.movement.CubicMovement;
import rgn.movement.MovementPhase;
import rgn.movement.MovementValidator.Validation;
import rgn.movement.catalogue.MovementCatalogue.InspectionLimits;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.NavigationPlan;
import rgn.navigation.configuration.MovementRequest.Generation;
import rgn.navigation.configuration.MovementRequest.Issue;
import rgn.navigation.configuration.MovementRequest.Objective;
import rgn.navigation.configuration.MovementRequest.Patch;
import rgn.navigation.configuration.MovementRequest.Policy;
import rgn.navigation.configuration.MovementRequest;
import rgn.navigation.configuration.NavigationRequest;
import rgn.navigation.configuration.NavigationRequest.Origin;
import rgn.navigation.ground.GroundHost.Sample;
import rgn.navigation.ground.GroundHost;
import rgn.navigation.ground.GroundPlanner;
import rgn.navigation.ground.GroundRequest.AttemptLimits;
import rgn.navigation.ground.GroundRequest;
import rgn.navigation.ground.GroundSession;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.profile.NavigationProfile.ModelCaptureLimits;
import rgn.navigation.profile.NavigationProfile.MovementView;
import rgn.navigation.search.IncrementalStrategy;
import rgn.navigation.session.NavigationSession;
import rgn.support.Revision;
import rgn.support.Status;

public final class MovementRequestContract {
    static final MovementRequest.Limits LIMITS =
        new MovementRequest.Limits(ProfileRequestContract.RESOLUTION, 4096, 4096, 32768);
    private static final GroundRequest FIXTURE = ProfileRequestContract.FIXTURE;
    private static final Policy ALL = new Policy(true, true, true);
    private static final MovementRequest INHERIT = new MovementRequest(Optional.empty(), List.of());
    private static final long INSPECTION_WORK = 4096;
    private static final InspectionLimits INSPECTION = new InspectionLimits(64, 16, 4096);
    private MovementRequestContract() {
    }

    public static void main(String[] args) throws Exception {
        if (args.length == 2)
            BindingPackageContract.verifyPackage(args);
        var planner = GroundPlanner.load(Path.of(args[0]));
        selection(planner);
        objective(planner);
        generation(planner);
        resourcesAndOwnership(planner);
        compositions(planner);
        System.out.println(
            "PASS Java movement requests: selection, objective/physics, generation, resources/ownership, compositions");
    }

    static NavigationRequest navigation(boolean repair) {
        return new NavigationRequest(new Revision(203, 1),
                                     repair ? Optional.of(new Revision(204, 1)) : Optional.empty(),
                                     Optional.empty(), OptionalLong.empty());
    }
    static MovementRequest costOverride(String key, Revision model) {
        return new MovementRequest(
            Optional.empty(),
            List.of(new Patch(key, Optional.of(new Objective(model, 0, 0, -7)), Optional.empty())));
    }
    private static NavigationProfile.Builder builder() {
        return builder(List.of("floor", "other"));
    }
    private static NavigationProfile.Builder builder(List<String> selected) {
        var first = FIXTURE.moves().getFirst();
        var other = new CubicMovement(new Revision(4, 1), first.speed(), first.acceleration(), first.range(),
                             first.maximumDuration(), first.generationDistance(), first.duration(),
                             3, first.fixedCost(), first.priority(), first.metric(),
                             first.contact(), first.endpoints());
        return ProfileRequestContract.builder().movements(
            List.of(new NavigationProfile.NamedMove("floor", first, OptionalDouble.empty()),
                    new NavigationProfile.NamedMove("other", other, OptionalDouble.empty())),
            selected);
    }
    private static final class Host implements GroundHost {
        final GroundContract.Host floor;
        final GroundContract.Host other;
        Runnable hook = () -> {};
        boolean blocked;
        Host(double height) {
            floor = new GroundContract.Host(height);
            other = new GroundContract.Host(height, FIXTURE.body(), 4);
        }
        @Override
        public Sample sample(int polygon, Vec3 point, long work) {
            return floor.sample(polygon, point, work);
        }
        @Override
        public Validation validate(long body, MovementPhase phase, Bounds bounds, long work) {
            hook.run();
            var result =
                (phase.model().identity() == 3 ? floor : other).validate(body, phase, bounds, work);
            return blocked && result.status() == Status.READY
                ? new Validation(Status.COLLISION, result.work())
                : result;
        }
    }
    private static NavigationPlan open(GroundPlanner planner, NavigationProfile profile, Host host) {
        return ProfileRequestContract.chain(planner, profile)
            .open(FIXTURE.request(), host, AttemptLimits.from(FIXTURE.limits()));
    }
    private static NavigationPlan.Report finish(NavigationPlan plan, Status expected) {
        var report = plan.report();
        for (int i = 0; i < 128 && report.status() == Status.PLANNING; ++i)
            report = plan.advance(64);
        require(report.status() == expected, "expected " + expected + " got " + report);
        return report;
    }
    private static void selection(GroundPlanner planner) {
        try (var parent = ProfileRequestContract.root(
                 builder().movementRequestPolicy(new Policy(true, false, false)))) {
            try (var inherited = parent.forRequest(navigation(false), INHERIT, LIMITS)) {
                var report = inherited.movementRequestReport().orElseThrow();
                var info = report.configuration().orElseThrow();
                require(info.selected() == 2 && info.sharedTable() && info.sharedEntries() == 2 &&
                            info.changedEntries() == 0 && report.tablesResidentBytes() == 0,
                        "inherited table");
            }
            var keys = new ArrayList<>(List.of("other"));
            var selected = new MovementRequest(Optional.of(keys), List.of());
            keys.set(0, "floor");
            try (var child = parent.forRequest(navigation(false), selected, LIMITS);
                 var plan = open(planner, child, new Host(.5))) {
                var info =
                    child.movementRequestReport().orElseThrow().configuration().orElseThrow();
                require(info.selected() == 1 && info.selectionOrigin() == Origin.REQUEST &&
                            info.sharedEntries() == 1 && info.changedEntries() == 0,
                        "explicit immutable subset");
                finish(plan, Status.READY);
                require(plan.phase(0).orElseThrow().model().equals(new Revision(4, 1)),
                        "only selected model executes");
            }
            try (var child = parent.forRequest(
                     navigation(false), new MovementRequest(Optional.of(List.of()), List.of()),
                     LIMITS)) {
                var info =
                    child.movementRequestReport().orElseThrow().configuration().orElseThrow();
                require(info.selected() == 0 && !info.sharedTable() &&
                            info.selectionOrigin() == Origin.REQUEST,
                        "explicit empty differs from inherit");
                try (var plan = open(planner, child, new Host(.5))) {
                    finish(plan, Status.NO_PATH);
                }
            }
            failed(()
                       -> parent.forRequest(
                           navigation(false),
                           new MovementRequest(Optional.of(List.of("floor", "floor")), List.of()),
                           LIMITS),
                   Status.INVALID, Issue.DUPLICATE_KEY);
            failed(()
                       -> parent.forRequest(
                           navigation(false),
                           new MovementRequest(Optional.of(List.of("unknown")), List.of()), LIMITS),
                   Status.REFUSED, Issue.UNKNOWN_KEY);
        }
        try (var restricted = ProfileRequestContract.root(
                 builder(List.of("floor")).movementRequestPolicy(ALL))) {
            failed(()
                       -> restricted.forRequest(
                           navigation(false),
                           new MovementRequest(Optional.of(List.of("other")), List.of()), LIMITS),
                   Status.REFUSED, Issue.UNKNOWN_KEY);
        }
    }
    private static void objective(GroundPlanner planner) {
        var changed = costOverride("other", new Revision(4, 2));
        var parent = ProfileRequestContract.root(builder().movementRequestPolicy(ALL));
        try (parent; var child = parent.forRequest(navigation(false), changed, LIMITS)) {
            var info = child.movementRequestReport().orElseThrow().configuration().orElseThrow();
            require(info.changedEntries() == 1 && info.sharedEntries() == 1 &&
                        info.request().orElseThrow().equals(navigation(false).revision()),
                    "copy only changed entry");
            try (var baseline = open(planner, parent, new Host(.5))) {
                require(finish(baseline, Status.READY).cost() == 2, "root objective is unchanged");
            }
            parent.close();
            try (var low = open(planner, child, new Host(.5));
                 var tall = open(planner, child, new Host(1))) {
                child.close();
                require(finish(low, Status.READY).cost() == 0 &&
                            low.phase(0).orElseThrow().model().equals(new Revision(4, 2)),
                        "native objective and model revision");
                finish(tall, Status.NO_PATH);
            }
        }
        try (var denied = ProfileRequestContract.root(builder())) {
            failed(()
                       -> denied.forRequest(navigation(false), changed, LIMITS),
                   Status.REFUSED, Issue.INVALID);
            failed(()
                       -> denied.forRequest(
                           navigation(false),
                           new MovementRequest(Optional.of(List.of("floor", "other")), List.of()),
                           LIMITS),
                   Status.REFUSED, Issue.INVALID);
            failed(()
                       -> denied.forRequest(
                           navigation(false),
                           new MovementRequest(Optional.empty(),
                                               generation(4, List.of(2.)).overrides()),
                           LIMITS),
                   Status.REFUSED, Issue.INVALID);
        }
        try (var allowed = ProfileRequestContract.root(builder().movementRequestPolicy(ALL))) {
            failed(()
                       -> allowed.forRequest(navigation(false),
                                             costOverride("other", new Revision(4, 1)), LIMITS),
                   Status.INVALID, Issue.REVISION_CONFLICT);
            failed(
                ()
                    -> allowed.forRequest(
                        navigation(false),
                        new MovementRequest(Optional.of(List.of("other")),
                                            costOverride("other", new Revision(3, 1)).overrides()),
                        LIMITS),
                Status.INVALID, Issue.REVISION_CONFLICT);
            for (double cost : new double[] {-1, Double.NaN}) {
                var malformed = new MovementRequest(
                    Optional.empty(),
                    List.of(new Patch("other",
                                      Optional.of(new Objective(new Revision(4, 2), cost, 0, 0)),
                                      Optional.empty())));
                failed(()
                           -> allowed.forRequest(navigation(false), malformed, LIMITS),
                       Status.INVALID, Issue.INVALID);
            }
        }
    }
    private static MovementRequest generation(double distance, List<Double> durations) {
        return new MovementRequest(
            Optional.of(List.of("floor")),
            List.of(new Patch("floor", Optional.empty(),
                              Optional.of(new Generation(distance, durations)))));
    }
    private static void generation(GroundPlanner planner) {
        try (var owner = ProfileRequestContract.root(
                 builder().movementRequestPolicy(new Policy(false, false, true)));
             var child = owner.forRequest(
                 navigation(false),
                 new MovementRequest(Optional.empty(), generation(4, List.of(2.)).overrides()),
                 LIMITS)) {
            require(child.movementRequestReport()
                            .orElseThrow()
                            .configuration()
                            .orElseThrow()
                            .changedEntries() == 1,
                    "generation permission is independent from selection and objective");
        }
        try (var parent = ProfileRequestContract.root(builder().movementRequestPolicy(ALL))) {
            require(parent.findMovement("floor", MovementView.REPAIR, INSPECTION_WORK, INSPECTION)
                            .status() == Status.ABSENT,
                    "profile without a repair view");
            var base =
                parent.findMovement("floor", INSPECTION_WORK, INSPECTION).entry().orElseThrow();
            try (var limited =
                     parent.forRequest(navigation(false), generation(4, List.of(2.)), LIMITS);
                 var plan = open(planner, limited, new Host(.5))) {
                var lookup = limited.findMovement("floor", INSPECTION_WORK, INSPECTION);
                var entry = lookup.entry().orElseThrow();
                var indexed = limited.movementAt(0, INSPECTION_WORK, INSPECTION);
                var info = indexed.movement().orElseThrow();
                require(indexed.status() == Status.READY && info.entry().equals(entry) &&
                            info.generationOrigin() == Origin.REQUEST &&
                            info.objectiveOrigin() != Origin.REQUEST &&
                            info.definitionOrigin() != Origin.REQUEST,
                        "the indexed view reports the effective entry and its own origins");
                var indexedExact = new InspectionLimits(64, 1, indexed.wireBytes());
                require(limited.movementAt(0, indexed.work(), indexedExact).equals(indexed),
                        "entry and origins fit the measured wire and work caps");
                var indexedShort = limited.movementAt(
                    0, indexed.work(), new InspectionLimits(64, 1, indexed.wireBytes() - 1));
                require(indexedShort.status() == Status.MEMORY_LIMIT &&
                            indexedShort.movement().isEmpty() &&
                            limited.movementAt(1, 0, INSPECTION).status() == Status.ABSENT &&
                            limited.movementAt(0, MovementView.REPAIR, 0, INSPECTION).status() ==
                                Status.ABSENT,
                        "short output, missing row and unavailable view publish no entry");
                require(lookup.status() == Status.READY && entry.model().equals(base.model()) &&
                            entry.generation().maximumDistance() == 4 &&
                            entry.generation().durations().equals(List.of(2.)) &&
                            base.generation().maximumDistance() >
                                entry.generation().maximumDistance(),
                        "inspection reads the effective selection without changing the parent");
                require(limited.findMovement("other", INSPECTION_WORK, INSPECTION).status() ==
                                Status.UNSUPPORTED &&
                            limited.findMovement("", INSPECTION_WORK, INSPECTION).status() ==
                                Status.INVALID,
                        "unselected and malformed keys are distinct");
                var exact = new InspectionLimits(64, 1, lookup.wireBytes());
                require(limited.findMovement("floor", lookup.work(), exact).equals(lookup),
                        "native work and wire limits are exact and independent of planning");
                var work = limited.findMovement("floor", lookup.work() - 1, exact);
                var wire = limited.findMovement(
                    "floor", lookup.work(), new InspectionLimits(64, 1, lookup.wireBytes() - 1));
                var durations = limited.findMovement(
                    "floor", lookup.work(), new InspectionLimits(64, 0, lookup.wireBytes()));
                require(work.status() == Status.WORK_LIMIT && work.entry().isEmpty() &&
                            wire.status() == Status.MEMORY_LIMIT && wire.entry().isEmpty() &&
                            durations.status() == Status.MEMORY_LIMIT &&
                            durations.entry().isEmpty(),
                        "short reads never publish partial movement metadata");
                var capture = limited.modelAt(0, new ModelCaptureLimits(4096, 4096, 1));
                try (var model = capture.model().orElseThrow()) {
                    var facts = capture.info();
                    require(capture.status() == Status.READY &&
                                facts.model().equals(entry.model()) && facts.work() == 1 &&
                                facts.conversionPeakBytes() == 0,
                            "installed facade retains the resolved native revision");
                    var exactModel =
                        new ModelCaptureLimits(facts.handleBytes(), facts.wireBytes(), 1);
                    try (var copy = limited.modelAt(0, exactModel).model().orElseThrow()) {
                        require(copy.info().equals(facts), "exact capture caps");
                    }
                    var handleShort = limited.modelAt(
                        0, new ModelCaptureLimits(facts.handleBytes() - 1, facts.wireBytes(), 1));
                    var wireShort = limited.modelAt(
                        0, new ModelCaptureLimits(facts.handleBytes(), facts.wireBytes() - 1, 1));
                    var workShort = limited.modelAt(
                        0, new ModelCaptureLimits(facts.handleBytes(), facts.wireBytes(), 0));
                    require(handleShort.status() == Status.MEMORY_LIMIT &&
                                handleShort.model().isEmpty() &&
                                wireShort.status() == Status.MEMORY_LIMIT &&
                                wireShort.model().isEmpty() &&
                                workShort.status() == Status.WORK_LIMIT &&
                                workShort.model().isEmpty() &&
                                limited.modelAt(0, MovementView.REPAIR, exactModel).status() ==
                                    Status.ABSENT,
                            "short caps and missing view publish no model");
                    limited.close();
                    require(model.info().equals(facts), "capture survives profile close");
                }
                var report = finish(plan, Status.READY);
                require(report.phases() > 1, "distance restriction changes actual route");
                for (long i = 0; i < report.phases(); ++i) {
                    var phase = plan.phase(i).orElseThrow();
                    var a = phase.initial().position();
                    var b = phase.terminal().position();
                    double distance =
                        Math.hypot(Math.hypot(a.x() - b.x(), a.y() - b.y()), a.z() - b.z());
                    require(distance <= entry.generation().maximumDistance() +
                                            FIXTURE.settings().positionError() &&
                                entry.generation().durations().contains(phase.duration()) &&
                                phase.model().equals(entry.model()),
                            "physical phase honors the inspected entry after profile close");
                }
            }
            try (var disabled =
                     parent.forRequest(navigation(false), generation(0, List.of(2.)), LIMITS);
                 var plan = open(planner, disabled, new Host(.5))) {
                finish(plan, Status.NO_PATH);
            }
            for (var forbidden : List.of(generation(9, List.of(2.)), generation(4, List.of(1.)),
                                         generation(4, List.of(2., 2.)))) {
                failed(()
                           -> parent.forRequest(navigation(false), forbidden, LIMITS),
                       Status.REFUSED, Issue.INVALID);
            }
            failed(()
                       -> parent.forRequest(navigation(false), generation(4, List.of(0.)), LIMITS),
                   Status.INVALID, Issue.INVALID);
        }
    }
    private static MovementRequest.Limits resolutionLimits(long work, long input, long tables) {
        var caps = LIMITS.navigation();
        return new MovementRequest.Limits(
            new NavigationRequest.Limits(work, caps.strategyKeyBytes(), caps.movements(),
                                         caps.movementKeyBytes(), caps.durations(),
                                         caps.followingCandidates()),
            LIMITS.wireBytes(), input, tables);
    }
    private static void resolutionResources(NavigationProfile parent, NavigationRequest request,
                                            MovementRequest changed) {
        MovementRequest.Report measured;
        try (var child = parent.forRequest(request, changed, LIMITS)) {
            measured = child.movementRequestReport().orElseThrow();
            var primary = measured.configuration().orElseThrow();
            require(primary.request().orElseThrow().equals(request.revision()) &&
                        primary.changedEntries() == 1 && primary.sharedEntries() == 1 &&
                        measured.navigation().orElseThrow().work() == measured.work(),
                    "primary provenance and cumulative work");
            require(measured.repair()
                        .flatMap(MovementRequest.Configuration::request)
                        .equals(request.repairRevision()),
                    "repair request provenance");
            if (request.repairRevision().isPresent()) {
                var repair = measured.repair().orElseThrow();
                require(repair.changedEntries() == 1 && repair.sharedEntries() == 1,
                        "repair snapshot applies the same one-entry change");
            }
        }
        long peak = measured.tablesPeakBytes(), work = measured.work(),
             input = measured.inputPeakBytes();
        try (var exact = parent.forRequest(request, changed, resolutionLimits(work, input, peak))) {
            require(exact.movementRequestReport().orElseThrow().equals(measured),
                    "exact cumulative work, table and conversion quotas preserve the report");
        }
        failed(()
                   -> parent.forRequest(request, changed, resolutionLimits(work, input, peak - 1)),
               Status.MEMORY_LIMIT, Issue.MEMORY_LIMIT);
        failed(()
                   -> parent.forRequest(request, changed, resolutionLimits(work - 1, input, peak)),
               Status.WORK_LIMIT, Issue.WORK_LIMIT);
        failed(()
                   -> parent.forRequest(request, changed, resolutionLimits(work, input - 1, peak)),
               Status.MEMORY_LIMIT, Issue.NONE);
        try (var child = parent.forRequest(request, changed, LIMITS)) {
            parent.close();
            var another = new NavigationRequest(
                new Revision(205, 1), request.repairRevision().map(value -> new Revision(206, 1)),
                Optional.empty(), OptionalLong.empty());
            failed(() -> child.forRequest(another, INHERIT, LIMITS), Status.INVALID, Issue.NONE);
            require(child.movementRequestReport().orElseThrow().equals(measured),
                    "failed derivation preserves the published child after parent closure");
        }
    }
    private static void resourcesAndOwnership(GroundPlanner planner) throws InterruptedException {
        var changed = costOverride("other", new Revision(4, 2));
        try (var parent = ProfileRequestContract.root(builder().movementRequestPolicy(ALL))) {
            resolutionResources(parent, navigation(false), changed);
        }
        try (var parent = ProfileRequestContract.root(
                 builder().movementRequestPolicy(ALL).repair(new NavigationProfile.RepairSettings(
                     new Revision(202, 1), IncrementalStrategy.D_STAR_LITE, 1 << 22, 1024)))) {
            resolutionResources(parent, navigation(true), changed);
        }
        try (var parent = ProfileRequestContract.root(builder().movementRequestPolicy(ALL))) {
            try {
                parent.forRequest(navigation(false), changed,
                                  new MovementRequest.Limits(LIMITS.navigation(), 0, 4096, 32768));
                throw new AssertionError("wire quota bypassed");
            } catch (PlanningException error) {
                var refusal = error.movementRequestReport().orElseThrow();
                require(error.report().status() == Status.MEMORY_LIMIT &&
                            refusal.status() == Status.MEMORY_LIMIT &&
                            refusal.navigation().isEmpty() && refusal.configuration().isEmpty() &&
                            refusal.repair().isEmpty() && refusal.tablesResidentBytes() == 0,
                        "native wire refusal exposes no resolved layers or tables");
            }
            var failure = new AtomicReference<Throwable>();
            var thread = new Thread(() -> {
                try {
                    parent.forRequest(navigation(false), INHERIT, LIMITS);
                } catch (Throwable error) {
                    failure.set(error);
                }
            });
            thread.start();
            thread.join();
            require(failure.get() instanceof PlanningException &&
                        ((PlanningException)failure.get()).report().status() == Status.WRONG_THREAD,
                    "thread ownership");
            var host = new Host(.5);
            host.hook = () -> {
                try {
                    parent.forRequest(navigation(false), INHERIT, LIMITS);
                    throw new AssertionError("reentry accepted");
                } catch (PlanningException error) {
                    require(error.report().status() == Status.REENTRANT &&
                                error.movementRequestReport().isEmpty(),
                            "untouched reentrant outputs are not parsed");
                }
            };
            try (var plan = open(planner, parent, host)) {
                finish(plan, Status.READY);
            }
        }
    }
    private static NavigationSession.Report finish(GroundSession session, Status expected) {
        var report = session.report();
        for (int i = 0; i < 128 && report.plan().status() == Status.PLANNING; ++i)
            report = session.advance(64);
        require(report.plan().status() == expected,
                "session expected " + expected + " got " + report);
        return report;
    }
    private static void compositions(GroundPlanner planner) {
        for (var strategy : IncrementalStrategy.values()) {
            var b =
                builder().movementRequestPolicy(ALL).repair(new NavigationProfile.RepairSettings(
                    new Revision(202, 1), strategy, 1 << 22, 1024));
            try (var parent = ProfileRequestContract.root(b);
                 var child = parent.forRequest(navigation(true),
                                               costOverride("other", new Revision(4, 2)), LIMITS)) {
                var repairEntry =
                    child.findMovement("other", MovementView.REPAIR, INSPECTION_WORK, INSPECTION)
                        .entry()
                        .orElseThrow();
                var indexed = child.movementAt(1, MovementView.REPAIR, INSPECTION_WORK, INSPECTION)
                                  .movement()
                                  .orElseThrow();
                require(indexed.entry().equals(repairEntry) &&
                            indexed.objectiveOrigin() == Origin.REQUEST,
                        "repair view retains resolved index order and objective provenance");
                require(repairEntry.model().equals(new Revision(4, 2)) &&
                            child.findMovement("other", INSPECTION_WORK, INSPECTION)
                                .entry()
                                .orElseThrow()
                                .equals(repairEntry),
                        "repair view exposes the effective revision after the request");
                var first = new Host(.5);
                var live = new Host(.5);
                try (var session = ProfileRequestContract.chain(planner, child)
                                       .openSession(FIXTURE.request(),
                                                    new NavigationProfile.SessionRevisions(
                                                        new Revision(30, 1), new Revision(31, 1)),
                                                    first, live::validate,
                                                    AttemptLimits.from(FIXTURE.limits()))) {
                    parent.close();
                    child.close();
                    require(finish(session, Status.READY).plan().cost() == 0 &&
                                session.phase(0).orElseThrow().model().equals(repairEntry.model()),
                            "incremental request " + strategy);
                    var range = session.canonicalRange().orElseThrow();
                    require(range.source().equals(new Revision(30, 1)),
                            "source-qualified stable IDs");
                    var ids = new long[Math.toIntExact(range.states())];
                    for (int i = 0; i < ids.length; ++i)
                        ids[i] = i;
                    var blocked = new Host(.5);
                    blocked.blocked = true;
                    var closed = session.repair(
                        new NavigationSession.Change(new Revision(30, 1), new Revision(31, 1),
                                                 new Revision(31, 2), new Revision(2, 2),
                                                 new Revision(1, 2), 4_000_000, 4096),
                        ids, blocked::validate);
                    require(closed.committed() &&
                                session.report().liveWorld().equals(new Revision(1, 1)),
                            "repair adopts the planning view only");
                    live.blocked = true;
                    require(session.publishWorld(new Revision(1, 2)) == Status.READY,
                            "explicit blocked live view");
                    finish(session, Status.NO_PATH);
                    live.blocked = false;
                    require(session.publishWorld(new Revision(1, 3)) == Status.READY,
                            "explicit reopened live view");
                    var reopened = session.repair(
                        new NavigationSession.Change(new Revision(30, 1), new Revision(31, 2),
                                                 new Revision(31, 3), new Revision(2, 3),
                                                 new Revision(1, 3), 4_000_000, 4096),
                        ids, first::validate);
                    require(reopened.committed() &&
                                finish(session, Status.READY).plan().cost() == 0 &&
                                session.phase(0).orElseThrow().model().equals(new Revision(4, 2)),
                            "cost and model survive actual repair " + strategy);
                }
            }
        }
        VolumeContract.movementRequestProfile();
        MixedContract.movementRequestProfile();
        OrientedFollowingContract.movementRequestProfile(planner);
    }
    private static void failed(Runnable operation, Status expected, Issue issue) {
        try {
            operation.run();
            throw new AssertionError("expected " + expected);
        } catch (PlanningException error) {
            require(error.report().status() == expected, "status " + error.report());
            var report = error.movementRequestReport().orElseThrow();
            require(report.issue() == issue && report.configuration().isEmpty() &&
                        report.repair().isEmpty() && report.navigation().isEmpty(),
                    "native issue without partial publication: " + report);
        }
    }
    private static void require(boolean value, String why) {
        if (!value)
            throw new AssertionError(why);
    }
}

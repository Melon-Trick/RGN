// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.concurrent.atomic.AtomicReference;
import rgn.dsl.GroundNavigation;
import rgn.geometry.Vec3;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.motion.smoothing.SmoothingPass;
import rgn.movement.MovementValidator;
import rgn.movement.preparation.PreparationSettings;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.Command;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.Issue;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.execution.MovementExecution.References;
import rgn.navigation.ground.GroundHost;
import rgn.navigation.ground.GroundPlanner;
import rgn.navigation.ground.GroundRequest.AttemptLimits;
import rgn.navigation.ground.GroundRequest.Limits;
import rgn.navigation.ground.GroundRequest;
import rgn.navigation.ground.GroundSession.Input;
import rgn.navigation.ground.GroundSession;
import rgn.navigation.profile.NavigationProfile.GroundSource;
import rgn.navigation.profile.NavigationProfile.NamedMove;
import rgn.navigation.profile.NavigationProfile.RepairSettings;
import rgn.navigation.profile.NavigationProfile.SessionRevisions;
import rgn.navigation.profile.NavigationProfile.SetupLimits;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.search.IncrementalStrategy;
import rgn.navigation.session.NavigationSession.Change;
import rgn.navigation.session.NavigationSession.Departure;
import rgn.navigation.session.NavigationSession.Repair;
import rgn.navigation.session.NavigationSession;
import rgn.support.Revision;
import rgn.support.Status;

public final class GroundSessionContract {
    private static final int CANONICAL_LIMIT = 128;
    private static final long WORK = 4_000_000;
    private static final long CHANGE_BYTES = 1 << 20;
    private static final double STEP = .125;
    private static final Revision SOURCE = new Revision(30, 1);
    private static final Revision EXECUTION = new Revision(5, 1);

    private GroundSessionContract() {}

    public static void main(String[] args) throws Exception {
        var planner = GroundPlanner.load(Path.of(args[0]));
        if (args.length == 2 && args[1].equals("profile")) {
            profileRefusals(planner);
            System.out.println("PASS Java Ground session profile refusals");
            return;
        }
        for (var strategy : IncrementalStrategy.values()) {
            repairAndStop(planner, strategy, false);
            arrival(planner, strategy, false);
            repairAndStop(planner, strategy, true);
            arrival(planner, strategy, true);
        }
        profileRefusals(planner);
        System.out.println("PASS Java Ground LPA*, D* Lite and D* repair, snapshot lifetimes and pending receipt");
    }

    private static Input input() {
        var base = GroundContract.request(12, 1024, WORK);
        var limits = base.limits();
        var bounded = new Limits(limits.work(), limits.inputBytes(), limits.meshTemporaryBytes(),
            limits.meshRetainedBytes(), limits.meshCells(), CANONICAL_LIMIT, limits.sourceBytes(),
            limits.searchStates(), limits.queueEntries(), limits.searchBytes(), limits.pathBytes(),
            limits.checkBytes(), limits.sequencePhases(), limits.sequenceScratchBytes(),
            limits.sequenceBytes(), limits.samplingBytes(), limits.movementChoices());
        var ground = new GroundRequest(base.world(), base.request(), base.body(), base.mesh(),
            base.gravity(), base.start(), base.goal(), base.moves(), base.settings(), bounded);
        return new Input(ground, SOURCE, graph(1), 1 << 20, CANONICAL_LIMIT);
    }

    private static Revision graph(long revision) {
        return new Revision(40, revision);
    }

    private static Revision world(long revision) {
        return new Revision(1, revision);
    }

    private static Change change(Revision source, long from, long to, long work, long bytes) {
        return new Change(source, graph(from), graph(to), new Revision(2, to), world(to), work, bytes);
    }

    private static void repairAndStop(GroundPlanner planner, IncrementalStrategy strategy, boolean resolved) throws Exception {
        var input = input();
        var request = input.ground();
        var initial = new GroundContract.Host(.5);
        var blocked = new GroundContract.Host(1);
        var reopened = new GroundContract.Host(.5);
        var current = new AtomicReference<>(new GroundContract.Host(.5));
        var session = open(planner, input, strategy, resolved, null, initial,
            (body, phase, bounds, available) -> current.get().validate(body, phase, bounds, available));
        int[] failedCalls = {0};
        int validationsAtClose;
        try (session) {
            var prepared = finish(session, Status.READY);
            anchors(session, input);
            int initialCalls = initial.validations();
            require(initialCalls > 0 && current.get().validations() > 0,
                    "initial search uses the snapshot and preparation checks the live world");
            verifyOwnerThread(session, resolved);
            var range = session.canonicalRange().orElseThrow();
            require(range.source().equals(prepared.source()) && range.states() > 2
                && range.states() <= CANONICAL_LIMIT && session.report().equals(prepared),
                "canonical Ground range is source-qualified and leaves work untouched");
            var ids = new long[Math.toIntExact(range.states())];
            // Complete conservative superset from the actual provider table.
            for (int index = 0; index < ids.length; index++) {
                ids[index] = index;
            }
            var changedSource = session.repair(change(new Revision(30, 2), 1, 2, WORK, CHANGE_BYTES),
                ids, blocked::validate);
            require(changedSource.status() == Status.UNSUPPORTED
                && changedSource.disposition() == NavigationSession.Disposition.RESTART_REQUIRED
                && !changedSource.committed(), "new canonical source requires restart");
            requireRefused(session.repair(change(SOURCE, 2, 3, WORK, CHANGE_BYTES), ids, blocked::validate),
                Status.STALE, prepared);
            requireRefused(session.repair(change(SOURCE, 1, 2, WORK, 1), ids, blocked::validate),
                Status.MEMORY_LIMIT, prepared);
            requireRefused(session.repair(change(SOURCE, 1, 2, 0, CHANGE_BYTES), ids, blocked::validate),
                Status.WORK_LIMIT, prepared);
            require(blocked.validations() == 0 && initial.validations() == initialCalls,
                    "refusal never enters the offered snapshot");

            var driver = new ExecutionDriver(request.body(), request.world(), request.start());
            var admission = session.admit(EXECUTION, WORK);
            require(admission.status() == Status.READY && admission.committed()
                && admission.execution().orElseThrow().work() == 0, "separate execution grant");
            var begin = session.propose(driver.current, STEP).command().orElseThrow();
            require(begin.kind() == CommandKind.BEGIN, "begin effect");
            session.acknowledge(driver.apply(begin, null));
            var proposal = session.propose(driver.current, STEP);
            var advance = proposal.command().orElseThrow();
            var applied = driver.apply(advance, references(session, advance));
            long executionWork = proposal.report().work();

            var repair = session.repair(change(SOURCE, 1, 2, WORK, CHANGE_BYTES), ids, blocked::validate);
            require(repair.committed() && repair.status() == Status.READY
                && repair.disposition() == NavigationSession.Disposition.ACCEPTED
                && repair.session().episode() > prepared.episode() && repair.work() > 0
                && repair.session().snapshotWorld().equals(world(2))
                && repair.session().liveWorld().equals(world(1)), "repair adopts only the snapshot");
            current.set(new GroundContract.Host(1));
            require(session.publishWorld(world(2)) == Status.READY
                && session.publishWorld(world(1)) == Status.STALE, "explicit live revision");
            finish(session, Status.NO_PATH);
            require(session.phase(0).isEmpty() && session.canonicalRange().orElseThrow().equals(range),
                "blocked route has no phases but preserves the source range");
            require(initial.validations() == initialCalls && blocked.validations() > 0 &&
                        current.get().validations() == 0,
                    "replanning uses only the newly adopted blocked snapshot");

            driver.revise();
            stopAfterRepair(session, driver, applied, executionWork);

            int blockedCalls = blocked.validations();
            current.set(new GroundContract.Host(.5));
            require(session.publishWorld(world(3)) == Status.READY, "new live epoch");
            require(session.repair(change(SOURCE, 2, 3, WORK, CHANGE_BYTES), ids, reopened::validate)
                .committed(), "reopen after blocked episode");
            var restored = finish(session, Status.READY);
            anchors(session, input);
            require(restored.graph().equals(graph(3)) &&
                        restored.request().equals(new Revision(2, 3)) &&
                        blocked.validations() == blockedCalls && reopened.validations() > 0 &&
                        current.get().validations() > 0,
                    "same anchors with only the new search snapshot and live preparation");
            int reopenedCalls = reopened.validations();
            var marker = new IllegalStateException("snapshot validation failed");
            var failed = session.repair(
                change(SOURCE, 3, 4, WORK, CHANGE_BYTES), ids, (body, phase, bounds, available) -> {
                    ++failedCalls[0];
                    try {
                        session.close();
                        throw new AssertionError("closed from a validation callback");
                    } catch (IllegalStateException expected) {
                        throw marker;
                    }
                });
            require(failed.committed(), "failing snapshot adopted before advance");
            try {
                finish(session, Status.CALLBACK_FAILURE);
                throw new AssertionError("Callback cause was not preserved");
            } catch (PlanningException error) {
                require(error.getCause() == marker && error.report().status() == Status.CALLBACK_FAILURE,
                    "native error with original Java cause");
            }
            require(reopened.validations() == reopenedCalls && failedCalls[0] > 0 &&
                        session.report().snapshotWorld().equals(world(4)),
                    "terminal episode retains the new revision");
            validationsAtClose = failedCalls[0];
        }
        session.close();
        try {
            session.report();
            throw new AssertionError("Closed session remained readable");
        } catch (IllegalStateException expected) {
            // The common owner rejects use after close.
        }
        require(failedCalls[0] == validationsAtClose, "closure never reenters the host");
    }

    private static void stopAfterRepair(GroundSession session, ExecutionDriver driver, Receipt applied,
                                        long executionWork) {
        var wait = session.propose(driver.current, STEP);
        require(wait.command().isEmpty() && wait.report().pendingSequence() == applied.sequence()
            && wait.report().work() == executionWork, "repair preserves pending key and execution grant");
        require(session.samplePending(applied.sequence(), world(1), ExecutionDriver.SAMPLE_WORK).status()
            == Status.STALE, "old command references cannot drive the newer world");
        var unknown = new Receipt(applied.execution(), applied.sequence(), Disposition.UNKNOWN,
            Issue.NONE, Status.READY, Optional.empty());
        require(session.acknowledge(unknown).authority() == Authority.UNKNOWN, "unknown authority retained");
        var before = session.report();
        try {
            session.close();
            throw new AssertionError("Closed with an uncertain effect");
        } catch (PlanningException error) {
            require(error.report().status() == Status.AUTHORITY_UNRESOLVED &&
                        session.report().equals(before),
                    "refused close retains callbacks");
        }
        var replacement = session.admit(new Revision(5, 2), WORK);
        require(replacement.status() == Status.AUTHORITY_UNRESOLVED && !replacement.committed()
            && replacement.execution().orElseThrow().pendingSequence() == applied.sequence(),
            "repair cannot replace unresolved authority");
        require(session.requestInterruption().interruptionRequested(), "stop is deferred until receipt");
        require(session.acknowledge(applied).authority() == Authority.OWNED && driver.effects == 2,
            "accepted old receipt without replay");
        var stop = session.propose(driver.current, STEP).command().orElseThrow();
        require(stop.kind() == CommandKind.INTERRUPT, "stop under current revision");
        var stopped = session.acknowledge(driver.apply(stop, null));
        require(stopped.phase() == Phase.INTERRUPTED && stopped.authority() == Authority.FREE
            && stopped.arrival().isEmpty() && driver.current.state().velocity().equals(new Vec3(0, 0, 0))
            && driver.effects == 3, "braking is observed and releases authority");
    }

    private static void arrival(GroundPlanner planner, IncrementalStrategy strategy, boolean resolved) {
        var input = input();
        var request = input.ground();
        var world = new GroundContract.Host(.5);
        var smoothing = new PlanSmoothing.Settings(List.of(PlanSmoothing.Strategy.HOST),
            new PlanSmoothing.Limits(1, 1024, 8, 4, 1, 0, 1 << 18, 1 << 18), Optional.empty());
        try (var session = open(planner, input, strategy, resolved, strategy == IncrementalStrategy.D_STAR_LITE ? smoothing : null,
            world, world::validate)) {
            finish(session, Status.READY);
            if (strategy == IncrementalStrategy.D_STAR_LITE) {
                var current = session.smoothingRevision().orElseThrow();
                var sequence = current.sequence();
                var options = new PlanSmoothing.Input(sequence, new Revision(8, 1),
                    new Revision(sequence.identity(), sequence.revision() + 1),
                    List.of(0L), List.of(), false, WORK, 1024);
                var result = session.smooth(current.episode(), options, (pass, available) -> {
                    var info = pass.inspect();
                    require(info.status() == Status.READY && info.phases() == 1, "single Ground phase");
                    return new SmoothingPass.Result(pass.keep(), 1);
                });
                require(result.committed() && result.completedPasses() == 1, "Ground accepts a standalone host pass");
            }
            var admission = session.admit(EXECUTION, WORK);
            require(admission.committed() && admission.status() == Status.READY, "admit fresh body");
            var driver = new ExecutionDriver(request.body(), request.world(), request.start());
            var execution = admission.execution().orElseThrow();
            for (int tick = 0; tick < 32 && execution.phase() != Phase.COMPLETED; tick++) {
                var command = session.propose(driver.current, STEP).command().orElseThrow();
                execution = session.acknowledge(driver.apply(command, references(session, command)));
            }
            require(execution.phase() == Phase.COMPLETED && execution.authority() == Authority.FREE
                && execution.arrival().orElseThrow().equals(driver.current)
                && driver.current.state().equals(request.goal()), "exact observed arrival");
            if (strategy != IncrementalStrategy.LPA_STAR) {
                long[] states = new long[2];
                var path = session.copyPath(states, 1 << 20);
                require(path.status() == Status.READY && path.states() == 2, "canonical arrival path");
                var next = new Revision(path.request().identity(), path.request().revision() + 1);
                var moved = session.reanchor(new Departure(path.source(), path.graph(), path.request(),
                    next, states[1], WORK));
                require(moved.committed() && finish(session, Status.READY).plan().phases() == 0,
                    "start moves to the already observed goal");
                require(session.admit(new Revision(5, 2), WORK).committed(), "fresh execution at new start");
                var proposal = session.propose(driver.current, STEP);
                require(proposal.command().isEmpty() && proposal.report().phase() == Phase.COMPLETED
                    && proposal.report().arrival().orElseThrow().equals(driver.current),
                    "moved Ground session confirms exact observation without another effect");
            }
        }
    }

    private static NavigationProfile.Builder profile(Input input) {
        var request = input.ground();
        var limits = request.limits();
        var settings = request.settings();
        return NavigationProfile.profile().routing(settings.strategy())
            .execution(new PreparationSettings(settings.positionError(), settings.velocityError(),
                settings.timeError(), settings.maximumStep()))
            .limits(new NavigationProfile.Limits(limits.searchStates(), limits.queueEntries(), limits.searchBytes(),
                limits.pathBytes(), limits.checkBytes(), limits.sequencePhases(), limits.sequenceScratchBytes(),
                limits.sequenceBytes(), limits.samplingBytes()))
            .movements(List.of(new NamedMove("surface", request.moves().getFirst(), OptionalDouble.empty())),
                List.of("surface"));
    }

    private static GroundNavigation.Request chain(GroundPlanner planner, NavigationProfile profile, Input input) {
        var request = input.ground();
        var settings = request.settings();
        var limits = request.limits();
        return new GroundNavigation(planner).agent(request.body()).usingProfile(profile,
            new GroundSource(settings.edgeSpacing(), settings.projectionDistance(), limits.sourceStates(), limits.sourceBytes()))
            .in(new GroundNavigation.World(request.world(), request.mesh(), request.gravity()))
            .from(request.start()).goal(request.goal());
    }

    private static GroundSession open(GroundPlanner planner, Input input, IncrementalStrategy strategy, boolean resolved,
                                      PlanSmoothing.Settings smoothing, GroundHost snapshot, MovementValidator live) {
        if (!resolved) {
            return smoothing == null ? planner.openSession(input, strategy, snapshot, live)
                : planner.openSessionWithSmoothing(input, strategy, snapshot, live, smoothing);
        }
        var builder = profile(input).repair(new RepairSettings(new Revision(12, 2), strategy,
            input.searchScratchBytes(), input.changedStates()));
        if (smoothing != null) {
            builder.smoothing(smoothing);
        }
        try (var profile = builder.resolve(new Revision(12, 1), new Revision(11, 1),
            new SetupLimits(4096, 4096, 1, 32, 8192, 8192))) {
            return chain(planner, profile, input).openSession(input.ground().request(),
                new SessionRevisions(input.source(), input.graph()), snapshot, live,
                AttemptLimits.from(input.ground().limits()));
        }
    }

    private static void profileRefusals(GroundPlanner planner) {
        var input = input();
        var world = new GroundContract.Host(.5);
        var revision = new Revision(12, 1);
        var catalogue = new Revision(11, 1);
        var setup = new SetupLimits(4096, 4096, 1, 32, 8192, 8192);
        long staticWork;
        try (var profile = profile(input).resolve(revision, catalogue, setup)) {
            staticWork = profile.setupWork();
            var request = chain(planner, profile, input);
            int samples = world.samples(), validations = world.validations();
            try (var unexpected = request.openSession(
                     input.ground().request(), new SessionRevisions(input.source(), input.graph()),
                     world, world::validate, AttemptLimits.from(input.ground().limits()))) {
                throw new AssertionError("Static-only profile opened a session");
            } catch (PlanningException error) {
                require(error.report().status() == Status.UNSUPPORTED && error.report().work() == 0 &&
                            world.samples() == samples && world.validations() == validations,
                        "missing repair policy fails before preparation: " + error.report());
            }
            try (var plan = request.open(input.ground().request(), world,
                                         AttemptLimits.from(input.ground().limits()))) {
                require(plan.report().status() == Status.PLANNING ||
                            plan.report().status() == Status.READY,
                        "static profile still opens through the shared chain");
            }
        }
        var repair = new RepairSettings(revision, IncrementalStrategy.LPA_STAR,
                                        input.searchScratchBytes(), input.changedStates());
        try (var unexpected = profile(input).repair(repair).resolve(revision, catalogue, setup)) {
            throw new AssertionError("Repair reused the static configuration revision");
        } catch (PlanningException error) {
            require(error.report().status() == Status.INVALID,
                    "distinct configuration revisions are required");
        }
        var validRepair = new RepairSettings(new Revision(12, 2), IncrementalStrategy.LPA_STAR,
                                             input.searchScratchBytes(), input.changedStates());
        try (var builder = profile(input).repair(validRepair)) {
            try (var unexpected = builder.resolve(revision, catalogue,
                                                  new SetupLimits(staticWork, setup.inputBytes(),
                                                                  setup.entries(), setup.keyBytes(),
                                                                  setup.catalogueBytes(),
                                                                  setup.selectionBytes()))) {
                throw new AssertionError("Repair configuration bypassed the setup grant");
            } catch (PlanningException error) {
                require(error.report().status() == Status.WORK_LIMIT &&
                            error.report().work() <= staticWork,
                        "both configurations share the setup grant");
            }
            try (var unexpected = builder.resolve(revision, catalogue, setup)) {
                throw new AssertionError("Failed terminal left the consumed builder reusable");
            } catch (IllegalStateException error) {
                require(!(error instanceof PlanningException),
                        "closed builder refuses before native work");
            }
        }
        try (var builder = profile(input).repair(validRepair);
             var profile = builder.resolve(revision, catalogue, setup)) {
            var chain = chain(planner, profile, input);
            var limits = AttemptLimits.from(input.ground().limits());
            int samples = world.samples();
            try (var unexpected = chain.openSession(
                     input.ground().request(), new SessionRevisions(input.source(), input.graph()),
                     world, world::validate,
                     new AttemptLimits(0, limits.inputBytes(), limits.meshTemporaryBytes(),
                                       limits.meshRetainedBytes(), limits.meshCells()))) {
                throw new AssertionError("Opened incremental session with no work");
            } catch (PlanningException error) {
                require(error.report().status() == Status.WORK_LIMIT && world.samples() == samples,
                        "attempt grant applies before sampling");
            }
            try (var plan = chain.open(input.ground().request(), world, limits)) {
                require(plan.report().status() == Status.PLANNING ||
                            plan.report().status() == Status.READY,
                        "repair configuration preserves static routing on the same profile");
            }
        }
    }

    private static References references(GroundSession session, Command command) {
        if (command.kind() != CommandKind.ADVANCE) {
            return null;
        }
        var sampled = session.samplePending(command.sequence(), command.before().source(), ExecutionDriver.SAMPLE_WORK);
        require(sampled.status() == Status.READY && sampled.work() > 0, "bounded execution references");
        return sampled.references().orElseThrow();
    }

    private static NavigationSession.Report finish(GroundSession session, Status expected) {
        var report = session.report();
        for (int step = 0; step < 128 && report.plan().status() == Status.PLANNING; step++) {
            report = session.advance(64);
        }
        require(report.plan().status() == expected, "expected " + expected + " got " + report);
        return report;
    }

    private static void anchors(GroundSession session, Input input) {
        var report = session.report().plan();
        require(session.phase(0).orElseThrow().initial().equals(input.ground().start())
            && session.phase(report.phases() - 1).orElseThrow().terminal().equals(input.ground().goal()),
            "exact canonical phase anchors");
    }

    private static void requireRefused(Repair repair, Status status, NavigationSession.Report before) {
        require(repair.status() == status && !repair.committed() && repair.session().equals(before),
            "refused repair preserves previous state and grant " + repair);
    }

    private static void verifyOwnerThread(GroundSession session, boolean resolved)
        throws InterruptedException {
        var failure = new AtomicReference<Throwable>();
        var other = new Thread(() -> {
            try {
                session.close();
            } catch (Throwable error) {
                failure.set(error);
            }
        });
        other.start();
        other.join();
        var problem = failure.get();
        if (resolved) {
            require(problem instanceof PlanningException error &&
                        error.report().status() == Status.WRONG_THREAD &&
                        error.getCause() instanceof WrongThreadException,
                    "resolved session rejects foreign closure with its planning status: " + problem);
        } else {
            require(problem instanceof WrongThreadException,
                    "direct session rejects foreign closure: " + problem);
        }
    }

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new AssertionError(message);
        }
    }
}

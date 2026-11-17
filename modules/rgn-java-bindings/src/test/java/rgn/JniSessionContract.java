// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.Arrays;
import java.util.List;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Vec3;
import rgn.internal.jni.navigation.context.NativeAgentRequest;
import rgn.internal.jni.navigation.context.NativeContext;
import rgn.internal.jni.navigation.plan.NativePlan;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.internal.jni.navigation.search.NativeChanges;
import rgn.internal.jni.navigation.search.NativeRegistries;
import rgn.internal.jni.navigation.session.NativeSession;
import rgn.internal.runtime.NativeLibrary;
import rgn.internal.navigation.AlgorithmKey;
import rgn.navigation.search.IncrementalStrategy;
import rgn.movement.MovementCoverage;
import rgn.movement.MovementDescription;
import rgn.movement.MovementModel;
import rgn.movement.MovementRefusal;
import rgn.movement.MovementStatus;
import rgn.movement.MovementTrajectory;
import rgn.movement.MovementWorld;
import rgn.movement.State;
import rgn.movement.EndpointSupport;
import rgn.navigation.profile.NavigationProfile.GroundSource;
import rgn.internal.jni.navigation.profile.NativeProfile.RepairSelection;
import rgn.navigation.search.IncrementalQuery.Disposition;
import rgn.navigation.search.SearchChanges;
import rgn.navigation.search.SearchSpace.Availability;
import rgn.navigation.search.SearchSpace.Context;
import rgn.navigation.source.MovementSource;
import rgn.support.Revision;
import rgn.support.Status;

/** Real native physical sessions and shared changes, including generated Ground/Volume graphs. */
public final class JniSessionContract {
    private static final long BYTES = 1 << 20, WORK = 1000000, BODY = Long.MIN_VALUE + 42,
                              MID = Long.MIN_VALUE + 15, GOAL = -1, ACTION = Long.MIN_VALUE + 71;
    private static final Revision SOURCE = new Revision(22, 1), GRAPH = new Revision(900, 1),
                                  REQUEST = new Revision(17, 1), WORLD = new Revision(7, 2);
    private static final NativeSession.Limits LIMITS = new NativeSession.Limits(WORK, BYTES, BYTES);
    private static final NativeSession.Revisions REVISIONS =
        new NativeSession.Revisions(SOURCE, GRAPH, REQUEST);
    private static final NativeSession.MutationLimits MUTATION =
        new NativeSession.MutationLimits(WORK, BYTES);
    private static final NativeChanges.Limits CHANGES =
        new NativeChanges.Limits(128, BYTES, BYTES, WORK, BYTES);
    private static final long[] IDS = {0, MID, GOAL};
    private static void require(boolean value, String detail) {
        if (!value)
            throw new AssertionError(detail);
    }
    private static void expect(Class<? extends Throwable> type, Runnable operation) {
        try {
            operation.run();
        } catch (Throwable error) {
            if (type.isInstance(error))
                return;
            throw error;
        }
        throw new AssertionError("Expected " + type.getSimpleName());
    }
    static final class Host extends JniMovementSourceContract.Host {
        int incomingCalls, presenceCalls;
        boolean noIncoming, absent;
        RuntimeException incomingError, presenceError;
        @Override
        public Presence presence(long id, Context context) {
            presenceCalls++;
            context.consume(1);
            if (presenceError != null)
                throw presenceError;
            return new Presence(Availability.READY,
                                !absent && (id == 0 || id == MID || id == GOAL));
        }
        @Override
        public Availability incoming(long id, Sink sink, Context context) {
            incomingCalls++;
            context.consume(1);
            if (incomingError != null)
                throw incomingError;
            if (noIncoming)
                return Availability.UNSUPPORTED;
            if (id == MID)
                sink.offer(transition(0));
            else if (id == GOAL)
                sink.offer(transition(MID));
            return Availability.READY;
        }
    }
    static final class World implements MovementWorld {
        Revision revision = WORLD;
        boolean blocked;
        RuntimeException error;
        RuntimeException metadataError;
        Runnable metadataCallback;
        Runnable callback;
        int calls;
        World() {}
        World(Revision revision, boolean blocked) {
            this.revision = revision;
            this.blocked = blocked;
        }
        @Override
        public Metadata metadata() {
            if (metadataError != null)
                throw metadataError;
            if (metadataCallback != null)
                metadataCallback.run();
            return new Metadata(revision, new Vec3(0, 0, 0));
        }
        @Override
        public Check validate(MovementModel.Candidate candidate, MovementTrajectory trajectory) {
            calls++;
            if (error != null)
                throw error;
            if (callback != null)
                callback.run();
            require(candidate.body() == BODY && trajectory.body() == BODY, "actual physical body");
            require(trajectory.sample(trajectory.duration() / 2).status() == Status.READY &&
                        trajectory.bounds(0, trajectory.duration()).status() == Status.READY,
                    "nested native physics");
            return new Check(blocked ? MovementStatus.REFUSED : MovementStatus.READY,
                             blocked ? MovementRefusal.COLLISION : MovementRefusal.NONE,
                             MovementCoverage.WHOLE_MOVEMENT, revision);
        }
    }
    static NativeSession.Report finish(NativeSession session) {
        var report = session.report();
        for (int slices = 0; report.status() == Status.PLANNING && slices < 32; slices++)
            report = session.advance(1024);
        require(report.status() != Status.PLANNING, "bounded fixture must settle: " + report);
        return report;
    }
    static final class Fixture implements AutoCloseable {
        final Host host;
        final NativeContext context;
        final NativeProfile profile;
        final NativeAgentRequest request;
        final World live = new World(), snapshot = new World();
        NativeSession session;
        Fixture(String strategy) { this(strategy, null); }
        Fixture(String strategy, NativeRegistries registries) {
            host = new Host();
            context = registries == null ? JniMovementSourceContract.context(host)
                                         : JniMovementSourceContract.context(host, registries);
            profile = JniMovementSourceContract.repairProfile(strategy);
            request = context.agent(BODY, BYTES)
                          .request()
                          .orElseThrow()
                          .usingProfile(profile)
                          .in(live)
                          .planning(snapshot)
                          .from(JniMovementSourceContract.state(0))
                          .goal(JniMovementSourceContract.state(2));
        }
        NativeSession.Build build() { return request.openSession(REVISIONS, LIMITS); }
        NativeSession open() { return open(LIMITS); }
        NativeSession open(NativeSession.Limits limits) {
            var result = request.openSession(REVISIONS, limits);
            require(result.session().isPresent(), "open session: " + result);
            session = result.session().orElseThrow();
            return session;
        }
        @Override
        public void close() {
            if (session != null)
                session.close();
            request.close();
            profile.close();
            context.close();
        }
    }
    private static NativeChanges changes(Revision from, Revision to, long[] ids) {
        var result = NativeChanges.create(from, to, ids, CHANGES);
        require(result.report().status() == Status.READY, "change creation " + result);
        return result.changes().orElseThrow();
    }
    private static void composition() {
        for (var strategy : List.of("rgn.lpastar", "rgn.dstarlite", "rgn.dstar")) {
            try (var fixture = new Fixture(strategy)) {
                var session = fixture.open();
                fixture.request.close();
                fixture.profile.close();
                fixture.context.close();
                var report = finish(session);
                require(report.status() == Status.READY,
                        "actual incremental physical solve " + strategy + report);
                var facts = report.snapshot().orElseThrow();
                require(facts.source().equals(SOURCE) && facts.search().graph().equals(GRAPH) &&
                            facts.search().search().revision().equals(REQUEST) &&
                            facts.initial() == 0 && facts.terminal() == GOAL,
                        "distinct request/source/graph and full uint64 IDs");
                require(facts.snapshotWorld().equals(WORLD) && facts.liveWorld().equals(WORLD),
                        "separate owned world stamps");
                require(fixture.host.presenceCalls > 0 && fixture.host.incomingCalls > 0 &&
                            fixture.live.calls > 0 && fixture.snapshot.calls > 0,
                        "real presence/incoming/planning/current physical consumers");
                var path = session.path(16, BYTES);
                require(path.status() == Status.READY && path.steps().size() == 3 &&
                            path.steps().getFirst().action().isEmpty() &&
                            path.steps().get(1).state() == MID &&
                            path.steps().get(1).action().orElseThrow() == ACTION &&
                            path.steps().get(2).action().orElseThrow() == 0,
                        "opaque IDs, root absence and action zero");
                expect(UnsupportedOperationException.class, () -> path.steps().clear());
                var sequence = session.sequence().orElseThrow();
                require(sequence.body() == BODY && sequence.phases() == 2 &&
                            session.phase(0).isPresent() && session.phase(2).isEmpty(),
                        "copied prepared sequence from same session");
                var ports = session.copySourcePorts(new long[0], 0);
                require(ports.status() == Status.READY && ports.ports() == 0,
                        "host source has no fabricated ports");
            }
        }
    }
    private static void contracts() {
        try (var fixture = new Fixture("rgn.lpastar")) {
            var session = fixture.open();
            require(finish(session).status() == Status.READY, "ready");
            var same = changes(GRAPH, new Revision(900, 2), IDS);
            try (same) {
                var refusal =
                    session.update(new World(), same, REQUEST, OptionalLong.empty(), MUTATION);
                require(!refusal.committed() && refusal.disposition() == Disposition.INVALID_UPDATE,
                        "same request cannot renew grant " + refusal);
                require(session.report().snapshot().orElseThrow().search().graph().equals(GRAPH),
                        "refused update leaves graph");
            }
            var reanchor = session.reanchor(MID, new Revision(17, 2), MUTATION);
            require(!reanchor.committed() && reanchor.disposition() == Disposition.REQUIRES_RESTART,
                    "LPA fixed start preserved " + reanchor);
        }
        for (var strategy : List.of("rgn.dstarlite", "rgn.dstar")) {
            try (var fixture = new Fixture(strategy)) {
                var session = fixture.open();
                require(finish(session).status() == Status.READY, "ready");
                var result = session.reanchor(MID, new Revision(17, 2), MUTATION);
                require(result.committed(), "moving start native strategy " + result);
                require(finish(session).status() == Status.READY &&
                            session.path(16, BYTES).steps().getFirst().state() == MID,
                        "reanchored path starts at actual canonical state");
            }
        }
        try (var fixture = new Fixture("rgn.lpastar")) {
            fixture.host.noIncoming = true;
            var report = finish(fixture.open());
            require(report.status() == Status.UNSUPPORTED,
                    "missing predecessor capability stays explicit " + report);
        }
        try (var fixture = new Fixture("rgn.lpastar")) {
            var plain = fixture.context.agent(BODY, BYTES)
                            .request()
                            .orElseThrow()
                            .usingProfile(fixture.profile)
                            .in(fixture.live)
                            .from(JniMovementSourceContract.state(0))
                            .goal(JniMovementSourceContract.state(2));
            try (plain) {
                var result = plain.openSession(REVISIONS, LIMITS);
                require(result.session().isEmpty(), "snapshot required");
            }
            var staticBuild =
                fixture.request.open(REQUEST, new NativePlan.Limits(WORK, BYTES, BYTES));
            require(staticBuild.plan().isEmpty() &&
                        staticBuild.report().status() == Status.UNSUPPORTED,
                    "static plan does not silently ignore planning snapshot");
        }
        var invalid = NativeChanges.create(GRAPH, GRAPH, IDS, CHANGES);
        require(invalid.changes().isEmpty() &&
                    invalid.report().phase() == SearchChanges.Phase.INVALID_REVISION,
                "invalid revision not repaired");
        try (var fixture = new Fixture("host.absent.repair")) {
            var result = fixture.request.openSession(REVISIONS, LIMITS);
            require(result.session().isEmpty() &&
                        result.creation() == NativeSession.Creation.UNKNOWN_STRATEGY &&
                        result.report().status() == Status.UNSUPPORTED,
                    "incremental creation enum preserved " + result);
        }
    }
    private static void ownership() throws InterruptedException {
        try (var fixture = new Fixture("rgn.lpastar")) {
            var session = fixture.open();
            fixture.snapshot.callback = () -> expect(IllegalStateException.class, session::close);
            require(finish(session).status() == Status.READY,
                    "reentrant close rejected without consuming owner");
            fixture.snapshot.callback = null;
            var failure = new AtomicReference<Throwable>();
            Thread.ofVirtual()
                .start(() -> {
                    try {
                        session.report();
                    } catch (Throwable error) {
                        failure.set(error);
                    }
                })
                .join();
            require(failure.get() instanceof WrongThreadException,
                    "actual owner Thread including virtual threads");
            session.close();
            expect(IllegalStateException.class, session::report);
        }
        var first = new IllegalStateException("incoming host cause");
        try (var fixture = new Fixture("rgn.lpastar")) {
            fixture.host.incomingError = first;
            var report = finish(fixture.open());
            require(report.status() == Status.CALLBACK_FAILURE &&
                        report.failure().orElseThrow() == first,
                    "original nested callback cause " + report);
            fixture.host.incomingError = null;
            try (var secondRequest = fixture.context.agent(BODY, BYTES)
                                         .request()
                                         .orElseThrow()
                                         .usingProfile(fixture.profile)
                                         .in(fixture.live)
                                         .planning(fixture.snapshot)
                                         .from(JniMovementSourceContract.state(0))
                                         .goal(JniMovementSourceContract.state(2));
                 var sister =
                     secondRequest.openSession(REVISIONS, LIMITS).session().orElseThrow()) {
                require(finish(sister).status() == Status.READY &&
                            sister.report().failure().isEmpty(),
                        "failed request does not poison shared source");
            }
            require(report.failure().orElseThrow() == first,
                    "copied failure survives sibling success");
        }
        try (var batch = changes(GRAPH, new Revision(900, 2), new long[] {GOAL, MID, 0, MID});
             var shared = batch.share(BYTES).changes().orElseThrow()) {
            require(batch.inspect().statistics().inputStates() == 4 &&
                        shared.inspect().statistics().changedStates() == 3,
                    "native sorted unique shared payload");
            batch.close();
            require(Arrays.equals(shared.states(0, 3, 3, 24).states(), IDS),
                    "unsigned native IDs retained after original close");
        }
        try (var fixture = new Fixture("rgn.lpastar")) {
            var firstSession = fixture.open();
            var sisterLive = new World();
            try (var request = fixture.context.agent(BODY, BYTES)
                                   .request()
                                   .orElseThrow()
                                   .usingProfile(fixture.profile)
                                   .in(sisterLive)
                                   .planning(fixture.snapshot)
                                   .from(JniMovementSourceContract.state(0))
                                   .goal(JniMovementSourceContract.state(2));
                 var sister = request.openSession(REVISIONS, LIMITS).session().orElseThrow()) {
                require(finish(firstSession).status() == Status.READY &&
                            finish(sister).status() == Status.READY,
                        "isolated sessions on one shared native context/source");
                fixture.live.revision = sisterLive.revision = new Revision(7, 3);
                var snapshot = new World(sisterLive.revision, true);
                try (var batch = changes(GRAPH, new Revision(900, 2), IDS);
                     var shared = batch.share(BYTES).changes().orElseThrow()) {
                    require(firstSession
                                    .update(snapshot, batch, new Revision(17, 2),
                                            OptionalLong.empty(), MUTATION)
                                    .committed() &&
                                sister
                                    .update(snapshot, shared, new Revision(17, 2),
                                            OptionalLong.empty(), MUTATION)
                                    .committed(),
                            "same immutable native delta captured by two sessions");
                }
                require(finish(firstSession).status() == Status.NO_PATH &&
                            finish(sister).status() == Status.NO_PATH,
                        "shared changes survive all Java batch facades");
                firstSession.cancel();
                require(sister.report().status() == Status.NO_PATH,
                        "cancel does not mutate sibling session/grant");
            }
        }
        try (var fixture = new Fixture("rgn.lpastar")) {
            var session = fixture.open();
            require(finish(session).status() == Status.READY, "ready");
            fixture.live.revision = new Revision(7, 3);
            var snapshot = new World(fixture.live.revision, false);
            try (var batch = changes(GRAPH, new Revision(900, 2), IDS)) {
                var result = session.update(snapshot, batch, new Revision(17, 2),
                                            OptionalLong.empty(), MUTATION);
                require(result.committed(), "grant transferred before subsequent preparation");
            }
            var error = new IllegalStateException("after committed repair");
            snapshot.error = error;
            var report = finish(session);
            require(
                report.status() == Status.CALLBACK_FAILURE &&
                    report.failure().orElseThrow() == error &&
                    report.snapshot().orElseThrow().search().graph().equals(new Revision(900, 2)) &&
                    report.snapshot().orElseThrow().snapshotWorld().equals(snapshot.revision),
                "committed graph/world/grant survive later failure without rollback " + report);
        }
    }
    private static void resources() {
        var controls = NativeSession.controls();
        try (var fixture = new Fixture("rgn.lpastar")) {
            var refused = fixture.request.openSession(
                REVISIONS, new NativeSession.Limits(WORK, BYTES, controls.handleBytes() - 1));
            require(refused.session().isEmpty() && refused.report().status() == Status.MEMORY_LIMIT,
                    "handle preflight");
            var session =
                fixture.open(new NativeSession.Limits(WORK, BYTES, controls.handleBytes()));
            require(finish(session).status() == Status.READY, "exact handle control");
            var before = session.report();
            var path = session.path(0, 0);
            require(path.status() == Status.MEMORY_LIMIT && path.steps().isEmpty() &&
                        path.report().status() == Status.READY &&
                        path.report().work() == before.work(),
                    "path preflight does not replace planning grant or phase");
            try (var batch = changes(GRAPH, new Revision(900, 2), IDS)) {
                var mutation = session.update(
                    new World(), batch, new Revision(17, 2), OptionalLong.empty(),
                    new NativeSession.MutationLimits(WORK, controls.updateBytes() - 1));
                require(!mutation.committed() && mutation.status() == Status.MEMORY_LIMIT &&
                            mutation.current().status() == Status.READY &&
                            mutation.current().work() == before.work(),
                        "refusal leaves current grant intact");
                var emptyGrant =
                    session.update(new World(), batch, new Revision(17, 2), OptionalLong.empty(),
                                   new NativeSession.MutationLimits(0, controls.updateBytes()));
                require(!emptyGrant.committed() && emptyGrant.status() == Status.WORK_LIMIT &&
                            emptyGrant.current().status() == Status.READY &&
                            emptyGrant.current().work() == before.work(),
                        "short replacement grant never replaces active grant " + emptyGrant);
            }
            require(session.cancel().status() == Status.CANCELLED, "native cancel");
            require(session.path(0, 0).status() == Status.CANCELLED,
                    "terminal copy is not reported as planning");
        }
        try (var fixture = new Fixture("rgn.lpastar")) {
            // The solver allocates lazily when advanced, not at owner creation.
            var session = fixture.open(new NativeSession.Limits(WORK, 0, BYTES));
            var report = finish(session);
            require(report.status() == Status.MEMORY_LIMIT && report.peakBytes() == 0,
                    "aggregate PMR cap at first real allocation " + report);
        }
        try (var context = JniContextContract.context(); var profile = generatedProfile(false);
             var request = context.agent(BODY, BYTES)
                               .request()
                               .orElseThrow()
                               .usingProfile(profile)
                               .in(new World())
                               .planning(new World())
                               .from(JniMovementSourceContract.state(0))
                               .goal(JniMovementSourceContract.state(2))) {
            var result = request.openSession(
                new NativeSession.Revisions(new Revision(800, 1), GRAPH, REQUEST),
                new NativeSession.Limits(WORK, 0, BYTES));
            require(result.session().isEmpty() && result.report().status() == Status.MEMORY_LIMIT &&
                        result.report().peakBytes() == 0,
                    "generated source allocates during opening " + result);
        }
        var noInput = NativeChanges.create(GRAPH, new Revision(900, 2), IDS,
                                           new NativeChanges.Limits(3, 0, BYTES, WORK, BYTES));
        require(noInput.changes().isEmpty() && noInput.report().status() == Status.MEMORY_LIMIT &&
                    noInput.report().phase() == SearchChanges.Phase.NOT_STARTED,
                "conversion refused before builder");
        var noWork = NativeChanges.create(GRAPH, new Revision(900, 2), IDS,
                                          new NativeChanges.Limits(3, BYTES, BYTES, 0, BYTES));
        require(noWork.changes().isEmpty() && noWork.report().status() == Status.WORK_LIMIT,
                "conversion credits");
        try (var batch = changes(GRAPH, new Revision(900, 2), IDS)) {
            require(batch.states(0, 3, 2, 24).status() == Status.WORK_LIMIT &&
                        batch.states(0, 3, 3, 23).status() == Status.MEMORY_LIMIT &&
                        batch.states(4, 0, 0, 0).status() == Status.INVALID,
                    "all-or-zero bounded inspection");
            try (var shared =
                     batch.share(batch.share(0).report().handleBytes()).changes().orElseThrow()) {
                require(shared.inspect().statistics().changedStates() == 3,
                        "exact shared handle cap");
            }
        }
    }
    private static void repair(NativeSession session, World live, long[] ids) {
        require(finish(session).status() == Status.READY, "initial ready");
        double initialCost = session.report().snapshot().orElseThrow().search().search().cost();
        for (int step = 0; step < 2; step++) {
            var from = new Revision(900, step + 1);
            var to = new Revision(900, step + 2);
            live.revision = new Revision(7, step + 3);
            var immutable = new World(live.revision, step == 0);
            try (var batch = changes(from, to, ids);
                 var shared = batch.share(BYTES).changes().orElseThrow()) {
                batch.close();
                var result = session.update(immutable, shared, new Revision(17, step + 2),
                                            OptionalLong.empty(), MUTATION);
                require(result.committed() && result.disposition() == Disposition.ACCEPTED,
                        "actual immutable graph update " + result);
            }
            var report = finish(session);
            require(report.status() == (step == 0 ? Status.NO_PATH : Status.READY),
                    "obstacle add/remove " + report);
            var facts = report.snapshot().orElseThrow();
            require(facts.search().graph().equals(to) && facts.search().episode() == step + 2 &&
                        facts.snapshotWorld().equals(live.revision) &&
                        facts.liveWorld().equals(live.revision),
                    "committed native episode and world owners");
            if (step == 1)
                require(facts.search().search().cost() == initialCost,
                        "repaired optimum equals original unchanged geometry");
        }
    }
    static NativeProfile generatedProfile(boolean ground) {
        var description = JniModelOwnersContract.description(false);
        if (ground)
            description = new MovementDescription(
                description.maximumSpeed(), description.maximumAcceleration(),
                description.maximumRange(), description.maximumDuration(),
                description.costPerSecond(), description.fixedCost(), description.priority(),
                description.metric(), description.contact(), EndpointSupport.REQUIRED,
                description.maximumControlAcceleration(), description.poseFromWorld(),
                description.transfer());
        return JniContextContract.profile(
            "rgn.astar", description,
            Optional.of(new RepairSelection(AlgorithmKey.of(IncrementalStrategy.LPA_STAR), BYTES,
                                            128, new Revision(14, 1))));
    }
    private static void consumers() {
        try (var fixture = new Fixture("rgn.lpastar")) {
            repair(fixture.open(), fixture.live, IDS);
        }
        for (boolean ground : List.of(false, true)) {
            try (var registries = NativeRegistries.integrated(BYTES).registries().orElseThrow();
                 var mesh = JniGroundContract.imported();
                 var context = ground ? NativeContext
                                            .ground(mesh, new JniGroundContract.Sampler(),
                                                    new NativeContext.GroundSetup(
                                                        new GroundSource(100, 1, 64, BYTES), BYTES),
                                                    registries,
                                                    new NativeContext.Limits(16, 16, 16, BYTES,
                                                                             BYTES, WORK, BYTES))
                                            .context()
                                            .orElseThrow()
                                      : JniContextContract.context();
                 var profile = generatedProfile(ground);
                 var request = context.agent(BODY, BYTES).request().orElseThrow()) {
                var live = new World();
                var snapshot = new World();
                var start =
                    ground ? new State(new Vec3(1, 0, 1), new Vec3(1, 0, 0), OptionalLong.of(1), 8)
                           : JniMovementSourceContract.state(0);
                var goal =
                    ground ? new State(new Vec3(3, 0, 3), new Vec3(1, 0, 0), OptionalLong.of(1), 8)
                           : JniMovementSourceContract.state(2);
                request.usingProfile(profile).in(live).planning(snapshot).from(start).goal(goal);
                var opened = request.openSession(
                    new NativeSession.Revisions(new Revision(800, 1), GRAPH, REQUEST), LIMITS);
                require(opened.session().isPresent(), "generated session " + ground + opened);
                try (var session = opened.session().orElseThrow()) {
                    var report = finish(session);
                    require(report.status() == Status.READY, "generated ready " + ground + report);
                    var range = report.snapshot().orElseThrow().canonicalStates();
                    require(ground == range.isPresent(),
                            "only Ground advertises a dense canonical range");
                    // This Volume fixture owns two exact anchors and one variant
                    // of one free root: IDs 0,1,2 under volume_movement.h. This
                    // does not infer a dense range for general Volume graphs.
                    var count = ground ? range.orElseThrow() : 3;
                    require(count > 0 && count <= 128, "fixture complete incident-state delta");
                    long[] ids = new long[(int)count];
                    for (int i = 0; i < count; i++)
                        ids[i] = i;
                    repair(session, live, ids);
                }
            }
        }
    }
    public static void main(String[] args) throws Exception {
        NativeLibrary.load(Path.of(args[0]));
        switch (args[1]) {
        case "composition" -> composition();
        case "contracts" -> contracts();
        case "ownership" -> ownership();
        case "resources" -> resources();
        case "consumers" -> consumers();
        default -> throw new IllegalArgumentException(args[1]);
        }
        System.out.println("JNI session " + args[1] + " passed");
    }
}

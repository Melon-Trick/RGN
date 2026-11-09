// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import com.destroystokyo.paper.event.server.ServerTickEndEvent;
import com.destroystokyo.paper.event.server.ServerTickStartEvent;
import java.io.IOException;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.logging.Level;
import org.bukkit.Bukkit;
import org.bukkit.Material;
import org.bukkit.World;
import org.bukkit.entity.ArmorStand;
import org.bukkit.event.EventHandler;
import org.bukkit.event.Listener;
import org.bukkit.util.BoundingBox;
import rgn.coordination.GroupStart.Member;
import rgn.coordination.GroupStart;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.minecraft.probe.TickJourney.Prepared;
import rgn.minecraft.probe.TickJourney.Reading;
import rgn.motion.avoidance.AvoidanceSnapshot.Actor;
import rgn.motion.avoidance.AvoidanceSnapshot.Metadata;
import rgn.motion.avoidance.AvoidanceSnapshot.Separation;
import rgn.motion.avoidance.AvoidanceSnapshot;
import rgn.motion.avoidance.AvoidanceTrace.Trace;
import rgn.motion.avoidance.AvoidanceTrace;
import rgn.motion.avoidance.SeparationProof.BoundsResult;
import rgn.motion.avoidance.SeparationProof.Limits;
import rgn.motion.avoidance.SeparationProof.ProofEpoch;
import rgn.motion.avoidance.SeparationProof.ProofLimits;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.movement.preparation.MovementPreparation;
import rgn.movement.preparation.MovementSequenceRequest;
import rgn.movement.preparation.PreparationLimits;
import rgn.movement.preparation.PreparationSettings;
import rgn.navigation.NavigationPlan;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.Event;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.support.Revision;
import rgn.support.Status;
import static rgn.minecraft.probe.Fixture.POSITION_ERROR;
import static rgn.minecraft.probe.Fixture.REGION;
import static rgn.minecraft.probe.Fixture.STOP_ERROR;
import static rgn.minecraft.probe.Fixture.VELOCITY_ERROR;
import static rgn.minecraft.probe.Fixture.ZERO;
import static rgn.minecraft.probe.TickJourney.horizontal;
import static rgn.minecraft.probe.TickJourney.length;
import static rgn.minecraft.probe.TickJourney.subtract;

/** Real server fixture. Its force-loaded arena and tick listener own the two bodies. */
final class PaperGroupProbe implements Listener {
    private enum Scenario {
        GROUP_ARRIVAL, GROUP_CROSSING, GROUP_NEIGHBOR, GROUP_STALE, GROUP_QUOTA,
        GROUP_BRAKE, GROUP_BRAKE_HOLD, GROUP_BRAKE_REFUSALS, GROUP_EXTERNAL_PASS,
        GROUP_EXTERNAL_MOVING, GROUP_EXTERNAL_CONFLICT, GROUP_EXTERNAL_UNBOUNDED;

        boolean externalTrace() {
            return this == GROUP_EXTERNAL_PASS || mobileExternal();
        }

        boolean mobileExternal() {
            return this == GROUP_EXTERNAL_MOVING || this == GROUP_EXTERNAL_CONFLICT
                || this == GROUP_EXTERNAL_UNBOUNDED;
        }
    }

    private static final Scenario[] CASES = Scenario.values();
    private static final Material SOLID = Material.STONE;
    // The direct six-block cubic uses twice the single-leg fixture time so
    // its derivative control hull stays within the same declared speed limit.
    private static final int DURATION = 2 * Fixture.DURATION;
    // The native query adds one self radius and two peer radii to reach
    // each peer's observed box. Cover all intersected chunks, not only the floor.
    private static final Bounds COVERAGE = new Bounds(new Vec3(-3, 73, -3), new Vec3(18, 87, 18));
    private static final Separation SEPARATION = new Separation(DURATION, 0, 2.125, .125);
    private static final Vec3 EXTERNAL_START = new Vec3(13.5, 80, 12.5);
    private static final Vec3 MOBILE_START = new Vec3(13.5, 80, 11.5);
    private static final Vec3 CONFLICT_START = new Vec3(7.75, 80, 5.5);
    private static final Vec3 MOBILE_DELTA = new Vec3(0, 0, 1.0 / 256);
    private static final Vec3 CONFLICT_DELTA = new Vec3(-1.0 / 16, 0, 0);
    private static final Vec3 UNBOUNDED_DELTA = new Vec3(0, 0, .25);
    private static final Separation EXTERNAL_STEP = new Separation(1,
        Fixture.motion(DURATION).speed() + 2 * POSITION_ERROR, SEPARATION.maximumActorRadius(), SEPARATION.clearance());
    private static final Limits PROOF = new Limits(65536, 1 << 18, 3, 2, 2, 3, 16);
    private static final Limits EXHAUSTED = new Limits(1, 1 << 18, 3, 2, 2, 3, 16);
    private static final AvoidanceSnapshot.Projection TRACE_PROJECTION =
        new AvoidanceSnapshot.Projection(new Vec3(1, 0, 0), 0, 0, 0);
    private static final AvoidanceSnapshot.Limits TRACE_SNAPSHOT = new AvoidanceSnapshot.Limits(
        PROOF.work(), PROOF.maximumBytes(), PROOF.maximumActors(), PROOF.maximumLeafActors(), PROOF.maximumBytes());
    private static final ProofLimits TRACE_PROOF =
        new ProofLimits(PROOF.work(), PROOF.maximumBytes(), 1, PROOF.maximumNeighbors(), PROOF.maximumSubdivision());
    private static final int SETTLE_TICKS = 20;
    private static final int BRAKE_AT = 100, BRAKE_TICKS = 8, HOLD_TICKS = 2;
    private static final int REFUSAL_AT = 160, OBSTRUCTED_BRAKE_TICKS = 160;

    private final PaperProbe plugin;
    private final MovementPreparation planner;
    private final World world;
    private final List<Chunk> forced = new ArrayList<>();
    private List<PaperBody> bodies;
    private PaperBody outsider;
    private PaperExternalMotion externalMotion;
    private PaperExternalMotion.Step externalStep;
    private RefusedTick externalRefusal;
    private List<NavigationPlan> plans;
    private List<TickJourney> journeys;
    private PaperGroupBrake brake;
    private String refusalEvidence;
    private int scenario;
    private int setupTick;
    private double minimumGap;
    private long externalProofs;
    private long externalSnapshots, externalBuildWork, externalBuildPeak;
    private long externalProofWork;
    private double externalTravel;
    private boolean done;

    private record Chunk(int x, int z) {}
    private record RefusedTick(int tick, List<Reading> bodies, String evidence) {}
    private record StepProof(Status first, Status second) {
        boolean ready() {
            return first == Status.READY && second == Status.READY;
        }
    }

    PaperGroupProbe(PaperProbe plugin) throws IOException {
        this.plugin = plugin;
        this.planner = MovementPreparation.load(Path.of(System.getProperty("rgn.minecraft.native")));
        this.world = Bukkit.getWorlds().getFirst();
        PaperProbe.requireMiscActivation(world);
        require(world.getPlayers().isEmpty(), "group arena requires an empty server");
        for (int x = chunk(COVERAGE.minimum().x()); x <= chunk(COVERAGE.maximum().x()); ++x) {
            for (int z = chunk(COVERAGE.minimum().z()); z <= chunk(COVERAGE.maximum().z()); ++z) {
                if (!world.isChunkForceLoaded(x, z)) {
                    world.setChunkForceLoaded(x, z, true);
                    forced.add(new Chunk(x, z));
                }
            }
        }
        plugin.getServer().getPluginManager().registerEvents(this, plugin);
    }

    @EventHandler
    public void start(ServerTickStartEvent event) {
        if (done) {
            return;
        }
        try {
            require(Bukkit.isPrimaryThread(), "group start outside server thread");
            int tick = event.getTickNumber();
            if (bodies == null) {
                setup(tick);
                return;
            }
            if (journeys == null && !begin(tick)) {
                return;
            }
            if (brake == null) {
                var time = journeys.getFirst().observed().time();
                if (time == BRAKE_AT && (currentCase() == Scenario.GROUP_BRAKE
                    || currentCase() == Scenario.GROUP_BRAKE_HOLD)) {
                    beginBraking(tick);
                } else if (time == REFUSAL_AT && currentCase() == Scenario.GROUP_BRAKE_REFUSALS) {
                    checkBrakingRefusals();
                }
            }
            if (brake != null) {
                require(completeInventory(), "braking actor inventory changed");
                if (brake.start(tick)) {
                    finishBraking();
                }
                return;
            }
            publishTick(tick);
        } catch (RuntimeException | Error error) {
            fail(error);
        }
    }

    @EventHandler
    public void end(ServerTickEndEvent event) {
        if (done || journeys == null || externalRefusal == null && !journeys.getFirst().awaitingTick()) {
            return;
        }
        try {
            require(Bukkit.isPrimaryThread(), "group receipt outside server thread");
            if (externalStep != null) {
                externalTravel += externalMotion.observe(externalStep);
                externalStep = null;
            }
            if (externalRefusal != null) {
                finishExternalRefusal(event.getTickNumber());
                return;
            }
            if (brake != null) {
                var finished = brake.end(event.getTickNumber());
                observeGap();
                if (finished) {
                    finishBraking();
                }
                return;
            }
            var first = journeys.get(0).end(event.getTickNumber());
            var second = journeys.get(1).end(event.getTickNumber());
            var left = journeys.get(0).observed();
            var right = journeys.get(1).observed();
            require(left.time() == right.time(), "observations share the Paper tick");
            observeGap();
            if (first.phase() == Phase.COMPLETED && second.phase() == Phase.COMPLETED) {
                require(currentCase() == Scenario.GROUP_ARRIVAL
                    || currentCase() == Scenario.GROUP_BRAKE_REFUSALS && refusalEvidence != null
                    || currentCase().externalTrace() && externalSnapshots == DURATION
                        && externalProofs == 2L * externalSnapshots
                        && (!currentCase().mobileExternal()
                            || Math.abs(externalTravel - DURATION * length(MOBILE_DELTA)) <= POSITION_ERROR),
                    "unexpected nominal arrival without braking evidence");
                require(first.authority() == Authority.FREE && second.authority() == Authority.FREE
                    && first.arrival().orElseThrow().equals(left) && second.arrival().orElseThrow().equals(right)
                    && left.time() == DURATION && length(subtract(left.state().position(), goal(0))) <= POSITION_ERROR
                    && length(subtract(right.state().position(), goal(1))) <= POSITION_ERROR
                    && bodies.get(0).drives == DURATION && bodies.get(1).drives == DURATION,
                    "both physical arrivals release their native owners");
                finish(left.time(), left.state().position(), " peer=" + right.state().position()
                    + " min_gap=" + minimumGap + " advances=" + journeys.getFirst().advances()
                    + (externalProofs == 0 ? "" : " external_proofs=" + externalProofs
                        + " external_snapshots=" + externalSnapshots + " external_build_work=" + externalBuildWork
                        + " external_build_peak=" + externalBuildPeak + " external_proof_work=" + externalProofWork
                        + " external_travel=" + externalTravel)
                    + (refusalEvidence == null ? "" : refusalEvidence));
            } else {
                require(first.phase() == Phase.ACTIVE && second.phase() == Phase.ACTIVE,
                    "post-tick group receipts did not settle together");
            }
        } catch (RuntimeException | Error error) {
            fail(error);
        }
    }

    private void setup(int tick) {
        PaperProbe.buildArena(world, false);
        if (currentCase() == Scenario.GROUP_BRAKE_REFUSALS) {
            world.getBlockAt(11, 80, 5).setType(SOLID, false);
        }
        bodies = List.of(spawn(start(0)), spawn(start(1)));
        outsider = switch (currentCase()) {
            case GROUP_NEIGHBOR -> spawn(new Vec3(7.5, 80, 5.5));
            case GROUP_EXTERNAL_PASS -> spawn(EXTERNAL_START);
            case GROUP_EXTERNAL_MOVING, GROUP_EXTERNAL_UNBOUNDED -> spawn(MOBILE_START);
            case GROUP_EXTERNAL_CONFLICT -> spawn(CONFLICT_START);
            default -> null;
        };
        if (currentCase().externalTrace()) {
            outsider.entity.setSmall(true);
        }
        externalMotion = switch (currentCase()) {
            case GROUP_EXTERNAL_MOVING -> new PaperExternalMotion(outsider, MOBILE_DELTA);
            case GROUP_EXTERNAL_CONFLICT -> new PaperExternalMotion(outsider, CONFLICT_DELTA);
            case GROUP_EXTERNAL_UNBOUNDED -> new PaperExternalMotion(outsider, UNBOUNDED_DELTA);
            default -> null;
        };
        setupTick = tick;
        minimumGap = Double.POSITIVE_INFINITY;
    }

    private boolean begin(int tick) {
        var left = bodies.get(0).read();
        var right = bodies.get(1).read();
        var other = outsider == null ? null : outsider.read();
        if (!left.supported() || !right.supported() || other != null && !other.supported()) {
            require(tick - setupTick <= SETTLE_TICKS, "group did not settle on support");
            return false;
        }
        require(left.position().equals(start(0)) && right.position().equals(start(1)), "actors moved before admission");
        var revision = new Revision(1, scenario + 1);
        var first = observe(left, revision);
        var second = observe(right, revision);
        var leftTerrain = Terrain.capture(world, REGION, SOLID, left.shape(), left.identity());
        var rightTerrain = Terrain.capture(world, REGION, SOLID, right.shape(), right.identity());
        plans = List.of(prepare(leftTerrain, first, goal(0)), prepare(rightTerrain, second, goal(1)));
        var leftOwner = plans.get(0).admit(new Revision(2, 1));
        var rightOwner = plans.get(1).admit(new Revision(2, 2));
        var leftJourney = new TickJourney(leftOwner, leftTerrain, bodies.get(0), t -> t.current(world), first, tick, DURATION);
        var rightJourney = new TickJourney(rightOwner, rightTerrain, bodies.get(1), t -> t.current(world), second, tick, DURATION);
        var leftBegin = leftJourney.proposeBegin(tick);
        var rightBegin = rightJourney.proposeBegin(tick);

        require(completeInventory(), "incomplete actor inventory");
        if (externalMotion != null) {
            // A BEGIN receipt claims an execution owner without moving either
            // body. Mobile neighbors are covered by the proof before each
            // physical publication, not by a stationary full-phase proof.
            leftJourney.confirmBegin(leftBegin);
            rightJourney.confirmBegin(rightBegin);
            journeys = List.of(leftJourney, rightJourney);
            return true;
        }
        var snapshot = new Metadata(revision, new Revision(3, scenario + 1), new Revision(4, 1), COVERAGE, 0, 0);
        var rightObserved = currentCase() == Scenario.GROUP_STALE
            ? new Observation(second.body(), second.source(), 2, second.time(), second.state(), second.owner()) : second;
        var actors = other == null ? List.of(actor(left, first, true), actor(right, rightObserved, true))
            : List.of(actor(left, first, true), actor(right, rightObserved, true), actor(other, observe(other, revision), false));
        var members = List.of(new Member(leftOwner, leftBegin.execution(), leftBegin.sequence(), 0, POSITION_ERROR),
            new Member(rightOwner, rightBegin.execution(), rightBegin.sequence(), 1, POSITION_ERROR));
        var report = GroupStart.verify(snapshot, actors, members, SEPARATION,
            currentCase() == Scenario.GROUP_QUOTA ? EXHAUSTED : PROOF);
        var expected = switch (currentCase()) {
            case GROUP_ARRIVAL, GROUP_BRAKE, GROUP_BRAKE_HOLD, GROUP_BRAKE_REFUSALS, GROUP_EXTERNAL_PASS -> Status.READY;
            case GROUP_CROSSING, GROUP_NEIGHBOR -> Status.UNSUPPORTED;
            case GROUP_STALE -> Status.STALE;
            case GROUP_QUOTA -> Status.WORK_LIMIT;
            case GROUP_EXTERNAL_MOVING, GROUP_EXTERNAL_CONFLICT, GROUP_EXTERNAL_UNBOUNDED ->
                throw new IllegalStateException("mobile neighbor requires a per-tick proof");
        };
        require(report.status() == expected, "unexpected Paper group proof " + report + " wanted " + expected);
        require(completeInventory() && bodies.get(0).read().equals(left) && bodies.get(1).read().equals(right)
            && (other == null || outsider.read().equals(other))
            && leftTerrain.current(world) && rightTerrain.current(world), "proof inputs changed before publication");
        if (expected != Status.READY) {
            leftJourney.decline(leftBegin);
            rightJourney.decline(rightBegin);
            require(leftOwner.report().authority() == Authority.FREE && rightOwner.report().authority() == Authority.FREE
                && bodies.get(0).drives == 0 && bodies.get(1).drives == 0, "refusal cannot partially move a body");
            finish(0, left.position(), " refusal=" + expected + " proof_work=" + report.work() + " effects=0");
            return false;
        }
        leftJourney.confirmBegin(leftBegin);
        rightJourney.confirmBegin(rightBegin);
        journeys = List.of(leftJourney, rightJourney);
        return true;
    }

    private void observeGap() {
        var left = absolute(bodies.get(0).read());
        var right = absolute(bodies.get(1).read());
        minimumGap = Math.min(minimumGap, Terrain.gap(left, right));
        if (currentCase().externalTrace()) {
            var external = absolute(externalReading());
            minimumGap = Math.min(minimumGap, Math.min(Terrain.gap(left, external), Terrain.gap(right, external)));
        }
        require(minimumGap >= SEPARATION.clearance(), "observed boxes lost their separation");
    }

    private List<Reading> settledReadings() {
        require(completeInventory(), "proof requires a complete actor inventory");
        var readings = List.of(journeys.get(0).checkedReading(), journeys.get(1).checkedReading());
        for (int i = 0; i < journeys.size(); ++i) {
            require(readings.get(i).position().equals(journeys.get(i).observed().state().position()),
                "Paper moved outside the last settled tick");
        }
        return readings;
    }

    private Metadata brakingSnapshot(Observation first) {
        return new Metadata(first.source(), new Revision(3, scenario + 1), new Revision(4, 1), COVERAGE,
            first.time(), first.time());
    }

    private void beginBraking(int tick) {
        var readings = settledReadings();
        var first = journeys.get(0).observed();
        var second = journeys.get(1).observed();
        boolean held = currentCase() == Scenario.GROUP_BRAKE_HOLD;
        require(horizontal(first.state().velocity()) > STOP_ERROR
            && (held ? second.state().velocity().equals(ZERO) : horizontal(second.state().velocity()) > STOP_ERROR),
            "unexpected moving or held braking boundary");
        double maximumChange = Fixture.motion(DURATION).acceleration() * BRAKE_TICKS;
        require(horizontal(first.state().velocity()) <= maximumChange
            && horizontal(second.state().velocity()) <= maximumChange, "braking exceeds the declared acceleration");
        var candidate = new PaperGroupBrake(journeys, BRAKE_TICKS, HOLD_TICKS, held, SEPARATION.clearance());
        require(candidate.verifyTerrain() == Status.READY, "braking terrain refused the trace");
        var result = candidate.verify(brakingSnapshot(first), List.of(actor(readings.get(0), first, true),
            actor(readings.get(1), second, true)), SEPARATION, PROOF);
        require(result.status() == Status.READY && settledReadings().equals(readings),
            "braking proof or live boundary refused: " + result);
        candidate.begin(tick);
        brake = candidate;
    }

    private void checkBrakingRefusals() {
        var readings = settledReadings();
        var first = journeys.get(0).observed();
        var second = journeys.get(1).observed();
        var before = journeys.stream().map(journey -> journey.execution().report()).toList();
        var keys = journeys.stream().map(TickJourney::appliedSequence).toList();
        var snapshot = brakingSnapshot(first);
        var left = actor(readings.get(0), first, true);
        var right = actor(readings.get(1), second, true);
        var candidate = new PaperGroupBrake(journeys, BRAKE_TICKS, HOLD_TICKS, false, SEPARATION.clearance());
        var revised = new Observation(second.body(), second.source(), second.version() + 1,
            second.time(), second.state(), second.owner());
        var stale = candidate.verify(snapshot, List.of(left, actor(readings.get(1), revised, true)), SEPARATION, PROOF);
        var quota = candidate.verify(snapshot, List.of(left, right), SEPARATION, EXHAUSTED);
        var obstructed = new PaperGroupBrake(journeys, OBSTRUCTED_BRAKE_TICKS, HOLD_TICKS, false,
            SEPARATION.clearance()).verifyTerrain();
        require(candidate.verifyTerrain() == Status.READY && stale.status() == Status.STALE
            && quota.status() == Status.WORK_LIMIT && obstructed == Status.COLLISION,
            "braking refusals: " + stale + ", " + quota + ", terrain=" + obstructed);
        require(settledReadings().equals(readings)
            && journeys.stream().map(journey -> journey.execution().report()).toList().equals(before)
            && journeys.stream().map(TickJourney::appliedSequence).toList().equals(keys)
            && bodies.get(0).drives == REFUSAL_AT && bodies.get(1).drives == REFUSAL_AT,
            "refused brake changed a physical effect or native authority");
        refusalEvidence = " stale=" + stale.status() + " quota=" + quota.status()
            + " obstruction=" + obstructed + " brake_effects=0";
    }

    private void finishBraking() {
        var left = journeys.get(0).observed();
        var right = journeys.get(1).observed();
        int expectedTicks = BRAKE_AT + BRAKE_TICKS + HOLD_TICKS;
        require(left.time() == expectedTicks && right.time() == expectedTicks
            && bodies.get(0).drives == expectedTicks && bodies.get(1).drives == expectedTicks,
            "braking published an extra effect or finished off the common clock");
        finish(left.time(), left.state().position(), " peer=" + right.state().position()
            + " min_gap=" + minimumGap + brake.evidence());
    }

    private void publishTick(int tick) {
        var left = journeys.get(0).prepare(tick);
        Prepared right;
        try {
            right = journeys.get(1).prepare(tick);
        } catch (RuntimeException | Error error) {
            journeys.get(0).decline(left.command());
            throw error;
        }
        String refusal = null;
        // Two fixed swept boxes in O(1) time and scratch. Terrain and native
        // reference queries were charged separately during preparation.
        try {
            require(completeInventory() && left.command().begin() == right.command().begin()
                && left.command().end() == right.command().end()
                && Terrain.gap(left.sweep(), right.sweep()) >= SEPARATION.clearance() + 2 * POSITION_ERROR,
                "staged tick has no common clear interval");
            if (currentCase().externalTrace()) {
                refusal = checkExternalStep(tick, left, right);
            }
        } catch (RuntimeException | Error error) {
            journeys.get(0).decline(left.command());
            journeys.get(1).decline(right.command());
            throw error;
        }
        if (refusal != null) {
            refuseExternalTick(tick, left, right, refusal);
        } else {
            journeys.get(0).publish(left);
            journeys.get(1).publish(right);
        }
    }

    private Reading externalReading() {
        if (externalMotion != null) {
            return externalMotion.read();
        }
        var reading = outsider.read();
        require(reading.valid() && reading.supported() && reading.position().equals(EXTERNAL_START)
            && horizontal(reading.velocity()) == 0 && outsider.drives == 0,
            "independent fixture actor moved or disappeared");
        return reading;
    }

    private String checkExternalStep(int tick, Prepared left, Prepared right) {
        var step = externalMotion == null ? Optional.<PaperExternalMotion.Step>empty()
            : externalMotion.stage(EXTERNAL_STEP.horizon() * EXTERNAL_STEP.maximumActorSpeed());
        if (externalMotion != null && step.isEmpty()) {
            require(currentCase() == Scenario.GROUP_EXTERNAL_UNBOUNDED, "external motion exceeded its bound");
            return "travel_limit";
        }
        var other = step.map(PaperExternalMotion.Step::before).orElseGet(this::externalReading);
        var proof = proveExternalStep(tick, left, right, other);
        String refusal = null;
        if (currentCase() == Scenario.GROUP_EXTERNAL_CONFLICT) {
            require(proof.first() == Status.UNSUPPORTED && proof.second() == Status.READY,
                "only the trace near the independent actor should be refused: " + proof);
            refusal = proof.first().name();
        } else {
            require(proof.ready() && currentCase() != Scenario.GROUP_EXTERNAL_UNBOUNDED,
                "unexpected external Paper proof: " + proof);
        }
        if (step.isPresent()) {
            externalStep = step.orElseThrow();
            externalMotion.publish(externalStep);
        }
        return refusal;
    }

    private void refuseExternalTick(int tick, Prepared left, Prepared right, String reason) {
        var first = journeys.get(0).decline(left.command());
        var second = journeys.get(1).decline(right.command());
        require(first.event() == Event.DECLINED && second.event() == Event.DECLINED
            && first.pendingSequence() == 0 && second.pendingSequence() == 0
            && first.interruptionRequested() && second.interruptionRequested()
            && first.elapsed() == 0 && second.elapsed() == 0
            && bodies.get(0).drives == 0 && bodies.get(1).drives == 0,
            "external refusal left a staged effect");
        externalRefusal = new RefusedTick(tick, settledReadings(), reason);
    }

    private void finishExternalRefusal(int tick) {
        var previous = externalRefusal.bodies();
        var current = settledReadings();
        require(externalRefusal.tick() == tick && bodies.get(0).drives == 0 && bodies.get(1).drives == 0,
            "external refusal published a command");
        for (int i = 0; i < current.size(); ++i) {
            require(current.get(i).position().equals(previous.get(i).position())
                && horizontal(current.get(i).velocity()) <= STOP_ERROR,
                "body moved during a refused tick");
            journeys.get(i).releaseDeclinedAtRest(tick, current.get(i));
        }
        boolean conflict = currentCase() == Scenario.GROUP_EXTERNAL_CONFLICT;
        require(conflict ? Math.abs(externalTravel - length(CONFLICT_DELTA)) <= POSITION_ERROR
                && externalSnapshots == 1 && externalProofs == 2
            : externalTravel == 0 && outsider.drives == 0 && externalSnapshots == 0,
            "independent actuator did not follow its bounded policy");
        observeGap();
        finish(0, current.getFirst().position(), " refusal=" + externalRefusal.evidence()
            + " effects=0 owners_released=2 external_travel=" + externalTravel + " external_proofs=" + externalProofs
            + " external_proof_work=" + externalProofWork + " min_gap=" + minimumGap);
    }

    private StepProof proveExternalStep(int tick, Prepared left, Prepared right, Reading other) {
        var first = left.command().before();
        var second = right.command().before();
        var readings = settledReadings();
        var externalState = new State(other.position(), other.velocity(), OptionalLong.of(Terrain.SUPPORT), 0);
        var external = new Observation(other.identity(), first.source(), tick, first.time(),
            externalState, Optional.empty());
        var snapshot = new Metadata(first.source(), new Revision(3, tick), new Revision(4, 1), COVERAGE,
            first.time(), first.time());
        var actors = List.of(actor(readings.get(0), first, true), actor(readings.get(1), second, true),
            actor(other, external, false));
        var epoch = new ProofEpoch(snapshot.world(), snapshot.population(), snapshot.frame());
        var build = AvoidanceSnapshot.build(snapshot, actors, EXTERNAL_STEP, TRACE_PROJECTION, TRACE_SNAPSHOT);
        if (build.status() != Status.READY) {
            throw new IllegalStateException("external Paper snapshot refused: " + build.status());
        }
        // A observations are copied and indexed once per tick. Both attempts
        // borrow the index in O(1) and charge their own sweeps and callbacks.
        StepProof proof;
        try (var population = build.snapshot().orElseThrow()) {
            var leftTrace = externalTrace(left, snapshot.frame(), 0);
            if (externalSnapshots == 0) {
                var nextEpoch = new ProofEpoch(epoch.world(), new Revision(epoch.population().identity(), tick + 1L),
                    epoch.frame());
                var stale = AvoidanceTrace.verify(population, nextEpoch, leftTrace, TRACE_PROOF);
                require(stale.status() == Status.STALE && stale.work() == 0,
                    "a snapshot from another epoch cannot authorize either step");
            }
            var firstProof = AvoidanceTrace.verify(population, epoch, leftTrace, TRACE_PROOF);
            var secondProof = AvoidanceTrace.verify(population, epoch, externalTrace(right, snapshot.frame(), 1),
                TRACE_PROOF);
            proof = new StepProof(firstProof.status(), secondProof.status());
            externalProofWork += firstProof.work() + secondProof.work();
        }
        require(settledReadings().equals(readings) && externalReading().equals(other),
            "external proof inputs changed before publication");
        externalProofs += 2;
        ++externalSnapshots;
        externalBuildWork += build.work();
        externalBuildPeak = Math.max(externalBuildPeak, build.peakBytes());
        return proof;
    }

    private static Trace externalTrace(Prepared prepared, Revision frame, int actorIndex) {
        var initial = prepared.command().before();
        var delta = prepared.step().delta();
        double duration = prepared.command().end() - prepared.command().begin();
        require(duration == EXTERNAL_STEP.horizon() && length(delta) + POSITION_ERROR <= EXTERNAL_STEP.maximumActorSpeed(),
            "staged displacement exceeds the fixture bound");
        var point = initial.state().position();
        var end = new Vec3(point.x() + delta.x(), point.y() + delta.y(), point.z() + delta.z());
        var terminal = new State(end, delta, initial.state().support(), initial.state().hostState());
        // Ground translates on a flat support in this fixture. The entire
        // reference box is conservative for every subinterval. Bounds take
        // O(1) work and scratch per query, at the cost of no tighter subdivision.
        var bounds = Terrain.between(point, end, new Bounds(ZERO, ZERO));
        return new Trace(initial, frame, terminal, actorIndex, duration, POSITION_ERROR,
            (begin, stop, available) -> available == 0
                ? new BoundsResult(Status.WORK_LIMIT, null, 0) : new BoundsResult(Status.READY, bounds, 1));
    }

    private NavigationPlan prepare(Terrain terrain, Observation observed, Vec3 goal) {
        var terminal = new State(goal, ZERO, OptionalLong.of(Terrain.SUPPORT), 0);
        var request = new MovementSequenceRequest(observed.source(), new Revision(observed.body(), 1), observed.body(),
            Fixture.GRAVITY, observed.state(), terminal, List.of(Fixture.motion(DURATION)),
            List.of(new MovementSequenceRequest.Phase(0, terminal, DURATION)),
            new PreparationSettings(POSITION_ERROR, VELOCITY_ERROR, 0, 1),
            new PreparationLimits(Fixture.LIMITS.work(), Fixture.LIMITS.inputBytes(), 1, 1,
                Fixture.LIMITS.checkBytes(), Fixture.LIMITS.sequenceScratchBytes(), Fixture.LIMITS.sequenceBytes(),
                Fixture.LIMITS.samplingBytes()));
        return planner.prepare(request, terrain);
    }

    private Vec3 start(int index) {
        if (currentCase() == Scenario.GROUP_CROSSING) {
            return new Vec3(index == 0 ? 4.5 : 10.5, 80, 8.5);
        }
        return new Vec3(4.5, 80, index == 0 ? 5.5 : 10.5);
    }

    private Vec3 goal(int index) {
        var from = start(index);
        if (currentCase() == Scenario.GROUP_BRAKE_HOLD && index == 1) {
            return from;
        }
        return new Vec3(currentCase() == Scenario.GROUP_CROSSING && index == 1 ? 4.5 : 10.5, from.y(), from.z());
    }

    private static Observation observe(Reading reading, Revision revision) {
        require(reading.valid() && reading.supported() && horizontal(reading.velocity()) <= STOP_ERROR,
            "group actors must have settled observations");
        return new Observation(reading.identity(), revision, 1, 0,
            new State(reading.position(), ZERO, OptionalLong.of(Terrain.SUPPORT), 0), Optional.empty());
    }

    private static Actor actor(Reading reading, Observation observed, boolean velocity) {
        return new Actor(observed, absolute(reading), velocity);
    }

    private static Bounds absolute(Reading reading) {
        return Terrain.between(reading.position(), reading.position(), reading.shape());
    }

    private static BoundingBox box(Bounds bounds) {
        var a = bounds.minimum();
        var b = bounds.maximum();
        return new BoundingBox(a.x(), a.y(), a.z(), b.x(), b.y(), b.z());
    }

    private boolean completeInventory() {
        for (int x = chunk(COVERAGE.minimum().x()); x <= chunk(COVERAGE.maximum().x()); ++x) {
            for (int z = chunk(COVERAGE.minimum().z()); z <= chunk(COVERAGE.maximum().z()); ++z) {
                if (!world.isChunkLoaded(x, z) || !world.isChunkForceLoaded(x, z)) {
                    return false;
                }
            }
        }
        var found = world.getNearbyEntities(box(COVERAGE));
        return found.size() == (outsider == null ? 2 : 3)
            && found.contains(bodies.get(0).entity) && found.contains(bodies.get(1).entity)
            && (outsider == null || found.contains(outsider.entity));
    }

    private static int chunk(double coordinate) {
        return Math.floorDiv((int) Math.floor(coordinate), 16);
    }

    private void releaseChunks() {
        forced.forEach(chunk -> world.setChunkForceLoaded(chunk.x(), chunk.z(), false));
        forced.clear();
    }

    private PaperBody spawn(Vec3 position) {
        return new PaperBody(PaperProbe.spawnBody(world, position));
    }

    private Scenario currentCase() {
        return CASES[scenario];
    }

    private void finish(double tick, Vec3 position, String evidence) {
        plans.forEach(NavigationPlan::close);
        bodies.forEach(body -> body.entity.remove());
        if (outsider != null) {
            outsider.entity.remove();
        }
        plugin.getLogger().info("RGN_MINECRAFT_PASS " + currentCase() + " tick=" + tick + " position=" + position + evidence);
        plans = null;
        bodies = null;
        outsider = null;
        externalMotion = null;
        externalStep = null;
        externalRefusal = null;
        journeys = null;
        brake = null;
        refusalEvidence = null;
        externalProofs = 0;
        externalSnapshots = 0;
        externalBuildWork = 0;
        externalBuildPeak = 0;
        externalProofWork = 0;
        externalTravel = 0;
        if (++scenario == CASES.length) {
            done = true;
            releaseChunks();
            plugin.getLogger().info("RGN_MINECRAFT_DONE");
            Bukkit.shutdown();
        }
    }

    private void fail(Throwable error) {
        done = true;
        plugin.getLogger().log(Level.SEVERE, "RGN_MINECRAFT_FAIL", error);
        releaseChunks();
        Bukkit.shutdown();
    }

    private final class PaperBody implements TickJourney.Body {
        private final ArmorStand entity;
        private int drives;

        PaperBody(ArmorStand entity) {
            this.entity = entity;
        }

        @Override
        public Reading read() {
            return PaperProbe.readBody(world, entity);
        }

        @Override
        public void drive(Vec3 delta) {
            PaperProbe.driveBody(entity, delta.x(), delta.z());
            ++drives;
        }
    }

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new IllegalStateException(message);
        }
    }
}

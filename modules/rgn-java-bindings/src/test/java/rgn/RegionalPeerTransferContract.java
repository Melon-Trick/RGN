// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.io.IOException;
import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicInteger;
import rgn.RegionalRouteContract.DetailKind;
import rgn.RegionalRouteContract.Host;
import rgn.coordination.GroupStop;
import rgn.coordination.PermitProtection;
import rgn.coordination.PhaseCoordination;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.motion.avoidance.AvoidanceSnapshot;
import rgn.motion.avoidance.AvoidanceTrace;
import rgn.motion.avoidance.AvoidanceTrace.Trace;
import rgn.motion.avoidance.SeparationProof.BoundsResult;
import rgn.motion.avoidance.SeparationProof.ProofEpoch;
import rgn.motion.avoidance.SeparationProof.ProofLimits;
import rgn.movement.Contact;
import rgn.movement.CubicMovement;
import rgn.movement.EndpointSupport;
import rgn.movement.MovementEngagement;
import rgn.movement.MovementMetric;
import rgn.movement.MovementValidator;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.movement.preparation.MovementPreparation;
import rgn.movement.preparation.MovementSequenceRequest;
import rgn.movement.preparation.PreparationLimits;
import rgn.movement.preparation.PreparationSettings;
import rgn.navigation.NavigationPlan;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.Command;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.ExecutionException;
import rgn.navigation.execution.MovementExecution.Issue;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.execution.NavigationStop;
import rgn.navigation.regional.RegionalRoute;
import rgn.navigation.regional.RegionalWorld;
import rgn.navigation.search.SearchStrategy;
import rgn.support.Revision;
import rgn.support.Status;
import static rgn.RegionalRouteContract.REGIONS;
import static rgn.RegionalRouteContract.REST;
import static rgn.RegionalRouteContract.WORLD;
import static rgn.RegionalRouteContract.finish;
import static rgn.RegionalRouteContract.input;
import static rgn.RegionalRouteContract.loadStep;
import static rgn.RegionalRouteContract.permitFor;
import static rgn.RegionalRouteContract.reachFrontier;
import static rgn.RegionalRouteContract.stopCoordinatedTransfer;
import static rgn.RegionalRouteContract.tileState;
import static rgn.RegionalRouteContract.windowFor;

final class RegionalPeerTransferContract {
    private enum Scene { CLEAR, OVERLAP, STALE_PEER, REVOKED_DURING_PASSAGE }

    private static final long BYTES = 1 << 21;
    private static final double STEP = .25;
    private static final double BRAKE_WINDOW = .5;
    private static final ProofEpoch EPOCH =
        new ProofEpoch(WORLD, new Revision(1240, 1), new Revision(1241, 1));
    private static final Revision PERMIT = new Revision(1242, 1);
    private static final ProofLimits PROOF = new ProofLimits(512, 65536, 2, 2, 8);
    private static final MovementValidator VALIDATOR =
        (body, phase, bounds, work) -> new MovementValidator.Validation(Status.READY, 1);

    private static void require(boolean condition, String message) {
        if (!condition)
            throw new AssertionError(message);
    }

    private static NavigationPlan holdPlan(MovementPreparation preparation, long body, State rest,
                                           double duration) {
        var move = new CubicMovement(new Revision(1243, 1), 2, 4, 4, duration, 0, duration, 0, 0, 0,
                                     MovementMetric.SPATIAL, Contact.ENDPOINT_SUPPORT,
                                     EndpointSupport.ANY);
        return preparation.prepare(
            new MovementSequenceRequest(
                WORLD, new Revision(1244, 1), body, REST, rest, rest, List.of(move),
                List.of(new MovementSequenceRequest.Phase(0, rest, duration)),
                new PreparationSettings(.001, .001, .001, STEP),
                new PreparationLimits(65536, 65536, 1, 1, 4096, 4096, 4096, 4096)),
            VALIDATOR);
    }

    private static MovementEngagement.Info engagement(MovementExecution peer) {
        try (var engaged =
                 peer.engagement(new MovementEngagement.Limits(4096, 4096)).orElseThrow()) {
            return engaged.info();
        }
    }

    private static Bounds hull(Vec3 a, Vec3 b) {
        return new Bounds(
            new Vec3(Math.min(a.x(), b.x()), Math.min(a.y(), b.y()), Math.min(a.z(), b.z())),
            new Vec3(Math.max(a.x(), b.x()), Math.max(a.y(), b.y()), Math.max(a.z(), b.z())));
    }

    private static AvoidanceSnapshot population(ProofEpoch epoch, Observation mover,
                                                Observation peer, double duration) {
        var radius = new Vec3(.15, .15, .15);
        var moving = mover.state().position();
        var waiting = peer.state().position();
        var moverHull = new Bounds(moving.subtract(radius), moving.add(radius));
        var peerHull = new Bounds(waiting.subtract(radius), waiting.add(radius));
        var metadata = new AvoidanceSnapshot.Metadata(
            epoch.world(), epoch.population(), epoch.frame(),
            new Bounds(new Vec3(-64, -64, -64), new Vec3(64, 64, 64)), mover.time(),
            mover.time() + duration);
        var built =
            AvoidanceSnapshot.build(metadata,
                                    List.of(new AvoidanceSnapshot.Actor(mover, moverHull, true),
                                            new AvoidanceSnapshot.Actor(peer, peerHull, true)),
                                    new AvoidanceSnapshot.Separation(duration, 4, .3, .02),
                                    new AvoidanceSnapshot.Projection(new Vec3(1, 0, 0), 0, 0, 0),
                                    new AvoidanceSnapshot.Limits(512, 65536, 2, 2, 65536));
        require(built.status() == Status.READY, "build pair snapshot: " + built.status());
        return built.snapshot().orElseThrow();
    }

    private static void applyStep(MovementExecution execution, ExecutionDriver host,
                                  Command command) {
        execution.acknowledge(host.apply(command, ExecutionDriver.references(execution, command)));
    }

    private static void finishHold(MovementExecution peer, ExecutionDriver host, State fixed) {
        for (int i = 0; i < 32 && peer.report().phase() != Phase.COMPLETED; i++)
            applyStep(peer, host, peer.propose(host.current, STEP).command().orElseThrow());
        require(peer.report().arrival().orElseThrow().equals(host.current) &&
                    host.current.state().equals(fixed) && host.current.owner().isEmpty(),
                "the real peer authority holds its position through a complete receipt");
    }

    private static void passage(MovementPreparation preparation, Scene scene) {
        int start = REGIONS - 3, next = start + 1;
        var kind = DetailKind.VOLUME;
        try (var world = RegionalWorld.open(WORLD, REST, VALIDATOR, BYTES);
             var route = RegionalRoute.open(input(SearchStrategy.A_STAR, true, 2),
                                            new Host(false, false, 0L))) {
            require(finish(route).status() == Status.READY, "guide for coordinated pair");
            try (var outgoing = loadStep(route, world, start, BYTES, kind);
                 var incoming = loadStep(route, world, next, BYTES, kind)) {
                var phase = incoming.plan().phase(0).orElseThrow();
                var mover = outgoing.plan().admit(new Revision(1245, 1));
                var regional = permitFor(next);
                require(mover.stageCoordinatedRegional(incoming.plan(), regional, BYTES) ==
                            Status.READY,
                        "stage the protected transfer");
                route.close();
                var moverHost = new ExecutionDriver(4, WORLD, tileState(2 * start + .5, kind));
                reachFrontier(mover, moverHost, 0);
                var before = moverHost.current;
                var target = phase.terminal().position();
                var fixed =
                    new State(scene == Scene.OVERLAP ? target : target.add(new Vec3(0, 0, 2)), REST,
                              OptionalLong.empty(), 0);
                var peerHost = new ExecutionDriver(5, WORLD, fixed);
                peerHost.current =
                    new Observation(5, WORLD, 1, before.time(), fixed, Optional.empty());
                try (var holding = holdPlan(preparation, 5, fixed, phase.duration() + 1)) {
                    var peer = holding.admit(new Revision(1246, 1));
                    applyStep(peer, peerHost,
                              peer.propose(peerHost.current, STEP).command().orElseThrow());
                    var held = engagement(peer);
                    require(
                        held.observation().equals(peerHost.current) &&
                            held.remaining() >= phase.duration(),
                        "the peer proof starts at the applied hold, through the transfer horizon");
                    proveAndPublish(scene, mover, moverHost, peer, peerHost, held, regional,
                                    windowFor(next), phase.duration());
                    if (scene != Scene.REVOKED_DURING_PASSAGE)
                        finishHold(peer, peerHost, fixed);
                }
                require(world.residentBytes() == 0,
                        "settlement releases the regional world charge");
            }
        }
    }

    private static void proveAndPublish(Scene scene, MovementExecution mover,
                                        ExecutionDriver moverHost, MovementExecution peer,
                                        ExecutionDriver peerHost, MovementEngagement.Info held,
                                        Revision regional, Revision window, double duration) {
        var before = moverHost.current;
        var peerKey = new PhaseCoordination.Peer(
            peer, held.observation().owner().orElseThrow(), 1, held.observation().body(),
            held.observation().version(), held.receiptSequence(), .001);
        var permit = new PhaseCoordination.Permit(
            PERMIT, EPOCH.population(), EPOCH.frame(), before.body(), before.version(),
            before.time(), duration, List.of(peerKey), new PhaseCoordination.Limits(0, 0, 0));
        try (var protection = PermitProtection.open(PERMIT.identity(), 4096);
             var snapshot = population(EPOCH, before, held.observation(), duration)) {
            require(protection.offer(permit, before).status() == Status.READY, "offer exact phase");
            var command =
                mover.proposeCoordinatedRegionalContinuation(before, permit, Optional.empty())
                    .command()
                    .orElseThrow();
            var phase = command.phase();
            require(command.kind() == CommandKind.TRANSITION &&
                        command.regionalContinuation().orElseThrow().equals(regional) &&
                        command.regionalRevision().orElseThrow().equals(window) &&
                        command.coordination().orElseThrow().equals(PERMIT) &&
                        phase.initial().velocity().equals(REST) &&
                        phase.terminal().velocity().equals(REST) &&
                        phase.initialVelocityChange().equals(REST) &&
                        phase.terminalVelocityChange().equals(REST),
                    "the tested rest-to-rest cubic stays within the hull of its endpoints");
            var movingHull = hull(phase.initial().position(), phase.terminal().position());
            var rest = held.observation().state();
            var restingHull = new Bounds(rest.position(), rest.position());
            var calls = new AtomicInteger();
            var moving = new Trace(before, EPOCH.frame(), phase.terminal(), 0, duration, .001,
                                   (begin, end, work) -> {
                                       calls.incrementAndGet();
                                       return new BoundsResult(Status.READY, movingHull, 1);
                                   });
            var waiting =
                new Trace(held.observation(), EPOCH.frame(), rest, 1, duration, .001,
                          (begin, end, work) -> new BoundsResult(Status.READY, restingHull, 1));
            var traces = List.of(moving, waiting);
            if (scene == Scene.CLEAR) {
                var shortWork = new ProofLimits(1, PROOF.maximumBytes(), 2, 2, 8);
                var shortMembers = new ProofLimits(PROOF.work(), PROOF.maximumBytes(), 1, 2, 8);
                require(
                    AvoidanceTrace.verifyTogether(snapshot, EPOCH, traces, shortWork).status() ==
                            Status.WORK_LIMIT &&
                        AvoidanceTrace.verifyTogether(snapshot, EPOCH, traces, shortMembers)
                                .status() == Status.MEMORY_LIMIT &&
                        AvoidanceTrace
                                .verifyTogether(snapshot, EPOCH, List.of(waiting, moving), PROOF)
                                .status() == Status.INVALID &&
                        calls.get() == 0,
                    "short grants and reordered actors refuse before bounds callbacks");
                var marker = new IllegalStateException("pair bounds callback");
                var broken = new Trace(held.observation(), EPOCH.frame(), rest, 1, duration, .001,
                                       (begin, end, work) -> { throw marker; });
                try {
                    AvoidanceTrace.verifyTogether(snapshot, EPOCH, List.of(moving, broken), PROOF);
                    throw new AssertionError("lost the peer bounds failure");
                } catch (IllegalStateException failure) {
                    require(failure.getCause() == marker,
                            "the joint proof preserves the original callback cause");
                }
            }
            var proof = AvoidanceTrace.verifyTogether(snapshot, EPOCH, traces, PROOF);
            if (scene == Scene.STALE_PEER)
                applyStep(peer, peerHost,
                          peer.propose(peerHost.current, STEP).command().orElseThrow());
            var current = engagement(peer);
            boolean unchanged = current.receiptSequence() == held.receiptSequence() &&
                                current.observation().equals(held.observation()) &&
                                peerHost.current.equals(current.observation());
            var outcome = unchanged ? proof.status() : Status.STALE;
            if (scene != Scene.OVERLAP)
                require(proof.status() == Status.READY && calls.get() > 0,
                        "continuous joint proof");
            if (scene == Scene.OVERLAP || scene == Scene.STALE_PEER) {
                require(outcome ==
                                (scene == Scene.STALE_PEER ? Status.STALE : Status.UNSUPPORTED) &&
                            protection.read().state() == PermitProtection.State.OFFERED,
                        "unproved separation or changed peer blocks publication: " + outcome);
                protection.revoke(PERMIT);
                long resident = mover.regionalResidentBytes();
                mover.acknowledge(new Receipt(command.execution(), command.sequence(),
                                              Disposition.DECLINED, Issue.MOVEMENT_FAILURE, outcome,
                                              Optional.of(before)));
                require(moverHost.current.equals(before), "no physical transfer was applied");
                stopCoordinatedTransfer(mover, moverHost, resident);
                return;
            }
            require(outcome == Status.READY &&
                        protection.commit(mover, command, before, 1).state() ==
                            PermitProtection.State.COMMITTED,
                    "commit only after proof and a live receipt comparison");
            applyStep(mover, moverHost, command);
            if (scene == Scene.REVOKED_DURING_PASSAGE)
                brakePassage(mover, moverHost, peer, peerHost, protection);
            else
                finishPassage(mover, moverHost, peer, peerHost, protection, movingHull, rest);
        }
    }

    private record Brake(MovementExecution owner, ExecutionDriver host,
                         MovementEngagement.Info applied, ExecutionDriver.Braking trace) {
        Brake(MovementExecution owner, ExecutionDriver host) {
            this(owner, host, engagement(owner), new ExecutionDriver.Braking(host.current.state()));
            require(applied.observation().equals(host.current) && trace.duration() <= BRAKE_WINDOW,
                    "brake starts at the applied receipt and fits the common clock");
        }

        GroupStop.Member member(int index) {
            return new GroupStop.Member(
                owner, applied.observation().owner().orElseThrow(), applied.receiptSequence(),
                index, .001, trace.terminal(),
                (begin, end, work) -> new BoundsResult(Status.READY, trace.bounds(begin, end), 1));
        }

        Command request() {
            require(owner.requestInterruption().interruptionRequested(), "request the proved stop");
            var command = owner.propose(host.current, STEP).command().orElseThrow();
            require(command.kind() == CommandKind.INTERRUPT &&
                        command.sequence() == applied.receiptSequence() + 1 &&
                        command.before().equals(applied.observation()) &&
                        command.execution().equals(applied.observation().owner().orElseThrow()),
                    "host publishes only the interruption corresponding to the proved receipt");
            return command;
        }

        Receipt apply(Command command, double commonDeadline) {
            var appliedStop = host.apply(command, null);
            var stopped = appliedStop.observation().orElseThrow();
            require(appliedStop.disposition() == Disposition.APPLIED &&
                        stopped.state().equals(trace.terminal()) &&
                        stopped.time() <= commonDeadline,
                    "host integrates the brake and holds at rest through the deadline");
            host.current = new Observation(stopped.body(), stopped.source(), stopped.version(),
                                           commonDeadline, stopped.state(), stopped.owner());
            return new Receipt(appliedStop.execution(), appliedStop.sequence(), Disposition.APPLIED,
                               Issue.NONE, Status.READY, Optional.of(host.current),
                               appliedStop.regionalRevision(), appliedStop.regionalContinuation(),
                               appliedStop.coordination(), appliedStop.steeringBoundary());
        }

        boolean confirm(Command expected, Receipt receipt) {
            if (receipt.disposition() != Disposition.APPLIED ||
                !receipt.execution().equals(expected.execution()) ||
                receipt.sequence() != expected.sequence() ||
                !receipt.observation().equals(Optional.of(host.current)))
                return false;
            if (owner.report().phase() != Phase.INTERRUPTED &&
                owner.acknowledge(receipt).phase() != Phase.INTERRUPTED)
                return false;
            try (var stop = owner.stopped(new NavigationStop.Limits(4096, 4096)).orElseThrow()) {
                return stop.info().observation().equals(host.current) &&
                    stop.info().execution().equals(expected.execution());
            }
        }
    }

    private static Receipt unknown(Command command) {
        return new Receipt(command.execution(), command.sequence(), Disposition.UNKNOWN,
                           Issue.OUTCOME_UNKNOWN, Status.READY, Optional.empty());
    }

    private static void requireRetiring(PermitProtection protection) {
        require(protection.read().state() == PermitProtection.State.RETIRING &&
                    protection.read().protectedUntil().isPresent(),
                "protection remains live while delivery is unresolved");
        try {
            protection.close();
            throw new AssertionError("closed a protected pair");
        } catch (ExecutionException refused) {
            require(refused.status() == Status.AUTHORITY_UNRESOLVED,
                    "a live registration cannot close");
        }
    }

    private static Status settleProtection(PermitProtection protection, MovementExecution mover,
                                           Receipt moverReceipt, Brake peer, Command peerStop,
                                           Receipt peerReceipt) {
        if (!peer.confirm(peerStop, peerReceipt))
            return Status.REFUSED;
        return protection.completeVerifiedStop(mover, moverReceipt).status();
    }

    private static void brakePassage(MovementExecution mover, ExecutionDriver moverHost,
                                     MovementExecution peer, ExecutionDriver peerHost,
                                     PermitProtection protection) {
        applyStep(mover, moverHost, mover.propose(moverHost.current, STEP).command().orElseThrow());
        applyStep(peer, peerHost, peer.propose(peerHost.current, STEP).command().orElseThrow());
        require(moverHost.current.time() == peerHost.current.time() &&
                    !moverHost.current.state().velocity().equals(REST) &&
                    peerHost.current.state().velocity().equals(REST),
                "revoke during a real advance while the peer remains at rest");
        var moving = new Brake(mover, moverHost);
        var holding = new Brake(peer, peerHost);
        var stopEpoch =
            new ProofEpoch(WORLD, new Revision(EPOCH.population().identity(), 2), EPOCH.frame());
        try (var snapshot =
                 population(stopEpoch, moverHost.current, peerHost.current, BRAKE_WINDOW)) {
            var proof =
                GroupStop.verify(snapshot, stopEpoch, List.of(moving.member(0), holding.member(1)),
                                 BRAKE_WINDOW, PROOF);
            require(proof.status() == Status.READY && proof.work() <= PROOF.work(),
                    "continuous group brake and hold: " + proof);
        }
        require(protection.revoke(PERMIT).state() == PermitProtection.State.RETIRING,
                "revocation queues retirement of a committed transfer");
        var moverStop = moving.request();
        var peerStop = holding.request();
        var deadline = moverStop.before().time() + BRAKE_WINDOW;
        var moverReceipt = moving.apply(moverStop, deadline);
        var peerReceipt = holding.apply(peerStop, deadline);
        var wrongPeer =
            new Receipt(peerReceipt.execution(), peerReceipt.sequence() + 1, Disposition.APPLIED,
                        Issue.NONE, Status.READY, peerReceipt.observation());
        var latePeer = unknown(peerStop);
        require(peer.acknowledge(latePeer).authority() == Authority.UNKNOWN &&
                    settleProtection(protection, mover, moverReceipt, holding, peerStop,
                                     latePeer) == Status.REFUSED &&
                    settleProtection(protection, mover, moverReceipt, holding, peerStop,
                                     wrongPeer) == Status.REFUSED,
                "the host blocks release after either an unknown or a foreign peer receipt");
        requireRetiring(protection);
        var lateMover = unknown(moverStop);
        require(mover.acknowledge(lateMover).authority() == Authority.UNKNOWN &&
                    settleProtection(protection, mover, lateMover, holding, peerStop,
                                     peerReceipt) == Status.REFUSED &&
                    peer.report().phase() == Phase.INTERRUPTED && mover.regionalResidentBytes() > 0,
                "a known peer cannot settle an unknown mover receipt");
        requireRetiring(protection);
        require(settleProtection(protection, mover, moverReceipt, holding, peerStop, peerReceipt) ==
                        Status.READY &&
                    protection.read().state() == PermitProtection.State.IDLE &&
                    moving.confirm(moverStop, moverReceipt) && mover.regionalResidentBytes() == 0 &&
                    moverHost.current.time() == peerHost.current.time(),
                "settlement uses the two applied receipts at the common deadline");
    }

    private static void finishPassage(MovementExecution mover, ExecutionDriver moverHost,
                                      MovementExecution peer, ExecutionDriver peerHost,
                                      PermitProtection protection, Bounds movingHull, State rest) {
        boolean protectedPhase = true;
        for (int i = 0; i < 32 && mover.report().phase() != Phase.COMPLETED; i++) {
            var command = mover.propose(moverHost.current, STEP).command().orElseThrow();
            if (protectedPhase) {
                require(command.kind() == CommandKind.ADVANCE &&
                            command.coordination().orElseThrow().equals(PERMIT),
                        "the protected phase advances under both authorities");
                var hold = peer.propose(peerHost.current, command.end() - command.begin())
                               .command()
                               .orElseThrow();
                var receipt = moverHost.apply(command, ExecutionDriver.references(mover, command));
                applyStep(peer, peerHost, hold);
                require(
                    peerHost.current.time() == moverHost.current.time() &&
                        peerHost.current.state().equals(rest) &&
                        movingHull.classify(moverHost.current.state().position()) !=
                            Bounds.PointRelation.OUTSIDE,
                    "both observed trajectories stay within the proved bounds at the common clock");
                if (command.phaseFinal()) {
                    require(protection.complete(mover, command, moverHost.current, .001, .001)
                                    .state() == PermitProtection.State.IDLE,
                            "settle the protection at the observed endpoint");
                    protectedPhase = false;
                }
                mover.acknowledge(receipt);
            } else {
                applyStep(mover, moverHost, command);
            }
        }
        require(!protectedPhase && mover.report().arrival().orElseThrow().equals(moverHost.current),
                "mover reaches its original destination");
    }

    static void run(Path library) throws IOException {
        var preparation = MovementPreparation.load(library);
        for (var scene : Scene.values())
            passage(preparation, scene);
    }

    private RegionalPeerTransferContract() {}
}

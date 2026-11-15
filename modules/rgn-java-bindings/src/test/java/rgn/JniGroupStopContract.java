// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;
import java.util.concurrent.CompletableFuture;
import rgn.coordination.GroupStop;
import rgn.coordination.GroupStop.Member;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.internal.jni.navigation.execution.BoundExecution;
import rgn.internal.jni.motion.avoidance.NativeNeighbors;
import rgn.internal.jni.motion.avoidance.NativePopulation;
import rgn.internal.runtime.NativeLibrary;
import rgn.motion.avoidance.AvoidanceSnapshot.Actor;
import rgn.motion.avoidance.SeparationProof.BoundsResult;
import rgn.motion.avoidance.SeparationProof.Report;
import rgn.motion.avoidance.SeparationProof.ProofEpoch;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.Command;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.support.Revision;
import rgn.support.Status;

import static rgn.JniGroupStartContract.EPOCH;
import static rgn.JniGroupStartContract.METADATA;
import static rgn.JniGroupStartContract.SEPARATION;
import static rgn.JniGroupStartContract.actor;
import static rgn.JniGroupStartContract.expect;
import static rgn.JniGroupStartContract.limits;
import static rgn.JniGroupStartContract.proof;
import static rgn.JniGroupStartContract.require;

public final class JniGroupStopContract {
    private static final long WORK = 65536, BYTES = 1 << 18;
    private static final double DURATION = .5;

    private static final class Scenario implements AutoCloseable {
        final JniGroupStartContract.Fixture group =
            new JniGroupStartContract.Fixture(false, false, 2, 3);
        final List<Member> members = new ArrayList<>();
        final List<Actor> actors = new ArrayList<>();
        final List<ExecutionDriver.Braking> brakes = new ArrayList<>();
        final NativePopulation population;
        boolean stopped;
        int calls;
        Runnable onBounds = () -> {};
        Scenario() {
            group.apply(group.commands);
            for (int index = 0; index < group.drivers.size(); ++index) {
                var driver = group.drivers.get(index);
                var execution = group.owners.get(index);
                var command = group.commands.get(index);
                var braking = new ExecutionDriver.Braking(driver.current.state());
                require(braking.duration() == DURATION &&
                            execution.report().authority() == Authority.OWNED,
                        "applied BEGIN holds the real authority for the stop proof");
                brakes.add(braking);
                actors.add(actor(driver.current));
                members.add(new Member(execution, command.execution(), command.sequence(), index,
                                       1e-6, braking.terminal(), (begin, end, available) -> {
                                           ++calls;
                                           onBounds.run();
                                           return new BoundsResult(Status.READY,
                                                                   braking.bounds(begin, end), 1);
                                       }));
            }
            var nativeActors =
                actors.stream()
                    .map(value
                         -> new NativeNeighbors.Actor(value.observation(), value.envelope(),
                                                      NativeNeighbors.Knowledge.LINEAR_VELOCITY,
                                                      Optional.empty()))
                    .toList();
            try (
                var neighbors =
                    NativeNeighbors
                        .build(new NativeNeighbors.Description(EPOCH.population(), EPOCH.frame(), 0,
                                                               0, Optional.of(METADATA.coverage())),
                               nativeActors,
                               new NativeNeighbors.Limits(WORK, BYTES, BYTES, 2, 2, BYTES, BYTES))
                        .neighbors()
                        .orElseThrow()) {
                population = neighbors
                                 .prepare(new NativePopulation.Settings(
                                              SEPARATION.horizon(), SEPARATION.maximumActorSpeed(),
                                              SEPARATION.maximumActorRadius(),
                                              SEPARATION.clearance(), new Vec3(1, 0, 0), 0, 0, 0),
                                          BYTES)
                                 .population()
                                 .orElseThrow();
            }
        }
        Report verify(boolean raw, long work, long bytes) {
            return raw ? GroupStop.verify(METADATA, actors, members, DURATION, SEPARATION,
                                          limits(work, bytes))
                       : GroupStop.verify(population, EPOCH, members, DURATION, proof(work, bytes));
        }
        void unchanged() {
            for (int index = 0; index < actors.size(); ++index) {
                require(group.drivers.get(index).current.equals(actors.get(index).observation()) &&
                            group.owners.get(index).report().phase() == Phase.ACTIVE &&
                            group.owners.get(index).report().authority() == Authority.OWNED,
                        "proof does not request interruption or publish physical effects");
            }
        }
        void stop() {
            var commands = new ArrayList<Command>();
            for (int index = 0; index < group.owners.size(); ++index) {
                var owner = group.owners.get(index);
                owner.requestInterruption();
                var observed = group.drivers.get(index).current;
                commands.add(owner.propose(observed, .125).command().orElseThrow());
            }
            require(commands.stream().allMatch(command -> command.kind() == CommandKind.INTERRUPT),
                    "host receives the actual interrupt commands");
            group.apply(commands);
            stopped = true;
        }
        @Override
        public void close() {
            onBounds = () -> {};
            population.close();
            if (!stopped)
                stop();
            group.close();
        }
    }

    private static void composition() {
        try (var scenario = new Scenario()) {
            require(scenario.verify(true, WORK, BYTES).status() == Status.READY &&
                        scenario.verify(false, WORK, BYTES).status() == Status.READY &&
                        scenario.calls > 0,
                    "both forms consume real braking bounds");
            scenario.unchanged();
        }
        try (var scenario = new Scenario();
             var fixture = new JniSessionContract.Fixture("rgn.lpastar")) {
            var session = fixture.open();
            JniExecutionContract.ready(session);
            JniExecutionContract.admit(session);
            var owner = BoundExecution.view(session);
            var driver = new ExecutionDriver(Long.MIN_VALUE + 42, EPOCH.world(),
                                             JniMovementSourceContract.state(0));
            var command = owner.propose(driver.current, .125).command().orElseThrow();
            owner.acknowledge(driver.apply(command, null));
            try {
                var braking = new ExecutionDriver.Braking(driver.current.state());
                var member = new Member(
                    owner, command.execution(), command.sequence(), 1, 1e-6, braking.terminal(),
                    (begin, end,
                     available) -> new BoundsResult(Status.READY, braking.bounds(begin, end), 1));
                require(GroupStop
                                .verify(METADATA,
                                        List.of(scenario.actors.getFirst(), actor(driver.current)),
                                        List.of(scenario.members.getFirst(), member), DURATION,
                                        SEPARATION, limits(WORK, BYTES))
                                .status() == Status.READY,
                        "the same proof captures a real plan and incremental session engagement");
            } finally {
                JniExecutionContract.stop(session, driver);
            }
        }
    }
    private static void contracts() {
        try (var scenario = new Scenario()) {
            var member = scenario.members.getFirst();
            scenario.members.set(0, new Member(member.owner(), member.execution(),
                                               member.receiptSequence() + 1, member.actorIndex(),
                                               member.trackingError(), member.terminal(),
                                               member.trace()));
            require(scenario.verify(true, WORK, BYTES).status() == Status.STALE &&
                        scenario.verify(false, WORK, BYTES).status() == Status.STALE,
                    "stale receipt in both forms");
            scenario.members.set(0, member);
            require(GroupStop
                            .verify(scenario.population,
                                    new ProofEpoch(EPOCH.world(), EPOCH.population(),
                                                   new Revision(99, 2)),
                                    scenario.members, DURATION, proof(WORK, BYTES))
                            .status() == Status.STALE,
                    "frame epoch checked before querying host bounds");
            require(
                GroupStop
                        .verify(scenario.population, EPOCH, scenario.members, 2, proof(WORK, BYTES))
                        .status() == Status.UNSUPPORTED,
                "stop interval must be shorter than the live phase");
            var terminal = member.terminal();
            scenario.members.set(0, new Member(member.owner(), member.execution(),
                                               member.receiptSequence(), member.actorIndex(),
                                               member.trackingError(),
                                               new State(terminal.position(), new Vec3(1, 0, 0),
                                                         terminal.support(), terminal.hostState()),
                                               member.trace()));
            require(scenario.verify(false, WORK, BYTES).status() == Status.INVALID &&
                        scenario.calls == 0,
                    "all preconditions precede trace callbacks");
            var distant = new Vec3(25, 2, 25);
            scenario.members.set(
                0,
                new Member(member.owner(), member.execution(), member.receiptSequence(),
                           member.actorIndex(), member.trackingError(), terminal,
                           (begin, end, available)
                               -> new BoundsResult(Status.READY, new Bounds(distant, distant), 1)));
            require(scenario.verify(true, WORK, BYTES).status() == Status.CALLBACK_FAILURE,
                    "native trajectory rejects a bound omitting the actual endpoints");
            scenario.unchanged();
        }
    }
    private static void ownership() {
        try (var scenario = new Scenario()) {
            CompletableFuture
                .runAsync(()
                              -> expect(IllegalStateException.class,
                                        () -> scenario.verify(false, WORK, BYTES)))
                .join();
            var failure = new IllegalStateException("original stop bounds failure");
            scenario.onBounds = () -> {
                require(scenario.verify(false, WORK, BYTES).status() == Status.REENTRANT &&
                            scenario.verify(true, WORK, BYTES).status() == Status.REENTRANT,
                        "neither proof can reenter from host bounds");
                expect(IllegalStateException.class, scenario.population::close);
                expect(IllegalStateException.class, scenario.group.plans.getFirst()::close);
                throw failure;
            };
            for (boolean raw : List.of(false, true)) {
                try {
                    scenario.verify(raw, WORK, BYTES);
                    throw new AssertionError("expected host error");
                } catch (IllegalStateException error) {
                    require(error.getCause() == failure,
                            "public stop retains its first host cause");
                }
            }
            scenario.onBounds = () -> {};
            require(scenario.verify(false, WORK, BYTES).status() == Status.READY,
                    "owner scopes are released on the failed call");
            scenario.unchanged();
        }
    }
    private static void resources() {
        try (var scenario = new Scenario()) {
            for (boolean raw : List.of(false, true)) {
                var measured = scenario.verify(raw, WORK, BYTES);
                require(measured.status() == Status.READY, "measure native proof");
                var exact = scenario.verify(raw, measured.work(), measured.peakBytes());
                require(exact.status() == Status.READY && exact.work() == measured.work() &&
                            exact.peakBytes() == measured.peakBytes(),
                        "exact cap is repeatable");
                require(
                    scenario.verify(raw, measured.work() - 1, measured.peakBytes()).status() ==
                            Status.WORK_LIMIT &&
                        scenario.verify(raw, measured.work(), measured.peakBytes() - 1).status() ==
                            Status.MEMORY_LIMIT,
                    "one less credit or byte refuses");
            }
            var member = scenario.members.getFirst();
            scenario.members.set(
                0, new Member(
                       member.owner(), member.execution(), member.receiptSequence(),
                       member.actorIndex(), member.trackingError(), member.terminal(),
                       (begin, end, available) -> new BoundsResult(Status.UNSUPPORTED, null, -1)));
            require(scenario.verify(false, WORK, BYTES).status() == Status.WORK_LIMIT,
                    "invalid callback debit refuses even with a generous grant");
            scenario.unchanged();
        }
    }
    private static void consumers() {
        try (var scenario = new Scenario()) {
            require(scenario.verify(false, WORK, BYTES).status() == Status.READY,
                    "prove before stopping");
            scenario.unchanged();
            scenario.stop();
            for (int index = 0; index < scenario.members.size(); ++index) {
                var current = scenario.group.drivers.get(index).current;
                var observed = scenario.actors.get(index).observation();
                var owner = scenario.group.owners.get(index);
                require(current.state().equals(scenario.brakes.get(index).terminal()) &&
                            current.time() == observed.time() + DURATION &&
                            current.version() == observed.version() + 1 &&
                            current.owner().isEmpty() &&
                            owner.report().phase() == Phase.INTERRUPTED &&
                            owner.report().authority() == Authority.FREE,
                        "receipts release the actual owners");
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
        System.out.println("JNI group stop " + args[1] + ": OK");
    }
}

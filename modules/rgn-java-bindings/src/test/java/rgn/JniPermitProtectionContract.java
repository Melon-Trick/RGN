// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;
import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.concurrent.atomic.AtomicReference;
import rgn.coordination.PermitProtection;
import rgn.coordination.PhaseCoordination;
import rgn.internal.jni.coordination.NativePermitProtection;
import rgn.internal.jni.movement.NativeEngagement;
import rgn.internal.jni.navigation.execution.BoundExecution;
import rgn.internal.jni.navigation.execution.ExecutionValues;
import rgn.internal.jni.navigation.steering.NativeSteeringExecution;
import rgn.internal.runtime.NativeLibrary;
import rgn.movement.Observation;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.execution.MovementExecution.Command;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.ExecutionException;
import rgn.navigation.execution.MovementExecution.Issue;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.support.Revision;
import rgn.support.Status;

/** Physical host registrations retain protection until the actual pending effect is settled. */
public final class JniPermitProtectionContract {
    private static void require(boolean condition, String message) {
        if (!condition)
            throw new AssertionError(message);
    }
    private static void refused(Status status, Runnable action) {
        try {
            action.run();
        } catch (ExecutionException failure) {
            require(failure.status() == status, "expected " + status + ": " + failure.status());
            return;
        }
        throw new AssertionError("Expected " + status);
    }
    static final class Scenario implements AutoCloseable {
        final JniCoordinatedContract.Fixture fixture = new JniCoordinatedContract.Fixture();
        final NativeSteeringExecution raw =
            JniSteeringExecutionContract.owner(fixture.build(fixture.input(0)));
        final MovementExecution execution = BoundExecution.view(raw);
        final PhaseCoordination.Permit permit;
        final PermitProtection protection;
        Scenario() {
            var value = fixture.permit(Optional.empty());
            // Registration keeps metadata only. The real peer proofs are separately
            // prepared in fixture.input(0), not manufactured by this empty list.
            permit = new PhaseCoordination.Permit(
                value.revision(), value.population(), value.frame(), value.body(),
                value.observationVersion(), value.sampledAt(), value.duration(), List.of(),
                new PhaseCoordination.Limits(100, 4096, 4096));
            protection = PermitProtection.open(permit.revision().identity(),
                                               NativePermitProtection.controls().peerBytes());
        }
        Command pending() {
            return raw.pending()
                .command()
                .map(ExecutionValues::command)
                .orElseGet(
                    () -> execution.propose(fixture.self.current, 1).command().orElseThrow());
        }
        void offer() {
            require(protection.offer(permit, fixture.self.current).status() == Status.READY,
                    "offer metadata");
        }
        void begin() {
            offer();
            var command = pending();
            var committed = protection.commit(execution, command, fixture.self.current, 1);
            require(committed.status() == Status.READY && committed.work() == 1 &&
                        committed.state() == PermitProtection.State.COMMITTED,
                    "same actual begin commits native registration");
            execution.acknowledge(
                fixture.self.apply(command, ExecutionDriver.references(execution, command)));
        }
        void finish() {
            for (int index = 0;
                 index < 8 && execution.report().phase() != MovementExecution.Phase.COMPLETED;
                 ++index) {
                var command = pending();
                require(command.kind() == CommandKind.ADVANCE, "actual physical advance");
                var receipt =
                    fixture.self.apply(command, ExecutionDriver.references(execution, command));
                var observed = receipt.observation().orElseThrow();
                // Private endpoint inside the host transaction, before publishing
                // the final receipt's release. The state is physically integrated.
                var protectedEndpoint = new Observation(
                    observed.body(), observed.source(), observed.version(), observed.time(),
                    observed.state(), Optional.of(command.execution()));
                var beforeCheck = protection.read();
                var pending = raw.pending();
                require(
                    protection.matches(execution, command, protectedEndpoint).equals(beforeCheck) &&
                        protection.read().equals(beforeCheck) && pending.command().isPresent() &&
                        raw.pending().equals(pending),
                    "matching the pending advance preserves protection, command and credits");
                var withoutOwner =
                    new Observation(observed.body(), observed.source(), observed.version(),
                                    observed.time(), observed.state(), Optional.empty());
                var unmatched = protection.matches(execution, command, withoutOwner);
                require(unmatched.status() == Status.REFUSED && unmatched.work() == 0 &&
                            protection.read().equals(beforeCheck),
                        "observation without the physical owner leaves the protection intact");
                var status =
                    protection.complete(execution, command, protectedEndpoint, 1e-6, 1e-6).status();
                require(status == (command.finalAdvance() ? Status.READY : Status.REFUSED),
                        "only the final physical endpoint completes protection");
                execution.acknowledge(receipt);
            }
            require(execution.report().phase() == MovementExecution.Phase.COMPLETED &&
                        fixture.self.current.owner().isEmpty() &&
                        protection.read().state() == PermitProtection.State.IDLE,
                    "receipt releases same authority");
        }
        @Override
        public void close() {
            protection.close();
            raw.close();
            fixture.close();
        }
    }
    private static void composition() {
        try (var scenario = new Scenario()) {
            var registration = scenario.protection;
            require(registration.read().state() == PermitProtection.State.IDLE, "initial idle");
            scenario.offer();
            require(registration.read().state() == PermitProtection.State.OFFERED &&
                        registration.read().protectedUntil().isEmpty(),
                    "offer does not own a physical effect");
            refused(Status.REFUSED, registration::close);
            require(registration.revoke(scenario.permit.revision()).state() ==
                        PermitProtection.State.IDLE,
                    "withdraw before effect");
        }
        try (var scenario = new Scenario()) {
            scenario.begin();
            require(scenario.protection.read().protectedUntil().orElseThrow() == 1,
                    "explicit protection deadline");
            refused(Status.AUTHORITY_UNRESOLVED, scenario.protection::close);
            require(scenario.protection.revoke(scenario.permit.revision()).state() ==
                        PermitProtection.State.RETIRING,
                    "revoke cannot release physical protection");
            refused(Status.AUTHORITY_UNRESOLVED, scenario.protection::close);
            scenario.finish();
        }
    }
    private static void contracts() {
        try (var scenario = new Scenario()) {
            scenario.offer();
            var command = scenario.pending();
            var other = BoundExecution.view(scenario.fixture.peer);
            require(scenario.protection
                                .matches(scenario.execution, command, scenario.fixture.self.current)
                                .status() == Status.REFUSED &&
                        scenario.protection.matches(other, command, scenario.fixture.self.current)
                                .status() == Status.ABSENT,
                    "the match requires committed protection and the exact authority");
            require(scenario.protection.commit(other, command, scenario.fixture.self.current, 10)
                            .status() == Status.ABSENT,
                    "another native owner cannot authenticate the effect key");
            var fake = new Command(command.execution(), command.sequence(), CommandKind.ADVANCE,
                                   command.before(), command.phase(), 0, 1, true, true,
                                   command.regionalRevision(), command.regionalContinuation(),
                                   command.coordination(), command.steeringBoundary());
            require(
                scenario.protection
                        .complete(scenario.execution, fake, scenario.fixture.self.current, 100, 100)
                        .status() == Status.REFUSED,
                "copied Java command cannot turn pending begin into final advance");
            require(scenario.protection.revoke(new Revision(991, 1)).status() == Status.STALE &&
                        scenario.fixture.self.effects == 0,
                    "invalid keys refuse before any self effect");
            require(scenario.protection
                            .commit(scenario.execution, command, scenario.fixture.self.current, 1)
                            .status() == Status.READY,
                    "failed authentication preserves real pending command");
            scenario.execution.acknowledge(scenario.fixture.self.apply(command, null));
            require(scenario.protection
                            .matches(scenario.execution, command, scenario.fixture.self.current)
                            .status() == Status.ABSENT,
                    "settled command no longer has a native pending value");
            require(
                scenario.protection
                        .complete(scenario.execution, command, scenario.fixture.self.current, 0, 0)
                        .status() == Status.ABSENT,
                "settled command cannot be reused");
            scenario.pending();
            require(scenario.protection
                            .matches(scenario.execution, command, scenario.fixture.self.current)
                            .status() == Status.STALE,
                    "the old sequence cannot match against a different pending command");
            scenario.finish();
        }
    }
    private static void ownership() throws Exception {
        try (var scenario = new Scenario()) {
            scenario.begin();
            var command = scenario.pending();
            var observed = scenario.fixture.self.current;
            var failure = new AtomicReference<Throwable>();
            var thread = new Thread(() -> {
                try {
                    scenario.protection.matches(scenario.execution, command, observed);
                } catch (Throwable error) {
                    failure.set(error);
                }
            });
            thread.start();
            thread.join();
            require(failure.get() instanceof IllegalStateException &&
                        scenario.protection.read().state() == PermitProtection.State.COMMITTED,
                    "foreign thread cannot borrow the pending command for a match");
            scenario.finish();
        }
        try (var scenario = new Scenario()) {
            var before = scenario.protection.read();
            var failure = new AtomicReference<Throwable>();
            var thread = new Thread(() -> {
                try {
                    scenario.protection.close();
                } catch (Throwable error) {
                    failure.set(error);
                }
            });
            thread.start();
            thread.join();
            require(failure.get() instanceof IllegalStateException &&
                        scenario.protection.read().equals(before),
                    "foreign thread cannot destroy registration");
            scenario.protection.close();
            scenario.protection.close();
            try {
                scenario.protection.read();
                throw new AssertionError("closed registration read");
            } catch (IllegalStateException expected) {
            }
        }
        try (var fixture = new JniCoordinatedContract.Fixture();
             var registration = NativePermitProtection.open(950, 4096)) {
            fixture.source.nested = () -> {
                refused(Status.REENTRANT, registration::read);
                refused(Status.REENTRANT, registration::close);
            };
            try (var execution =
                     JniSteeringExecutionContract.owner(fixture.build(fixture.input(1)))) {
                require(fixture.source.calls > 0 &&
                            registration.read().state() == PermitProtection.State.IDLE,
                        "callback cannot retire registration and first scope survives");
                JniExecutionContract.finish(execution, fixture.self);
            }
        }
    }
    private static void resources() {
        var size = NativePermitProtection.controls().peerBytes();
        refused(Status.MEMORY_LIMIT, () -> NativePermitProtection.open(990, size - 1));
        try (var registration = NativePermitProtection.open(990, size)) {
            require(registration.read().status() == Status.READY, "exact native cap");
        }
        try (var scenario = new Scenario()) {
            scenario.offer();
            var command = scenario.pending();
            var failed = scenario.protection.commit(scenario.execution, command,
                                                    scenario.fixture.self.current, 0);
            require(failed.status() == Status.WORK_LIMIT && failed.work() == 0 &&
                        failed.state() == PermitProtection.State.OFFERED &&
                        scenario.fixture.self.effects == 0,
                    "zero explicit commit cap preserves offer and command");
            var result = scenario.protection.commit(scenario.execution, command,
                                                    scenario.fixture.self.current, 1);
            require(result.status() == Status.READY && result.work() == 1,
                    "exact one-credit native commit");
            scenario.execution.acknowledge(scenario.fixture.self.apply(command, null));
            scenario.finish();
        }
    }
    private static void consumers() {
        try (var scenario = new Scenario()) {
            scenario.begin();
            scenario.finish();
        }
        try (var scenario = new Scenario()) {
            scenario.begin();
            var advance = scenario.execution.propose(scenario.fixture.self.current, .25)
                              .command()
                              .orElseThrow();
            scenario.execution.acknowledge(scenario.fixture.self.apply(
                advance, ExecutionDriver.references(scenario.execution, advance)));
            scenario.execution.requestInterruption();
            var stop = scenario.pending();
            require(stop.kind() == CommandKind.INTERRUPT, "actual pending stop");
            var unknown = new Receipt(stop.execution(), stop.sequence(), Disposition.UNKNOWN,
                                      Issue.NONE, Status.READY, Optional.empty(),
                                      stop.regionalRevision(), stop.regionalContinuation(),
                                      stop.coordination(), stop.steeringBoundary());
            require(
                scenario.protection.completeVerifiedStop(scenario.execution, unknown).status() ==
                        Status.REFUSED &&
                    scenario.protection.read().protectedUntil().isPresent(),
                "unknown receipt cannot release protection");
            var brake = new ExecutionDriver.Braking(scenario.fixture.self.current.state());
            double end = scenario.fixture.self.current.time() + brake.duration();
            var peerBounds = scenario.fixture.engagement.bounds(
                scenario.fixture.self.current.time(), end, new NativeEngagement.Limits(1000, 4096));
            // Host fixture's cuboids have half-width .3. Verify this actual peer
            // program and the independent actor at x=20 before the joint fallback.
            require(peerBounds.status() == Status.READY &&
                        brake.bounds(0, brake.duration()).maximum().x() + .3 <
                            peerBounds.bounds().orElseThrow().minimum().x() - .3 &&
                        end < 1,
                    "host verifies disjoint whole-body fallback under original peer program");
            var applied = scenario.fixture.self.apply(stop, null);
            require(
                scenario.protection.completeVerifiedStop(scenario.execution, applied).status() ==
                    Status.READY,
                "exact applied stop releases registration");
            scenario.execution.acknowledge(applied);
            require(scenario.execution.report().phase() == MovementExecution.Phase.INTERRUPTED &&
                        scenario.protection.read().protectedUntil().isEmpty(),
                    "same interrupted authority settles");
        }
    }
    public static void main(String[] args) throws Exception {
        NativeLibrary.load(Path.of(args[0]));
        var category = args[args.length - 1];
        switch (category) {
        case "composition" -> composition();
        case "contracts" -> contracts();
        case "ownership" -> ownership();
        case "resources" -> resources();
        case "consumers" -> consumers();
        default -> throw new IllegalArgumentException(category);
        }
        System.out.println("JNI permit protection " + category + ": OK");
    }
}

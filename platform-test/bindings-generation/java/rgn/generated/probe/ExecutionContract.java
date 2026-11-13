// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.generated.probe;

import java.math.BigInteger;
import java.util.Optional;
import java.util.concurrent.atomic.AtomicReference;
import rgn.internal.jni.support.NativeOwner;

/** Commands and observations come from native execution and Studio's physical host. */
public final class ExecutionContract {
    private static final double STEP = .125;
    private static BigInteger number(long value) { return BigInteger.valueOf(value); }
    private static ExecutionSetup setup(boolean ground, long navigation, long physics, long bytes) {
        return new ExecutionSetup(
            new MovementChecks(number(65536), 1e-7, 1e-7),
            new MovementExecutionSettings(1e-7, 1e-7, 1e-7, STEP, number(65536), Optional.empty()),
            number(navigation), number(physics), number(bytes), ground);
    }
    private static ExecutionAssembly assembly(boolean ground) {
        return new ExecutionAssembly(setup(ground, 1000000, 1000000, 1 << 20));
    }
    private static void require(boolean condition, String message) {
        if (!condition)
            throw new AssertionError(message);
    }
    private static void expect(Class<? extends Throwable> type, Runnable action) {
        try {
            action.run();
        } catch (Throwable failure) {
            if (type.isInstance(failure))
                return;
            throw failure;
        }
        throw new AssertionError("Expected " + type.getSimpleName());
    }
    private static void begin(ExecutionAssembly owner) {
        require(owner.propose(STEP).event() == ExecutionEvent.commandReady && owner.hasPending(),
                "real BEGIN proposal");
        require(owner.appliedCommands().signum() == 0 && owner.observation().owner().isEmpty(),
                "proposal has no physical effect");
        require(owner.apply(ReceiptDelivery.confirmed).event() == ExecutionEvent.began &&
                    owner.report().authority() == ExecutionAuthority.owned &&
                    owner.observation().owner().isPresent(),
                "applied BEGIN owns the body");
    }
    private static void advance(ExecutionAssembly owner) {
        owner.propose(STEP);
        require(owner.hasPending(), "native ADVANCE proposal");
        owner.apply(ReceiptDelivery.confirmed);
        require(owner.physicsSteps().signum() > 0 && owner.observation().state().position().x() > 1,
                "independent force integration moved the body");
    }
    private static void finish(ExecutionAssembly owner) {
        // Explicit bounded host event loop, not a solver retry or grant renewal.
        for (int frame = 0; frame < 128; ++frame) {
            var phase = owner.report().phase();
            if (phase == ExecutionPhase.completed || phase == ExecutionPhase.interrupted) {
                require(!owner.hasPending() &&
                            owner.report().authority() == ExecutionAuthority.notOwned &&
                            owner.observation().owner().isEmpty(),
                        "observed physical release");
                return;
            }
            require(phase != ExecutionPhase.failed, "unexpected native failure " + owner.report());
            if (owner.hasPending()) {
                if (owner.stopping())
                    owner.safetyTick(STEP);
                owner.reconcile();
            } else {
                owner.propose(STEP);
                require(owner.hasPending(), "next native command");
                owner.apply(ReceiptDelivery.confirmed);
            }
        }
        throw new AssertionError("Physical fixture did not settle within its explicit frame cap");
    }
    private static void generation() {
        require(ExecutionAssembly.class.getSuperclass() == NativeOwner.class,
                "existing checked owner protocol");
        require(ExecutionReport.class.isRecord() && ExecutionSetup.class.isRecord() &&
                    MovementObservation.class.isRecord(),
                "native fields generated into typed values");
        try (var owner = assembly(true)) {
            require(owner.report().authority() == ExecutionAuthority.notOwned &&
                        !owner.hasPending(),
                    "unstarted owner can close without any host effect");
        }
    }
    private static void engagements() {
        for (boolean ground : new boolean[] {true, false}) {
            try (var owner = assembly(ground)) {
                begin(owner);
                advance(owner);
                require(owner.observation().state().support().isPresent() == ground,
                        "real ground/free-space host state");
                expect(IllegalStateException.class, owner::close);
                finish(owner);
                require(owner.report().phase() == ExecutionPhase.completed &&
                            Math.abs(owner.observation().state().position().x() - 3) <= 1e-7,
                        "physical nominal endpoint");
            }
        }
    }
    private static void ownership() throws Exception {
        var owner = assembly(true);
        owner.propose(STEP);
        var sequence = owner.pendingSequence();
        var report = owner.report();
        var navigation = owner.navigationUsed();
        var physics = owner.physicsUsed();
        expect(IllegalStateException.class, owner::close);
        expect(IllegalStateException.class, owner::close);
        require(owner.pendingSequence().equals(sequence) && owner.report().equals(report) &&
                    owner.navigationUsed().equals(navigation) &&
                    owner.physicsUsed().equals(physics) && owner.appliedCommands().signum() == 0,
                "refusal retains command, state and grants without callback or stop");
        var foreign = new AtomicReference<Throwable>();
        Thread.ofVirtual()
            .start(() -> {
                try {
                    owner.close();
                } catch (Throwable error) {
                    foreign.set(error);
                }
            })
            .join();
        require(foreign.get() instanceof WrongThreadException,
                "foreign close cannot touch the authority");
        owner.apply(ReceiptDelivery.lost);
        require(owner.hasPending() && owner.report().authority() == ExecutionAuthority.unknown &&
                    owner.observation().owner().isPresent(),
                "lost receipt after a real effect");
        var applied = owner.appliedCommands();
        expect(IllegalStateException.class, owner::close);
        owner.reconcile();
        require(owner.report().authority() == ExecutionAuthority.owned &&
                    owner.appliedCommands().equals(applied),
                "ledger reconciliation without duplicate submit");
        finish(owner);
        owner.close();
        owner.close();
        expect(IllegalStateException.class, owner::report);
    }
    private static void resources() {
        var input = setup(true, 1000000, 1000000, 1 << 20);
        var invalidRecovery = new NavigationRecoverySettings(
            Optional.of(new RecoveryDeviationLimits(-1, 0)), RecoveryContinuation.stop,
            RecoveryContinuation.stop, false);
        var settings = new MovementExecutionSettings(1e-7, 1e-7, 1e-7, STEP, number(65536),
                                                     Optional.of(invalidRecovery));
        try (var owner = new ExecutionAssembly(
                 new ExecutionSetup(input.checks(), settings, input.navigationWork(),
                                    input.physicsWork(), input.memoryBytes(), input.ground()))) {
            owner.propose(STEP);
            require(
                owner.report().phase() == ExecutionPhase.failed &&
                    owner.report().problem().issue() == ExecutionIssue.invalidSettings &&
                    !owner.hasPending(),
                "non-aggregate recovery field reaches native validation instead of being dropped");
        }
        expect(IllegalStateException.class,
               () -> new ExecutionAssembly(setup(true, 0, 1000000, 1 << 20)));
        expect(IllegalStateException.class,
               () -> new ExecutionAssembly(setup(true, 1000000, 1000000, 0)));
        expect(IllegalArgumentException.class,
               () -> new ExecutionAssembly(setup(true, -1, 1000000, 1 << 20)));
        try (var owner = new ExecutionAssembly(setup(true, 1000000, 0, 1 << 20))) {
            expect(IllegalStateException.class, () -> owner.propose(STEP));
            require(!owner.hasPending() && owner.physicsUsed().signum() == 0 &&
                        owner.report().authority() == ExecutionAuthority.notOwned,
                    "observation refused before command under literal zero grant");
        }
        try (var owner = assembly(false)) {
            owner.propose(STEP);
            expect(IllegalStateException.class,
                   () -> owner.apply(ReceiptDelivery.exceptionAfterEffect));
            require(owner.hasPending() && owner.observation().owner().isPresent() &&
                        owner.appliedCommands().equals(BigInteger.ONE),
                    "host exception cannot erase its applied effect");
            var sequence = owner.pendingSequence();
            expect(IllegalStateException.class, owner::close);
            require(owner.pendingSequence().equals(sequence),
                    "exception and refused close preserve the same command");
            owner.reconcile();
            require(owner.appliedCommands().equals(BigInteger.ONE),
                    "explicit ledger lookup has no second effect");
            finish(owner);
        }
    }
    private static void settlement() throws Exception {
        for (boolean ground : new boolean[] {true, false}) {
            try (var owner = assembly(ground)) {
                begin(owner);
                advance(owner);
                owner.requestInterruption();
                expect(IllegalStateException.class, owner::close);
                owner.propose(STEP);
                owner.apply(ReceiptDelivery.lost);
                expect(IllegalStateException.class, owner::close);
                finish(owner);
                require(owner.report().phase() == ExecutionPhase.interrupted &&
                            owner.observation().state().velocity().equals(new Vec3(0, 0, 0)),
                        "observed braking and release, no nominal snap");
            }
        }
        var failure = new AtomicReference<Throwable>();
        Thread.ofVirtual()
            .start(() -> {
                try (var owner = assembly(true)) {
                    begin(owner);
                    Thread.sleep(1);
                    finish(owner);
                } catch (Throwable error) {
                    failure.set(error);
                }
            })
            .join();
        require(failure.get() == null, "virtual owner after suspension: " + failure.get());
    }
    public static void main(String[] args) throws Exception {
        System.load(args[0]);
        switch (args[1]) {
        case "generation" -> generation();
        case "engagements" -> engagements();
        case "ownership" -> ownership();
        case "resources" -> resources();
        case "settlement" -> settlement();
        default -> throw new IllegalArgumentException(args[1]);
        }
        System.out.println("Generated execution " + args[1] + " passed");
    }
}

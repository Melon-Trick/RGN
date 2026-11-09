// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.concurrent.atomic.AtomicReference;
import rgn.coordination.PermitProtection;
import rgn.motion.steering.Steering;
import rgn.navigation.execution.MovementExecution.ExecutionException;
import rgn.support.Status;

/** Direct coordination consumers and registration lifetime, without a broad steering campaign. */
public final class CoordinationContract {
    private CoordinationContract() {}

    public static void main(String[] args) throws Exception {
        if (args.length == 2)
            BindingPackageContract.verifyPackage(args);
        var steering = Steering.load(Path.of(args[0]));
        registration();
        FormationGroupContract.run(steering);
        System.out.println(
            "PASS coordination: values, physics, lifetime/thread, resources, composition");
    }

    private static void registration() throws Exception {
        for (var input : new long[][] {{0, 4096}, {1, -1}}) {
            try (var unexpected = PermitProtection.open(input[0], input[1])) {
                throw new AssertionError("invalid registration accepted");
            } catch (IllegalArgumentException expected) {
            }
        }
        try (var unexpected = PermitProtection.open(991, 0)) {
            throw new AssertionError("zero byte cap accepted");
        } catch (ExecutionException expected) {
            require(expected.status() == Status.MEMORY_LIMIT, "native registration byte limit");
        }
        var registration = PermitProtection.open(991, 4096);
        try {
            var before = registration.read();
            require(before.status() == Status.READY && before.state() == PermitProtection.State.IDLE
                    && before.protectedUntil().isEmpty(),
                "new registration owns no physical effect");
            var readFailure = new AtomicReference<Throwable>();
            var closeFailure = new AtomicReference<Throwable>();
            var other = new Thread(() -> {
                try {
                    registration.read();
                } catch (Throwable failure) {
                    readFailure.set(failure);
                }
                try {
                    registration.close();
                } catch (Throwable failure) {
                    closeFailure.set(failure);
                }
            });
            other.start();
            other.join();
            require(readFailure.get() instanceof IllegalStateException
                    && closeFailure.get() instanceof IllegalStateException,
                "another thread cannot inspect or destroy the native registration");
            require(registration.read().equals(before),
                "wrong-thread refusal retains the same registration and report");
        } finally {
            registration.close();
        }
        registration.close();
        try {
            registration.read();
            throw new AssertionError("closed registration read accepted");
        } catch (IllegalStateException expected) {
            require(expected.getMessage().contains("closed"), "explicit closed registration");
        }
    }

    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
}

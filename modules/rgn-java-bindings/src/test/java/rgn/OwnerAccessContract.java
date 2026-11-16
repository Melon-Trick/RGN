// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.reflect.Proxy;
import java.nio.file.Path;
import java.util.concurrent.atomic.AtomicReference;
import rgn.internal.jni.navigation.execution.BoundExecution;
import rgn.internal.jni.navigation.plan.BoundPlan;
import rgn.navigation.NavigationPlan;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.ground.GroundPlanner;
import rgn.support.Revision;
import rgn.support.Status;

/** Owner-boundary regressions sharing the existing physical Ground fixture. */
public final class OwnerAccessContract {
    private OwnerAccessContract() {}

    public static void main(String[] args) throws Exception {
        if (args.length == 2)
            BindingPackageContract.verifyPackage(args);
        var planner = GroundPlanner.load(Path.of(args[0]));
        signatures();
        ownership(planner);
        callbackFailure(planner);
        System.out.println(
            "PASS owner access: values, lifetime/thread, reentrancy, errors/work, transfer");
    }

    private static void ownership(GroundPlanner planner) throws InterruptedException {
        var host = new GroundContract.Host(.5);
        try (var plan = planner.open(GroundContract.request(12, 1024, 4_000_000), host)) {
            int[] callbacks = {0};
            host.onValidate = () -> {
                ++callbacks[0];
                refused(Status.REENTRANT, plan::report);
                refused(Status.REENTRANT, plan::close);
            };
            var before = GroundContract.finish(plan, Status.READY);
            require(callbacks[0] > 0, "owner was exercised inside physical validation");
            var owner = BoundPlan.nativeValue(plan);
            owner.checkOpen();
            require(plan.report().equals(before), "inspection does not spend or renew native work");
            var accessFailure = new AtomicReference<Throwable>();
            var closeFailure = new AtomicReference<Throwable>();
            var thread = new Thread(() -> {
                try {
                    plan.report();
                } catch (Throwable error) {
                    accessFailure.set(error);
                }
                try {
                    plan.close();
                } catch (Throwable error) {
                    closeFailure.set(error);
                }
            });
            thread.start();
            thread.join();
            require(accessFailure.get() instanceof WrongThreadException &&
                        closeFailure.get() instanceof WrongThreadException,
                    "foreign thread cannot access or release the owner");
            require(plan.report().equals(before), "owner remains available after the two refusals");

            var foreignPlan = foreign(NavigationPlan.class);
            expectInvalid(() -> BoundPlan.nativeValue(foreignPlan));
            var foreignExecution = foreign(MovementExecution.class);
            expectInvalid(() -> BoundExecution.nativeOwner(foreignExecution));

            var execution = plan.admit(new Revision(911, 1));
            require(BoundExecution.nativeOwner(execution) == owner,
                    "execution view uses the admitted plan's owner");
            expectClosed(() -> plan.advance(1));
            expectClosed(() -> plan.admit(new Revision(911, 2)));
            var executionBefore = execution.report();
            expectInvalid(() -> execution.stageRegional(foreignPlan, new Revision(912, 1), 4096));
            require(execution.report().equals(executionBefore),
                    "foreign successor leaves authority unchanged");
            plan.close();
            expectClosed(owner::checkOpen);
            expectClosed(execution::report);
        }
    }

    private static void callbackFailure(GroundPlanner planner) {
        var host = new GroundContract.Host(.5);
        try (var plan = planner.open(GroundContract.request(12, 1024, 4_000_000), host)) {
            var original = new ScopeFailure();
            host.onValidate = () -> { throw original; };
            var failure =
                refused(Status.CALLBACK_FAILURE, () -> GroundContract.finish(plan, Status.READY));
            require(failure.getCause() == original, "first callback cause crosses JNI unchanged");
            int validations = host.validations();
            var inspected = plan.report();
            var repeated = refused(Status.CALLBACK_FAILURE, () -> plan.advance(0));
            require(repeated.getCause() == original && host.validations() == validations,
                    "terminal preparation preserves the cause without invoking the host again");
            require(inspected.work() == failure.report().work() &&
                        repeated.report().work() == inspected.work(),
                    "inspection and terminal calls preserve consumed work");
        }
    }

    private static void signatures() {
        require(NavigationPlan.class.isInterface() && MovementExecution.class.isInterface(),
            "public owner contracts are interfaces");
        for (var type : new Class<?>[] {NavigationPlan.class, MovementExecution.class}) {
            for (var method : type.getMethods()) {
                require(method.getReturnType() != MemorySegment.class
                        && method.getReturnType() != Arena.class,
                    "no raw native return in public owner contract");
                for (var parameter : method.getParameterTypes())
                    require(parameter != MemorySegment.class && parameter != Arena.class,
                        "no raw native parameter in public owner contract");
            }
        }
    }

    private static <T> T foreign(Class<T> type) {
        return type.cast(Proxy.newProxyInstance(
            type.getClassLoader(), new Class<?>[] {type}, (proxy, method, arguments) -> {
                throw new AssertionError("foreign method invoked: " + method);
            }));
    }

    private static PlanningException refused(Status status, Runnable action) {
        try {
            action.run();
            throw new AssertionError("Expected " + status);
        } catch (PlanningException failure) {
            require(failure.report().status() == status,
                    "Expected " + status + ": " + failure.report());
            return failure;
        }
    }

    private static void expectInvalid(Runnable action) {
        try {
            action.run();
            throw new AssertionError("foreign owner accepted");
        } catch (IllegalArgumentException expected) {
        }
    }

    private static void expectClosed(Runnable action) {
        try {
            action.run();
            throw new AssertionError("invalid owner access accepted");
        } catch (IllegalStateException expected) {
        }
    }

    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }

    private static final class ScopeFailure extends RuntimeException {}
}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.reflect.Proxy;
import java.nio.file.Path;
import java.util.concurrent.atomic.AtomicReference;
import rgn.internal.runtime.navigation.NativeExecution;
import rgn.internal.runtime.navigation.PlanAccess;
import rgn.navigation.NavigationPlan;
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
        try (var plan = planner.open(
                 GroundContract.request(12, 1024, 4_000_000), new GroundContract.Host(.5))) {
            GroundContract.finish(plan, Status.READY);
            var before = plan.report();
            PlanAccess.Borrow expired;
            try (var borrow = PlanAccess.borrow(plan)) {
                expired = borrow;
                require(!borrow.handle().equals(MemorySegment.NULL)
                        && borrow.lifetime().scope().isAlive(),
                    "borrow refers to the existing owner");
                expectClosed(plan::report);
                expectClosed(plan::close);
                expectClosed(() -> PlanAccess.read(plan));
                var accessFailure = new AtomicReference<Throwable>();
                var closeFailure = new AtomicReference<Throwable>();
                var thread = new Thread(() -> {
                    try {
                        borrow.handle();
                    } catch (Throwable error) {
                        accessFailure.set(error);
                    }
                    try {
                        borrow.close();
                    } catch (Throwable error) {
                        closeFailure.set(error);
                    }
                });
                thread.start();
                thread.join();
                require(accessFailure.get() instanceof WrongThreadException
                        && closeFailure.get() instanceof WrongThreadException,
                    "foreign thread neither accesses nor releases an active borrow");
                require(
                    !borrow.handle().equals(MemorySegment.NULL), "original borrow still active");
            }
            expectClosed(expired::handle);
            require(plan.report().equals(before), "borrow neither spends nor renews native work");
            try {
                try (var borrow = PlanAccess.borrow(plan)) {
                    throw new ScopeFailure();
                }
            } catch (ScopeFailure expected) {
            }
            require(
                plan.report().equals(before), "exception closes the borrow and restores access");
            try (var read = PlanAccess.read(plan)) {
                require(plan.report().equals(before) && read.callbackFailure() == null,
                    "inspection does not enter execution or erase the report");
            }
            var callbackFailure = new ScopeFailure();
            try (var borrow = PlanAccess.borrow(plan)) {
                borrow.callbacks().failed(callbackFailure);
            }
            try (var read = PlanAccess.read(plan)) {
                require(read.callbackFailure() == callbackFailure,
                    "inspection preserves the owner's callback failure");
            }
            try (var borrow = PlanAccess.borrow(plan)) {
                require(borrow.callbackFailure() == null,
                    "the next entered call starts a new callback failure scope");
            }
            var foreignPlan = foreign(NavigationPlan.class);
            try {
                PlanAccess.borrow(foreignPlan);
                throw new AssertionError("foreign plan accepted");
            } catch (IllegalArgumentException expected) {
            }
            var foreignExecution = foreign(MovementExecution.class);
            try {
                NativeExecution.planHandle(foreignExecution);
                throw new AssertionError("foreign execution accepted");
            } catch (IllegalArgumentException expected) {
            }

            var execution = plan.admit(new Revision(911, 1));
            expectClosed(() -> plan.advance(1));
            expectClosed(() -> plan.admit(new Revision(911, 2)));
            var executionBefore = execution.report();
            try {
                execution.stageRegional(foreignPlan, new Revision(912, 1), 4096);
                throw new AssertionError("foreign successor accepted");
            } catch (IllegalArgumentException expected) {
            }
            require(execution.report().equals(executionBefore),
                "foreign successor leaves authority unchanged");
            try (var read = PlanAccess.read(plan)) {
                plan.close();
                expectClosed(read::handle);
            }
            expectClosed(execution::report);
            plan.close();
        }
        System.out.println(
            "PASS owner access: values, lifetime/thread, reentrancy, errors/work, transfer");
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

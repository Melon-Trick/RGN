// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.generated.probe;

import java.lang.reflect.Modifier;
import java.math.BigInteger;
import java.util.List;
import java.util.concurrent.atomic.AtomicReference;
import rgn.internal.jni.support.NativeOwner;

/** Tests the actual C++ budget through generated calls, never a Java budget implementation. */
public final class Contract {
    private static final BigInteger MAX =
        BigInteger.ONE.shiftLeft(Long.SIZE).subtract(BigInteger.ONE);
    private static void require(boolean value, String message) {
        if (!value)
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
    private static void generation() {
        require(WorkBudget.class.getSuperclass() == NativeOwner.class &&
                    Modifier.isFinal(WorkBudget.class.getModifiers()),
                "generated owner uses the existing protocol");
        require(!Modifier.isPublic(BudgetJni.class.getModifiers()),
                "raw pointer calls stay package private");
        require(WorkBudget.class.getConstructors().length == 1 &&
                    WorkBudget.class.getConstructors()[0].getParameterTypes()[0] ==
                        BigInteger.class,
                "deleted C++ copy constructor and raw pointers are not public constructors");
        require(WorkBudget.class.getFields().length == 0, "no public pointer/control state");
        for (var method : WorkBudget.class.getDeclaredMethods())
            require(!method.getName().equals("finalize"),
                    "no finalizer may destroy a confined owner");
    }
    private static void mappings() {
        for (var limit :
             List.of(BigInteger.ZERO, BigInteger.ONE, BigInteger.valueOf(Long.MAX_VALUE),
                     BigInteger.ONE.shiftLeft(Long.SIZE - 1), MAX)) {
            try (var budget = new WorkBudget(limit)) {
                require(budget.limit().equals(limit), "exact uint64 round trip " + limit);
                require(budget.consume(limit) && budget.used().equals(limit),
                        "native full-range reservation");
            }
        }
        expect(IllegalArgumentException.class, () -> new WorkBudget(BigInteger.valueOf(-1)));
        expect(IllegalArgumentException.class, () -> new WorkBudget(MAX.add(BigInteger.ONE)));
        expect(NullPointerException.class, () -> new WorkBudget(null));
        try (var budget = new WorkBudget(BigInteger.TEN)) {
            expect(IllegalArgumentException.class, () -> budget.consume(BigInteger.valueOf(-1)));
            expect(IllegalArgumentException.class, () -> budget.consume(MAX.add(BigInteger.ONE)));
            expect(NullPointerException.class, () -> budget.consume(null));
            require(budget.used().signum() == 0 && budget.consume(BigInteger.ONE),
                    "rejected conversion leaves owner usable");
        }
    }
    private static void ownership() throws Exception {
        var budget = new WorkBudget(BigInteger.TEN);
        var failure = new AtomicReference<Throwable>();
        Thread.ofVirtual()
            .start(() -> {
                try {
                    budget.consume(BigInteger.ONE);
                } catch (Throwable error) {
                    failure.set(error);
                }
            })
            .join();
        require(failure.get() instanceof WrongThreadException && budget.used().signum() == 0,
                "foreign Thread cannot mutate native owner");
        budget.close();
        budget.close();
        expect(IllegalStateException.class, budget::used);
        expect(IllegalStateException.class, () -> budget.consume(BigInteger.ONE));
        failure.set(null);
        Thread.ofVirtual()
            .start(() -> {
                try (var owned = new WorkBudget(BigInteger.TEN)) {
                    Thread.sleep(1);
                    require(owned.consume(BigInteger.ONE) && owned.used().equals(BigInteger.ONE),
                            "virtual owner after suspension");
                } catch (Throwable error) {
                    failure.set(error);
                }
            })
            .join();
        require(failure.get() == null, "virtual Thread identity: " + failure.get());
    }
    private static void resources() {
        try (var budget = new WorkBudget(BigInteger.TEN)) {
            require(budget.consume(BigInteger.valueOf(7)), "first reservation");
            require(!budget.consume(BigInteger.valueOf(4)) && budget.exhausted(),
                    "failed reservation latches");
            require(budget.used().equals(BigInteger.valueOf(7)) && !budget.consume(BigInteger.ZERO),
                    "no refund/reset even on zero request after exhaustion");
        }
        try (var budget = new WorkBudget(MAX)) {
            require(budget.consume(MAX) && !budget.consume(BigInteger.ONE) &&
                        budget.used().equals(MAX),
                    "no uint64 overflow at maximum");
        }
    }
    private static void consumers() {
        try (var budget = new WorkBudget(BigInteger.valueOf(100))) {
            int completed = 0;
            while (budget.consume(BigInteger.valueOf(3)))
                completed++;
            require(completed == 33 && budget.used().equals(BigInteger.valueOf(99)),
                    "consumer stops on actual cumulative native grant");
        }
    }
    public static void main(String[] args) throws Exception {
        System.load(args[0]);
        switch (args[1]) {
        case "generation" -> generation();
        case "mappings" -> mappings();
        case "ownership" -> ownership();
        case "resources" -> resources();
        case "consumers" -> consumers();
        default -> throw new IllegalArgumentException(args[1]);
        }
        System.out.println("Generated native budget " + args[1] + " passed");
    }
}

package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.MemorySegment;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicReference;
import java.util.function.Consumer;

/** Deterministic Java ownership and cleanup callback contracts, without a native library. */
public final class JavaResourceLifecycleTest {
    private JavaResourceLifecycleTest() {}

    private static final class Resource extends NativeResource {
        private Consumer<Resource> cleanup = unused -> {};
        private Consumer<Resource> after = unused -> {};
        private int destroyed;
        private int finished;

        private Resource() {
            super(null, MemorySegment.ofAddress(1));
        }

        private Resource(Thread closeOwner) {
            super(null, MemorySegment.ofAddress(1), closeOwner);
        }

        @Override
        protected void destroy(MemorySegment current) {
            require(current.address() == 1, "destroy receives the original owned handle");
            destroyed++;
            cleanup.accept(this);
        }

        @Override
        protected void afterClose() {
            finished++;
            after.accept(this);
        }
    }

    /** Runs ownership checks alongside the dependency-free Java contract suite. */
    public static void run() {
        cleanupCallback(false);
        cleanupCallback(true);
        borrowedClose();
        failedCleanup();
        threadOwnedCleanup();
    }

    private static void cleanupCallback(boolean afterHook) {
        var owner = new Resource();
        Consumer<Resource> callback = resource -> {
            require(resource.isClosed(), "closed state is published before cleanup");
            runInWorker(() -> {
                expectClosedBorrow(resource);
                resource.close();
            });
        };
        if (afterHook) owner.after = callback;
        else owner.cleanup = callback;
        owner.close();
        owner.close();
        require(owner.destroyed == 1 && owner.finished == 1, "cleanup is attempted exactly once");
    }

    private static void borrowedClose() {
        var owner = new Resource();
        owner.borrow(null, handle -> {
            try {
                owner.close();
                throw new AssertionError("an active borrowed handle was destroyed");
            } catch (IllegalStateException expected) {
                require(!owner.isClosed() && owner.destroyed == 0, "refused close preserves ownership");
            }
            return null;
        });
        owner.close();
        expectClosedBorrow(owner);
        require(owner.destroyed == 1 && owner.finished == 1, "borrow releases its lifetime guard");
    }

    private static void failedCleanup() {
        var owner = new Resource();
        var marker = new IllegalArgumentException("retained cleanup failure");
        owner.cleanup = unused -> {
            throw marker;
        };
        try {
            owner.close();
            throw new AssertionError("cleanup failure was hidden");
        } catch (IllegalArgumentException expected) {
            require(expected == marker, "original cleanup failure preserved");
        }
        owner.close();
        require(
                owner.isClosed() && owner.destroyed == 1 && owner.finished == 1,
                "failed destroy still closes the owner and runs final cleanup once");
    }

    private static void threadOwnedCleanup() {
        var owner = new Resource(Thread.currentThread());
        runInWorker(() -> expectRefusedClose(owner));
        var acquired = new CountDownLatch(1);
        var release = new CountDownLatch(1);
        var failure = new AtomicReference<Throwable>();
        var worker = Thread.ofPlatform().daemon().start(() -> {
            try {
                owner.borrow(null, handle -> {
                    require(handle.address() == 1, "worker borrows the original handle");
                    acquired.countDown();
                    await(release);
                    return null;
                });
            } catch (Throwable error) {
                failure.set(error);
            }
        });
        try {
            await(acquired);
            expectRefusedClose(owner);
        } finally {
            release.countDown();
            join(worker, failure);
        }
        owner.close();
        runInWorker(owner::close);
        require(
                owner.isClosed() && owner.destroyed == 1 && owner.finished == 1,
                "owner cleanup runs once; already closed handles are idempotent on every thread");
    }

    private static void expectRefusedClose(Resource owner) {
        try {
            owner.close();
            throw new AssertionError("close bypassed ownership or active borrow");
        } catch (IllegalStateException expected) {
            require(
                    !owner.isClosed() && owner.destroyed == 0 && owner.finished == 0,
                    "close refusal preserves the native handle and cleanup hooks");
        }
    }

    private static void await(CountDownLatch latch) {
        try {
            require(latch.await(2, TimeUnit.SECONDS), "worker synchronization timed out");
        } catch (InterruptedException error) {
            Thread.currentThread().interrupt();
            throw new AssertionError("worker synchronization interrupted", error);
        }
    }

    private static void runInWorker(Runnable operation) {
        var failure = new AtomicReference<Throwable>();
        var worker = Thread.ofPlatform().daemon().start(() -> {
            try {
                operation.run();
            } catch (Throwable error) {
                failure.set(error);
            }
        });
        join(worker, failure);
    }

    private static void join(Thread worker, AtomicReference<Throwable> failure) {
        try {
            worker.join(2000);
        } catch (InterruptedException error) {
            Thread.currentThread().interrupt();
            throw new AssertionError("worker join interrupted", error);
        }
        require(!worker.isAlive(), "owner lifecycle blocked its worker");
        if (failure.get() != null) throw new AssertionError("worker lifecycle failed", failure.get());
    }

    private static void expectClosedBorrow(Resource owner) {
        try {
            owner.borrow(null, unused -> {
                throw new AssertionError("closed handle was acquired");
            });
            throw new AssertionError("closed owner accepted a borrow");
        } catch (IllegalStateException expected) {
            require(owner.isClosed(), "borrow refused because closure is published");
        }
    }

    private static void require(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }
}

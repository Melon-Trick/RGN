package fr.vriege.beyondthestar.platform.minecraft.nativebridge;

import java.util.Objects;
import java.util.concurrent.ArrayBlockingQueue;
import java.util.concurrent.Future;
import java.util.concurrent.ThreadPoolExecutor;
import java.util.concurrent.TimeUnit;

final class LatestTaskExecutor implements AutoCloseable {
    private final ThreadPoolExecutor executor;
    private Future<?> current;

    LatestTaskExecutor(String threadName) {
        executor = new ThreadPoolExecutor(
                1,
                1,
                0L,
                TimeUnit.MILLISECONDS,
                new ArrayBlockingQueue<>(1),
                Thread.ofPlatform().daemon().name(threadName).factory());
    }

    synchronized void replace(Runnable task) {
        cancel();
        current = executor.submit(Objects.requireNonNull(task, "task"));
    }

    synchronized void cancel() {
        if (current != null) {
            current.cancel(true);
            current = null;
        }
        executor.getQueue().clear();
    }

    synchronized int queuedTaskCount() {
        return executor.getQueue().size();
    }

    @Override
    public void close() {
        cancel();
        executor.close();
    }
}

package fr.vriege.beyondthestar.platform.minecraft.navigation.concurrent;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertTrue;

import java.util.concurrent.CopyOnWriteArrayList;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;
import org.junit.jupiter.api.Test;

final class LatestTaskExecutorTest {
    @Test
    void retainsOnlyTheLatestQueuedTask() throws InterruptedException {
        CopyOnWriteArrayList<Integer> executions = new CopyOnWriteArrayList<>();
        CountDownLatch active = new CountDownLatch(1);
        CountDownLatch release = new CountDownLatch(1);
        CountDownLatch latest = new CountDownLatch(1);

        try (LatestTaskExecutor worker = new LatestTaskExecutor("latest-task-test")) {
            worker.replace(() -> {
                executions.add(0);
                active.countDown();
                awaitIgnoringInterrupts(release);
            });
            assertTrue(active.await(2L, TimeUnit.SECONDS));

            for (int request = 1; request <= 100; ++request) {
                int value = request;
                worker.replace(() -> {
                    executions.add(value);
                    if (value == 100) {
                        latest.countDown();
                    }
                });
            }

            assertEquals(1, worker.queuedTaskCount());
            release.countDown();
            assertTrue(latest.await(2L, TimeUnit.SECONDS));
        }

        assertEquals(java.util.List.of(0, 100), executions);
    }

    private static void awaitIgnoringInterrupts(CountDownLatch latch) {
        boolean waiting = true;
        while (waiting) {
            try {
                latch.await();
                waiting = false;
            } catch (InterruptedException ignored) {
                Thread.interrupted();
            }
        }
    }
}

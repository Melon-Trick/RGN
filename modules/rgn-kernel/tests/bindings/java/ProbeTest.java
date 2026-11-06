// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.probe;

import java.lang.foreign.Arena;
import java.lang.management.ManagementFactory;
import java.util.Locale;
import java.util.concurrent.atomic.AtomicReference;
import com.sun.management.ThreadMXBean;
import rgn.probe.generated.RgnProbeInput;
import rgn.probe.generated.RgnProbeOutput;

final class ProbeTest {
    private static final ProbeBuffers.Result READY = new ProbeBuffers.Result(2, 11, 0, 0, 1);
    private static final int BATCH = 32;
    private static final int RECORDS = 128_000;
    private static final int WARMUP = 64_000;

    private ProbeTest() {}

    public static void main(String[] args) throws InterruptedException {
        System.load(args[0]);
        if (args.length == 2 && args[1].equals("measure")) {
            measure();
            return;
        }
        layout();
        for (ProbeTransport transport : ProbeTransport.values()) {
            parities(transport);
            callback(transport);
            lifetime(transport);
            System.out.println("PASS " + transport + " parity, callbacks, lifetime");
        }
    }

    private static void layout() {
        check(RgnProbeInput.sizeof() == ProbeBuffers.INPUT_BYTES
            && RgnProbeOutput.sizeof() == ProbeBuffers.OUTPUT_BYTES
            && RgnProbeInput.layout().byteAlignment() == ProbeBuffers.ALIGNMENT
            && RgnProbeOutput.layout().byteAlignment() == ProbeBuffers.ALIGNMENT
            && RgnProbeInput.distance$offset() == 0 && RgnProbeInput.duration$offset() == 8
            && RgnProbeInput.maximumSpeed$offset() == 16
            && RgnProbeInput.maximumAcceleration$offset() == 24
            && RgnProbeInput.workLimit$offset() == 32 && RgnProbeInput.body$offset() == 40
            && RgnProbeOutput.cost$offset() == 0 && RgnProbeOutput.work$offset() == 8
            && RgnProbeOutput.scratchPeak$offset() == 16 && RgnProbeOutput.status$offset() == 24
            && RgnProbeOutput.validationCalls$offset() == 28, "C layouts");
        System.out.println("PASS layout: input=48/8 output=32/8, all offsets");
    }

    private static void parities(ProbeTransport transport) {
        try (Arena arena = Arena.ofConfined()) {
            var buffers = ProbeBuffers.allocate(arena, 3);
            buffers.request(0, 4, 1000);
            buffers.request(1, 0, 1000);
            buffers.request(2, 4, 0);
            var validator = new ProbeTransport.Validator(ProbeTest::covers);
            var operation = transport.bind(validator, arena);
            check(operation.invoke(buffers, 3) == 0 && READY.equals(buffers.result(0)), "C parity");
            check(buffers.result(1).status() == 1 && buffers.result(1).calls() == 0, "speed");
            check(buffers.result(2).status() == 2 && buffers.result(2).calls() == 0, "work quota");
            check(validator.failure() == null, "callback input");
            check(operation.invoke(buffers, 4) == -1 && READY.equals(buffers.result(0)),
                "oversized call must leave output unchanged");
        }
    }

    private static void callback(ProbeTransport transport) {
        try (Arena arena = Arena.ofConfined()) {
            var buffers = ProbeBuffers.allocate(arena, 2);
            buffers.request(0, 4, 1000);
            buffers.request(1, 4, 1000);
            var nested = transport.bind(null, arena);
            var marker = new IllegalArgumentException("host refused to answer");
            var validator = new ProbeTransport.Validator((body, minimum, maximum) -> {
                covers(body, minimum, maximum);
                check(nested.invoke(buffers, 1) == -1, "callback reentry");
                throw marker;
            });
            check(transport.bind(validator, arena).invoke(buffers, 2) == 0, "failed callback call");
            check(validator.failure() == marker && buffers.result(0).status() == 3
                && buffers.result(1).status() == 3, "callback exception kept in Java");
            var collision = new ProbeTransport.Validator((body, minimum, maximum) -> 0);
            check(transport.bind(collision, arena).invoke(buffers, 1) == 0
                && buffers.result(0).status() == 1 && buffers.result(0).calls() == 1, "collision");
            check(nested.invoke(buffers, 1) == 0 && buffers.result(0).status() == 0, "guard reset");
        }
    }

    private static void lifetime(ProbeTransport transport) throws InterruptedException {
        ProbeBuffers buffers;
        ProbeTransport.Operation operation;
        try (Arena arena = Arena.ofConfined()) {
            buffers = ProbeBuffers.allocate(arena, 1);
            operation = transport.bind(null, arena);
            var result = new AtomicReference<Throwable>();
            var thread = new Thread(() -> {
                try {
                    operation.invoke(buffers, 1);
                } catch (RuntimeException error) {
                    result.set(error);
                }
            });
            thread.start();
            thread.join();
            check(result.get() instanceof WrongThreadException, "foreign thread");
        }
        try {
            operation.invoke(buffers, 1);
            throw new AssertionError("closed buffer accepted");
        } catch (IllegalStateException expected) {
            // No pointer crosses the boundary once the caller has closed its buffer.
        }
    }

    private static int covers(long body, double minimum, double maximum) {
        check(body == ProbeBuffers.BODY && minimum <= 0 && maximum >= 1, "body/trajectory");
        return 1;
    }

    private static void measure() {
        var allocations = (ThreadMXBean) ManagementFactory.getThreadMXBean();
        check(allocations.isThreadAllocatedMemorySupported(), "HotSpot allocation metric");
        allocations.setThreadAllocatedMemoryEnabled(true);
        for (boolean useCallback : new boolean[]{false, true}) {
            for (int batch : new int[]{1, BATCH}) {
                var transports = ProbeTransport.values();
                for (int round = 0; round < transports.length; ++round) {
                    for (int index = 0; index < transports.length; ++index) {
                        sample(transports[(index + round) % transports.length], useCallback,
                            batch, allocations);
                    }
                }
            }
        }
    }

    private static void sample(ProbeTransport transport, boolean useCallback, int batch,
                               ThreadMXBean allocations) {
        try (Arena arena = Arena.ofConfined()) {
            var buffers = ProbeBuffers.allocate(arena, batch);
            for (int index = 0; index < batch; ++index) {
                buffers.request(index, 4, 1000);
            }
            var validator = useCallback ? new ProbeTransport.Validator(ProbeTest::covers) : null;
            var operation = transport.bind(validator, arena);
            run(operation, buffers, batch, WARMUP / batch);
            long bytesBefore = allocations.getCurrentThreadAllocatedBytes();
            long start = System.nanoTime();
            run(operation, buffers, batch, RECORDS / batch);
            long duration = System.nanoTime() - start;
            long bytes = allocations.getCurrentThreadAllocatedBytes() - bytesBefore;
            var result = buffers.result(batch - 1);
            check(result.status() == 0 && result.work() == READY.work()
                && result.calls() == (useCallback ? 1 : 0), "measured preparation");
            System.out.printf(Locale.ROOT, "%s callback=%s batch=%d ns/record=%.2f "
                    + "heap_B/record=%.4f scratch_B=%d%n",
                transport, useCallback, batch, (double) duration / RECORDS,
                (double) bytes / RECORDS, result.scratch());
        }
    }

    private static void run(ProbeTransport.Operation operation, ProbeBuffers buffers, int batch,
                            int repetitions) {
        int status = 0;
        for (int index = 0; index < repetitions; ++index) {
            status |= operation.invoke(buffers, batch);
        }
        check(status == 0, "benchmark calls");
    }

    private static void check(boolean condition, String message) {
        if (!condition) {
            throw new AssertionError(message);
        }
    }
}

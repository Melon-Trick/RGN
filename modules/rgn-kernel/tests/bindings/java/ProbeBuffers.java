// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.probe;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.nio.ByteBuffer;

import static java.lang.foreign.ValueLayout.JAVA_DOUBLE;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

record ProbeBuffers(MemorySegment inputs, MemorySegment outputs,
                    ByteBuffer jniInputs, ByteBuffer jniOutputs) {
    static final long INPUT_BYTES = 48;
    static final long OUTPUT_BYTES = 32;
    static final long ALIGNMENT = 8;
    static final long BODY = 0xfedcba9876543210L;

    record Result(double cost, long work, long scratch, int status, int calls) {}

    static ProbeBuffers allocate(Arena arena, int capacity) {
        var inputs = arena.allocate(INPUT_BYTES * capacity, ALIGNMENT);
        var outputs = arena.allocate(OUTPUT_BYTES * capacity, ALIGNMENT);
        return new ProbeBuffers(inputs, outputs, inputs.asByteBuffer(), outputs.asByteBuffer());
    }

    void request(int index, double maximumSpeed, long work) {
        long offset = INPUT_BYTES * index;
        inputs.set(JAVA_DOUBLE, offset, 1);
        inputs.set(JAVA_DOUBLE, offset + 8, 2);
        inputs.set(JAVA_DOUBLE, offset + 16, maximumSpeed);
        inputs.set(JAVA_DOUBLE, offset + 24, 8);
        inputs.set(JAVA_LONG, offset + 32, work);
        inputs.set(JAVA_LONG, offset + 40, BODY);
    }

    Result result(int index) {
        long offset = OUTPUT_BYTES * index;
        return new Result(outputs.get(JAVA_DOUBLE, offset), outputs.get(JAVA_LONG, offset + 8),
            outputs.get(JAVA_LONG, offset + 16), outputs.get(JAVA_INT, offset + 24),
            outputs.get(JAVA_INT, offset + 28));
    }
}

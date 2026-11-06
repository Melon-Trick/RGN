// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.probe;

import java.nio.ByteBuffer;
import java.nio.ByteOrder;

final class Jni21Test {
    private Jni21Test() {}

    public static void main(String[] args) {
        System.load(args[0]);
        var body = 0xfedcba9876543210L;
        var input = ByteBuffer.allocateDirect(48).order(ByteOrder.nativeOrder());
        input.putDouble(1).putDouble(2).putDouble(4).putDouble(8).putLong(1000).putLong(body);
        var output = ByteBuffer.allocateDirect(32).order(ByteOrder.nativeOrder());
        var status = JniProbe.prepare(input, output, 1,
            (id, minimum, maximum) -> id == body && minimum <= 0 && maximum >= 1 ? 1 : -1);
        if (status != 0 || output.getDouble(0) != 2 || output.getLong(8) != 11
            || output.getInt(24) != 0 || output.getInt(28) != 1) {
            throw new AssertionError("JNI Java 21 parity");
        }
        var misaligned = ByteBuffer.allocateDirect(49).position(1).slice();
        if (JniProbe.prepare(ByteBuffer.allocate(48), output, 1, null) != -1
            || JniProbe.prepare(misaligned, output, 1, null) != -1
            || JniProbe.prepare(input, output, 2, null) != -1) {
            throw new AssertionError("JNI buffer boundary");
        }
        var marker = new IllegalStateException("raw JNI callback");
        try {
            JniProbe.prepare(input, output, 1, (id, minimum, maximum) -> {
                throw marker;
            });
            throw new AssertionError("JNI swallowed the pending exception");
        } catch (IllegalStateException exception) {
            if (exception != marker) {
                throw exception;
            }
        }
        System.out.println("PASS JNI Java 21 parity, buffers and pending exception");
    }
}

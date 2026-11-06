// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.probe;

import java.nio.ByteBuffer;

final class JniProbe {
    @FunctionalInterface
    interface Callback {
        int invoke(long body, double minimum, double maximum);
    }

    private JniProbe() {}

    static native int prepare(ByteBuffer input, ByteBuffer output, int count, Callback callback);
}

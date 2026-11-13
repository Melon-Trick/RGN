// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.generated.probe;

import java.math.BigInteger;
import java.util.Objects;

/** One representation policy, no budget calculation or native ownership in Java. */
final class Unsigned64 {
    private Unsigned64() {}
    static long bits(BigInteger value) {
        Objects.requireNonNull(value);
        if (value.signum() < 0 || value.bitLength() > Long.SIZE)
            throw new IllegalArgumentException("Value is outside uint64");
        return value.longValue();
    }
    static BigInteger value(long bits) {
        return bits >= 0 ? BigInteger.valueOf(bits)
                         : BigInteger.valueOf(bits & Long.MAX_VALUE).setBit(Long.SIZE - 1);
    }
}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.support;

import java.nio.ByteBuffer;
import java.nio.CharBuffer;
import java.nio.charset.CharacterCodingException;
import java.nio.charset.StandardCharsets;

/** Exact standard UTF-8, without normalization or JNI's modified UTF-8 representation. */
public final class Utf8 {
    private Utf8() {}
    /** O(U) UTF-16 inspection, O(1) state, no payload allocation. -1 means malformed UTF-16. */
    public static long length(String value) {
        long bytes = 0;
        for (int index = 0; index < value.length();) {
            int scalar = value.codePointAt(index);
            int width = Character.charCount(scalar);
            if (width == 1 && Character.isSurrogate(value.charAt(index)))
                return -1;
            bytes += scalar < 0x80 ? 1 : scalar < 0x800 ? 2 : width + 2;
            index += width;
        }
        return bytes;
    }
    /** Synchronous JNI-only buffer borrow. No callback, field or returned view can retain it. */
    private static void write(String value, ByteBuffer destination)
        throws CharacterCodingException {
        var encoder = StandardCharsets.UTF_8.newEncoder();
        var status = encoder.encode(CharBuffer.wrap(value), destination, true);
        if (status.isError())
            status.throwException();
        if (!status.isUnderflow())
            throw new IllegalStateException("Native UTF-8 buffer is too small");
        status = encoder.flush(destination);
        if (status.isError())
            status.throwException();
        if (!status.isUnderflow() || destination.hasRemaining())
            throw new IllegalStateException("Native UTF-8 size differs from admission");
    }
    private static String read(ByteBuffer source) throws CharacterCodingException {
        return StandardCharsets.UTF_8.newDecoder().decode(source.asReadOnlyBuffer()).toString();
    }
}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import rgn.minecraft.probe.PlayerWindow.Sample;
import rgn.minecraft.transport.PlayerWire.Mode;
import rgn.minecraft.transport.PlayerWire.Revoke;

/** Confirms rest from consecutive Paper ticks after the authority is revoked. */
final class PlayerStop {
    private final Sample start;
    private final Revoke expected;
    private final long deadline;
    private final int requiredTicks;
    private final double tolerance;
    private final Mode mode;
    private Sample previous;
    private int quietTicks;
    private boolean released;

    PlayerStop(Sample start, Revoke expected, int timeoutTicks, int requiredTicks, double tolerance) {
        this(start, expected, timeoutTicks, requiredTicks, tolerance, Mode.GROUND);
    }

    PlayerStop(Sample start, Revoke expected, int timeoutTicks, int requiredTicks, double tolerance, Mode mode) {
        this.start = start;
        this.expected = expected;
        this.deadline = Math.addExact(start.tick(), timeoutTicks);
        this.requiredTicks = requiredTicks;
        this.tolerance = tolerance;
        this.mode = mode;
        previous = start;
    }

    void confirmRelease(Revoke confirmation) {
        if (!expected.equals(confirmation) || released) {
            throw new IllegalStateException("Unexpected player authority release");
        }
        released = true;
    }

    // O(1) per observation and O(1) retained state. The caller checks live support
    // and obtains the position and current inputs independently on the Paper thread.
    boolean observe(Sample sample, boolean neutral) {
        if (sample.tick() <= previous.tick() || sample.tick() > deadline) {
            throw new IllegalStateException("Stop observation is stale or timed out");
        }
        var before = previous.position();
        var after = sample.position();
        var displacement = TickJourney.subtract(after, before);
        boolean quiet = mode == Mode.FLIGHT ? TickJourney.length(displacement) <= tolerance
            : after.y() == start.position().y() && TickJourney.horizontal(displacement) <= tolerance;
        if (released && neutral && sample.tick() - previous.tick() == 1 && quiet) {
            ++quietTicks;
        } else {
            quietTicks = 0;
        }
        previous = sample;
        return quietTicks >= requiredTicks;
    }

    Sample start() { return start; }
    int quietTicks() { return quietTicks; }
    boolean released() { return released; }
}

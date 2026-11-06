// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import rgn.GroundRequest.Vec3;
import rgn.minecraft.transport.PlayerWire.Applied;
import rgn.minecraft.transport.PlayerWire.Order;

/**
 * One bounded order on the Paper thread. Retains the latest application and
 * two physical samples in O(1) space and time per update.
 */
final class PlayerWindow {
    record Sample(long tick, Vec3 position) {
        Sample {
            if (tick < 0 || !Double.isFinite(position.x()) || !Double.isFinite(position.y())
                || !Double.isFinite(position.z())) {
                throw new IllegalArgumentException("Invalid Paper sample");
            }
        }
    }

    private final Order order;
    private final int expectedActions;
    private final long deadline;
    private final Sample start;
    private Applied latest;
    private long applicationServerTick;
    private Sample previous;
    private Sample observed;
    private int observedStep;
    private int observations;

    PlayerWindow(Order order, int expectedActions, Sample start, int maximumTicks) {
        this.order = order;
        this.expectedActions = expectedActions;
        this.start = start;
        deadline = Math.addExact(start.tick(), maximumTicks);
    }

    void accept(Applied applied, int paperActions, long serverTick) {
        int nextStep = latest == null ? 1 : latest.step() + 1;
        if (serverTick <= start.tick() || serverTick < applicationServerTick || serverTick > deadline
            || !order.owner().equals(applied.owner()) || order.sequence() != applied.sequence()
            || applied.step() != nextStep || nextStep > order.steps()
            || (latest != null && applied.tick() - 1 != latest.tick())
            || applied.actions() != expectedActions || paperActions != expectedActions) {
            throw new IllegalStateException("Input application does not match the active order");
        }
        latest = applied;
        applicationServerTick = serverTick;
    }

    void observe(Sample sample) {
        if (latest == null || latest.step() == observedStep) {
            return;
        }
        if (sample.tick() < applicationServerTick
            || sample.tick() <= (observed == null ? start.tick() : observed.tick())
            || sample.tick() > deadline) {
            throw new IllegalStateException("Invalid order observation tick");
        }
        previous = observed;
        observed = sample;
        observedStep = latest.step();
        ++observations;
    }

    boolean expired(long tick) {
        return tick > deadline;
    }

    boolean complete() {
        return observedStep == order.steps();
    }

    boolean allApplied() {
        return latest != null && latest.step() == order.steps();
    }

    Sample start() { return start; }
    Sample previous() { return previous; }
    Sample observed() { return observed; }
    int observations() { return observations; }
}

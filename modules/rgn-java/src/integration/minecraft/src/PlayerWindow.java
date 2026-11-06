// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import static rgn.minecraft.transport.PlayerWire.JUMP;

import java.util.OptionalDouble;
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

    record Reading(Sample sample, Vec3 velocity, boolean clientGroundFlag, OptionalDouble slipperiness) {
        Reading {
            if (!Double.isFinite(velocity.x()) || !Double.isFinite(velocity.y())
                || !Double.isFinite(velocity.z())) {
                throw new IllegalArgumentException("Invalid Paper velocity");
            }
        }
    }

    record Kinematics(int pairs, int samePaperTick, int movingWithinTick, int groundDisagreements,
                      double peakPaperError, double peakClientError, double peakTickEndShift,
                      int estimates, int ambiguousEstimates, int outsideEstimateBound,
                      double peakEstimateError, double peakEstimateBound) {}

    private final Order order;
    private final int expectedActions;
    private final long deadline;
    private final Sample start;
    private final PlayerGroundMotion groundMotion;
    private Applied latest;
    private Reading applicationReading;
    private Sample previous;
    private Sample observed;
    private int observedStep;
    private int observations;
    private int samePaperTick;
    private int movingWithinTick;
    private int groundDisagreements;
    private double peakPaperError;
    private double peakClientError;
    private double peakTickEndShift;
    private int estimates;
    private int ambiguousEstimates;
    private int outsideEstimateBound;
    private double peakEstimateError;
    private double peakEstimateBound;

    PlayerWindow(Order order, int expectedActions, Sample start, int maximumTicks, PlayerGroundMotion groundMotion) {
        this.order = order;
        this.expectedActions = expectedActions;
        this.start = start;
        this.groundMotion = groundMotion;
        deadline = Math.addExact(start.tick(), maximumTicks);
    }

    void accept(Applied applied, int paperActions, Reading reading) {
        long serverTick = reading.sample().tick();
        int nextStep = latest == null ? 1 : latest.step() + 1;
        int expected = (order.drivesAt(nextStep) ? expectedActions : 0) | (order.jumpsAt(nextStep) ? JUMP : 0);
        if (serverTick <= start.tick() || serverTick > deadline
            || !order.owner().equals(applied.owner()) || order.sequence() != applied.sequence()
            || applied.step() != nextStep || nextStep > order.steps()
            || (latest != null && (applied.tick() - 1 != latest.tick()
                || serverTick < applicationReading.sample().tick()))
            || applied.actions() != expected || paperActions != expected
            || (order.jumpStep() == 0 && applied.displacement().y() != 0)) {
            throw new IllegalStateException("Input application does not match the active order");
        }
        if (latest != null && order.jumpStep() == 0) {
            compareApplication(applied, reading);
        }
        if (!reading.clientGroundFlag()) {
            ++groundDisagreements;
        }
        latest = applied;
        applicationReading = reading;
    }

    // Constant work and storage per application. A displacement spans one client
    // tick; the Paper tick is a separate label and can repeat across applications.
    private void compareApplication(Applied applied, Reading reading) {
        var before = applicationReading.sample().position();
        var after = reading.sample().position();
        double dx = after.x() - before.x();
        double dz = after.z() - before.z();
        if (applicationReading.sample().tick() == reading.sample().tick()) {
            ++samePaperTick;
            if (dx != 0 || dz != 0) {
                ++movingWithinTick;
            }
        }
        peakPaperError = Math.max(peakPaperError, error(dx, dz, reading.velocity()));
        peakClientError = Math.max(peakClientError, error(dx, dz, applied.velocity()));
        var estimate = groundMotion.estimate(applicationReading, reading);
        if (estimate.isPresent()) {
            if (!groundMotion.corroborated(applicationReading, reading, applied.displacement())) {
                ++ambiguousEstimates;
                return;
            }
            var state = estimate.orElseThrow();
            ++estimates;
            double residual = error(state.velocity().x(), state.velocity().z(), applied.velocity());
            if (residual > state.maximumError()) {
                ++outsideEstimateBound;
            }
            peakEstimateError = Math.max(peakEstimateError, residual);
            peakEstimateBound = Math.max(peakEstimateBound, state.maximumError());
        }
    }

    private static double error(double dx, double dz, Vec3 velocity) {
        return Math.hypot(dx - velocity.x(), dz - velocity.z());
    }

    void observe(Sample sample) {
        if (latest == null || latest.step() == observedStep) {
            return;
        }
        if (sample.tick() < applicationReading.sample().tick()
            || sample.tick() <= (observed == null ? start.tick() : observed.tick())
            || sample.tick() > deadline) {
            throw new IllegalStateException("Invalid order observation tick");
        }
        previous = observed;
        observed = sample;
        var atApplication = applicationReading.sample().position();
        peakTickEndShift = Math.max(peakTickEndShift,
            Math.hypot(sample.position().x() - atApplication.x(), sample.position().z() - atApplication.z()));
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
    Reading latestReading() { return applicationReading; }
    int observations() { return observations; }

    Kinematics kinematics() {
        return new Kinematics(latest == null ? 0 : latest.step() - 1, samePaperTick, movingWithinTick,
            groundDisagreements, peakPaperError, peakClientError, peakTickEndShift,
            estimates, ambiguousEstimates, outsideEstimateBound, peakEstimateError, peakEstimateBound);
    }
}

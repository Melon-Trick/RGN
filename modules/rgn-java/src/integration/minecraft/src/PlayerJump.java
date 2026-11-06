// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import rgn.GroundRequest.Revision;
import rgn.GroundRequest.Vec3;
import rgn.minecraft.probe.PlayerJumpPrediction.Trace;
import rgn.minecraft.probe.PlayerWindow.Sample;
import rgn.minecraft.transport.PlayerWire;
import rgn.minecraft.transport.PlayerWire.Applied;
import rgn.minecraft.transport.PlayerWire.Order;

/** Observation of one fixture passage from vanilla client tick markers on Paper. */
final class PlayerJump {
    record Settings(float yaw, float pitch, int jumpStep, int steps, int lookTicks, double angleTolerance,
                    double minimumRise, double minimumTravel) {
        static Settings load(double minimumTravel) {
            return new Settings(Float.parseFloat(System.getProperty("rgn.minecraft.player.look-yaw")),
                Float.parseFloat(System.getProperty("rgn.minecraft.player.look-pitch")),
                Integer.getInteger("rgn.minecraft.player.jump-step", 0),
                Integer.getInteger("rgn.minecraft.player.jump-steps", 0),
                Integer.getInteger("rgn.minecraft.player.look-ticks", 0),
                Double.parseDouble(System.getProperty("rgn.minecraft.player.look-tolerance")),
                Double.parseDouble(System.getProperty("rgn.minecraft.player.minimum-rise")), minimumTravel);
        }

        Settings withLook(float yaw, float pitch) {
            return new Settings(yaw, pitch, jumpStep, steps, lookTicks, angleTolerance, minimumRise, minimumTravel);
        }

        Settings {
            require(Float.isFinite(yaw) && Float.isFinite(pitch) && Math.abs(pitch) <= 90
                && lookTicks > 0 && jumpStep > lookTicks && jumpStep < steps
                && steps <= PlayerWire.MAXIMUM_STEPS && Double.isFinite(angleTolerance)
                && angleTolerance > 0 && angleTolerance < 90
                && Double.isFinite(minimumRise) && minimumRise > 0
                && Double.isFinite(minimumTravel) && minimumTravel > 0, "Invalid jump fixture settings");
        }
    }

    private final Sample start;
    private final Settings settings;
    private final double landingHeight;
    private int lookTicks;
    private int airTicks;
    private double rise;
    private double landingTravel;
    private boolean landed;
    private int comparedTicks;
    private int observedStep;
    private int deferredTicks;
    private double positionError;
    private double velocityError;

    PlayerJump(Sample start, Settings settings) {
        this(start, settings, start.position().y());
    }

    PlayerJump(Sample start, Settings settings, double landingHeight) {
        this.start = start;
        this.settings = settings;
        this.landingHeight = landingHeight;
    }

    Order order(Revision owner, long sequence) {
        return new Order(owner, sequence, settings.steps(), new Vec3(1, 0, 0),
            settings.yaw(), settings.pitch(), settings.jumpStep());
    }

    Order order(Revision owner, long sequence, int totalSteps) {
        return new Order(owner, sequence, totalSteps, new Vec3(1, 0, 0),
            settings.yaw(), settings.pitch(), settings.jumpStep(), settings.steps(), true);
    }

    // The position and contact come from Paper. Client velocities and
    // displacements only corroborate the selected simulation tick.
    void compare(Trace trace, Applied application, Sample sample, long support, double tolerance) {
        require(application.step() == comparedTicks + 1 && application.step() <= trace.steps().size(),
            "Jump forecast comparison is missing an ordered tick");
        var current = trace.steps().get(comparedTicks).terminal();
        var previous = comparedTicks == 0 ? trace.initial() : trace.steps().get(comparedTicks - 1).terminal();
        int observed = matchingPose(trace, sample, support, application.step(), tolerance);
        double velocity = distance(application.velocity(), current.velocity());
        var displacement = new Vec3(current.position().x() - previous.position().x(),
            current.position().y() - previous.position().y(), current.position().z() - previous.position().z());
        double displacementError = distance(application.displacement(), displacement);
        require(observed >= 0 && velocity <= tolerance && displacementError <= tolerance,
            "Jump prediction differed at tick " + application.step()
                + " position=" + distance(sample.position(), current.position())
                + " velocity=" + velocity + " displacement=" + displacementError + " support=" + support
                + " observed=" + sample.position() + " predicted=" + current);
        recordPose(trace, sample, observed);
        if (observed != application.step()) {
            ++deferredTicks;
        }
        velocityError = Math.max(velocityError, velocity);
        ++comparedTicks;
    }

    boolean observeRest(Trace trace, Sample sample, long support, double tolerance) {
        require(comparedTicks == trace.steps().size() && comparedTicks > settings.steps(),
            "Cannot confirm the terminal pose before the full batch was applied");
        int observed = matchingPose(trace, sample, support, comparedTicks, tolerance);
        require(observed >= 0, "Paper left the certified braking trace before confirming rest");
        recordPose(trace, sample, observed);
        return observed == comparedTicks;
    }

    // The neutral tail may be reported late by Paper. Match only monotonically
    // advancing, already applied poses. Normally O(1), otherwise O(K) for K
    // unconfirmed neutral ticks, with O(1) auxiliary state.
    private int matchingPose(Trace trace, Sample sample, long support, int latest, double tolerance) {
        var current = trace.steps().get(latest - 1).terminal();
        if (support == current.support().orElse(0) && distance(sample.position(), current.position()) <= tolerance) {
            return latest;
        }
        if (support != 0 && support == current.support().orElse(0) && latest > settings.steps()) {
            for (int step = Math.max(observedStep, settings.steps()); step < latest; ++step) {
                var earlier = trace.steps().get(step - 1).terminal();
                if (earlier.support().equals(current.support())
                    && distance(sample.position(), earlier.position()) <= tolerance) {
                    return step;
                }
            }
        }
        return -1;
    }

    private void recordPose(Trace trace, Sample sample, int observed) {
        observedStep = observed;
        positionError = Math.max(positionError, distance(sample.position(), trace.steps().get(observed - 1).terminal().position()));
    }

    // Constant state and work per vanilla tick marker. The host supplies pose,
    // view and support, independent of the application acknowledgement.
    void observe(Sample sample, boolean supported, float yaw, float pitch) {
        boolean looking = Math.abs(Math.IEEEremainder(yaw - settings.yaw(), 360)) <= settings.angleTolerance()
            && Math.abs(pitch - settings.pitch()) <= settings.angleTolerance();
        if (landed) {
            require(supported, "Unexpected second takeoff after the one-shot jump");
            return;
        }
        if (!supported) {
            require(lookTicks >= settings.lookTicks() && looking, "Takeoff without observed anticipatory look");
            ++airTicks;
            rise = Math.max(rise, sample.position().y() - start.position().y());
        } else if (airTicks != 0) {
            landingTravel = sample.position().x() - start.position().x();
            require(sample.position().y() == landingHeight && rise >= settings.minimumRise()
                && landingTravel >= settings.minimumTravel(), "The observed jump did not reach the landing bounds");
            landed = true;
        } else {
            lookTicks = looking ? lookTicks + 1 : 0;
        }
    }

    boolean landed() { return landed; }
    int lookTicks() { return lookTicks; }
    int airTicks() { return airTicks; }
    double rise() { return rise; }
    double landingTravel() { return landingTravel; }
    int comparedTicks() { return comparedTicks; }
    int deferredTicks() { return deferredTicks; }
    double positionError() { return positionError; }
    double velocityError() { return velocityError; }

    private static double distance(Vec3 a, Vec3 b) {
        return Math.hypot(Math.hypot(a.x() - b.x(), a.y() - b.y()), a.z() - b.z());
    }

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new IllegalStateException(message);
        }
    }
}

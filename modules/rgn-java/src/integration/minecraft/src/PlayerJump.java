// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import rgn.GroundRequest.Revision;
import rgn.GroundRequest.Vec3;
import rgn.minecraft.probe.PlayerWindow.Sample;
import rgn.minecraft.transport.PlayerWire;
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
    private int lookTicks;
    private int airTicks;
    private double rise;
    private double landingTravel;
    private boolean landed;

    PlayerJump(Sample start, Settings settings) {
        this.start = start;
        this.settings = settings;
    }

    Order order(Revision owner) {
        return new Order(owner, 1, settings.steps(), new Vec3(1, 0, 0),
            settings.yaw(), settings.pitch(), settings.jumpStep());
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
            require(sample.position().y() == start.position().y() && rise >= settings.minimumRise()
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

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new IllegalStateException(message);
        }
    }
}

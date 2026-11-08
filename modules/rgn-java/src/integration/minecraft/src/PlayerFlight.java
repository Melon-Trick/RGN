// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import org.bukkit.GameMode;
import org.bukkit.entity.Player;
import rgn.GroundRequest.Revision;
import rgn.GroundRequest.Vec3;
import rgn.minecraft.probe.PlayerWindow.Sample;
import rgn.minecraft.transport.PlayerWire;
import rgn.minecraft.transport.PlayerWire.Mode;
import rgn.minecraft.transport.PlayerWire.Order;

import static rgn.minecraft.probe.TickJourney.horizontal;
import static rgn.minecraft.probe.TickJourney.length;
import static rgn.minecraft.probe.TickJourney.subtract;

/** Flight settings and checks for the pinned, open-air connected corpus. */
final class PlayerFlight {
    enum Step {
        ASCEND(new Vec3(0, 1, 0), PlayerWire.JUMP),
        DESCEND(new Vec3(0, -1, 0), PlayerWire.DESCEND),
        COMPOSE(new Vec3(1, 1, 0), PlayerWire.FORWARD | PlayerWire.JUMP),
        NEUTRAL(new Vec3(0, 0, 0), 0),
        REVOKE(new Vec3(0, -1, 0), PlayerWire.DESCEND);

        final Vec3 direction;
        final int actions;

        Step(Vec3 direction, int actions) {
            this.direction = direction;
            this.actions = actions;
        }
    }

    private record Settings(float speed, double altitude, int armingTicks, int neutralSteps, int quietTicks,
                            double maximumStep, double maximumStepChange) {
        static Settings load() {
            var result = new Settings(Float.parseFloat(System.getProperty("rgn.minecraft.player.flight-speed")),
                Double.parseDouble(System.getProperty("rgn.minecraft.player.flight-altitude")),
                Integer.getInteger("rgn.minecraft.player.flight-arming-ticks", 0),
                Integer.getInteger("rgn.minecraft.player.flight-neutral-steps", 0),
                Integer.getInteger("rgn.minecraft.player.flight-quiet-ticks", 0),
                Double.parseDouble(System.getProperty("rgn.minecraft.player.flight-maximum-step")),
                Double.parseDouble(System.getProperty("rgn.minecraft.player.flight-maximum-step-change")));
            require(result.speed > 0 && result.speed <= 1 && Double.isFinite(result.altitude)
                && result.armingTicks > 0 && result.neutralSteps >= 2 && result.neutralSteps <= PlayerWire.MAXIMUM_STEPS
                && result.quietTicks >= 2 && result.quietTicks <= result.neutralSteps
                && Double.isFinite(result.maximumStep) && result.maximumStep > 0
                && Double.isFinite(result.maximumStepChange) && result.maximumStepChange > 0,
                "invalid flight fixture settings");
            return result;
        }
    }

    private static final Step[] STEPS = Step.values();
    private static final float YAW = -90;
    private final Settings settings = Settings.load();
    private final boolean wrongMode;
    private long armedAt = -1;

    PlayerFlight(boolean wrongMode) {
        this.wrongMode = wrongMode;
    }

    boolean arm(Player candidate, long tick) {
        if (armedAt < 0) {
            var spawn = candidate.getLocation();
            spawn.setY(settings.altitude);
            require(candidate.teleport(spawn), "could not prepare the local flight arena");
            configure(candidate);
            candidate.setFlying(true);
            armedAt = tick;
            return false;
        }
        return tick - armedAt >= settings.armingTicks && active(candidate);
    }

    void configure(Player player) {
        player.setGameMode(GameMode.CREATIVE);
        player.setFlySpeed(settings.speed);
    }

    boolean active(Player player) {
        return player.getGameMode() == GameMode.CREATIVE && player.getAllowFlight() && player.isFlying()
            && player.getFlySpeed() == settings.speed && !player.isInsideVehicle() && !player.isGliding()
            && !player.isInWater();
    }

    Step step(int phase) { return STEPS[phase]; }
    boolean wrongMode() { return wrongMode; }
    int quietTicks() { return settings.quietTicks; }
    int neutralSteps() { return settings.neutralSteps; }

    PlayerFlightPrediction prediction(float horizontalRetention) {
        var drive = PlayerGroundMotion.Drive.load();
        return new PlayerFlightPrediction(settings.speed, drive.inputScale(), horizontalRetention, drive.deadZone());
    }

    Order nativeOrder(Revision owner, long sequence, Vec3 direction, int drive, int steps, boolean release) {
        return new Order(owner, sequence, steps, direction, YAW, 0, 0, drive, release, Mode.FLIGHT);
    }

    Order order(Revision owner, int phase, int movementSteps, int revokeSteps) {
        var step = step(phase);
        int steps = step == Step.NEUTRAL ? settings.neutralSteps : step == Step.REVOKE ? revokeSteps : movementSteps;
        return new Order(owner, phase + 1, steps, step.direction, YAW, 0, 0, steps, false, Mode.FLIGHT);
    }

    Order wrongOrder(Revision owner, int steps) {
        return new Order(owner, 1, steps, new Vec3(1, 0, 0), YAW + 90);
    }

    String confirm(Step step, PlayerWindow window, Sample after, double distance, double rest,
                   double uncertainty) {
        var motion = window.flightKinematics();
        double maximumVerticalStep = PlayerFlightPrediction.verticalStepLimit(settings.speed);
        require(motion.paired() >= 2 && (step == Step.NEUTRAL || motion.moving() >= 2)
            && motion.peakVerticalStep() <= maximumVerticalStep + uncertainty
            && motion.peakStep() + uncertainty <= settings.maximumStep
            && motion.peakStepChange() + 2 * uncertainty <= settings.maximumStepChange,
            "flight observations did not establish the declared bounds: " + motion);
        var delta = subtract(after.position(), window.start().position());
        switch (step) {
            case ASCEND -> require(delta.y() >= distance && horizontal(delta) <= rest, "player did not ascend");
            case DESCEND -> require(delta.y() <= -distance && horizontal(delta) <= rest, "player did not descend");
            case COMPOSE -> require(delta.x() >= distance && delta.y() >= distance && Math.abs(delta.z()) <= rest,
                "player did not combine camera-relative advance and ascent");
            case NEUTRAL -> require(length(subtract(after.position(), window.previous().position())) <= uncertainty,
                "player did not settle with neutral inputs");
            case REVOKE -> require(delta.y() <= -distance, "no flight observed before revocation");
        }
        return " dx=" + delta.x() + " dy=" + delta.y() + " dz=" + delta.z() + " " + motion;
    }

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new IllegalStateException(message);
        }
    }
}

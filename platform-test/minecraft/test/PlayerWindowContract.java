// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import java.util.Arrays;
import java.util.OptionalDouble;
import rgn.GroundRequest.Revision;
import rgn.GroundRequest.Vec3;
import rgn.minecraft.probe.PlayerWindow.Reading;
import rgn.minecraft.probe.PlayerWindow.Sample;
import rgn.minecraft.transport.PlayerWire;
import rgn.minecraft.transport.PlayerWire.Applied;
import rgn.minecraft.transport.PlayerWire.Mode;
import rgn.minecraft.transport.PlayerWire.Order;
import rgn.minecraft.transport.PlayerWire.Revoke;

public final class PlayerWindowContract {
    private static final Revision OWNER = new Revision(1, 2);
    private static final Vec3 ZERO = new Vec3(0, 0, 0);
    private static final Order ORDER = new Order(OWNER, 3, 3, new Vec3(1, 0, 0), -90);
    private static final int ACTIONS = PlayerWire.FORWARD;
    private static final PlayerGroundMotion MOTION = new PlayerGroundMotion(0.91F, 0.0002, 1, 1e-9);
    private static final OptionalDouble GRASS = OptionalDouble.of(0.6F);

    private PlayerWindowContract() {}

    public static void main(String[] args) {
        codec();
        heldInput();
        identity();
        unresolved();
        revoked();
        groundMotion();
        jumpInput();
        jumpObservation();
        jumpPrediction();
        jumpBrakingObservation();
        flight();
        modeBoundary();
    }

    private static void modeBoundary() {
        var lift = new Order(OWNER, 1, 5, ZERO, -90, 0, 1, 1, false, Mode.GROUND, 4);
        require(PlayerWire.order(PlayerWire.encode(lift)).equals(lift)
            && lift.jumpsAt(1) && !lift.jumpsAt(2) && !lift.jumpsAt(3) && lift.jumpsAt(4),
            "mode change retains two distinct jump presses");
        refuses(() -> new Order(OWNER, 1, 2, ZERO, -90, 0, 1, 1, false, Mode.GROUND, 2));
        refuses(() -> new Order(OWNER, 1, 5, ZERO, -90, 0, 1, 1, false, Mode.GROUND, 6));
        var rising = new PlayerWindow(lift, 0, new Sample(10, ZERO), 10, MOTION);
        var early = new Applied(OWNER, 1, 1, 41, PlayerWire.JUMP, ZERO, ZERO, Mode.GROUND, Mode.FLIGHT);
        refuses(() -> rising.accept(early, PlayerWire.JUMP, airborne(11, 1)));
        rising.accept(new Applied(OWNER, 1, 1, 41, PlayerWire.JUMP, ZERO, ZERO), PlayerWire.JUMP, airborne(11, 1));
        for (int step = 2; step < 4; ++step) {
            rising.accept(new Applied(OWNER, 1, step, 40 + step, 0, ZERO, ZERO), 0, airborne(10 + step, 1));
        }
        var terminal = new Applied(OWNER, 1, 4, 44, PlayerWire.JUMP, ZERO, ZERO, Mode.GROUND, Mode.FLIGHT);
        require(PlayerWire.applied(PlayerWire.encode(terminal)).equals(terminal), "reported end mode round trip");
        refuses(() -> rising.accept(new Applied(OWNER, 1, 4, 44, PlayerWire.JUMP, ZERO, ZERO),
            PlayerWire.JUMP, airborne(14, 1)));
        rising.accept(terminal, PlayerWire.JUMP, airborne(14, 1));
        refuses(() -> rising.accept(new Applied(OWNER, 1, 5, 45, 0, ZERO, ZERO), 0, airborne(15, 1)));
        rising.accept(new Applied(OWNER, 1, 5, 45, 0, ZERO, ZERO, Mode.FLIGHT), 0, airborne(15, 1));
        rising.observe(new Sample(15, new Vec3(0, 1, 0)));
        require(rising.complete(), "Paper confirms the ordered takeoff");

        var down = new Vec3(0, -1, 0);
        var land = new Order(OWNER, 2, 2, down, -90, 0, 0, 1, true, Mode.FLIGHT, 1);
        var falling = new PlayerWindow(land, PlayerWire.DESCEND, new Sample(15, new Vec3(0, 1, 0)), 10, MOTION);
        refuses(() -> new Applied(OWNER, 2, 1, 46, 0, ZERO, down, Mode.FLIGHT, Mode.GROUND));
        var touch = new Applied(OWNER, 2, 1, 46, PlayerWire.DESCEND, ZERO, down, Mode.FLIGHT, Mode.GROUND);
        falling.accept(touch, PlayerWire.DESCEND, reading(16));
        falling.accept(new Applied(OWNER, 2, 2, 47, 0, ZERO, ZERO), 0, reading(17));
        falling.observe(new Sample(17, ZERO));
        require(falling.complete() && PlayerWire.applied(PlayerWire.encode(touch)).equals(touch),
            "the landing tick retains its flight input and reports the Ground result");
        var air = new PlayerFlightPrediction(.1F, .98F, .91F, .003);
        var ground = new PlayerJumpPrediction(.098, .0196, .546F, .91F, .98F, .08, .42F, .003);
        var program = PlayerModeProgram.build(ZERO, ground, air, position -> 1, 4, 4, 80, 24, 24);
        var liftAtToggle = program.takeoff().at(4);
        require(program.takeoff().duration() == 84 && Math.abs(liftAtToggle.position().y() - 1.3161092669) < 1e-8
            && liftAtToggle.hostState() != program.takeoff().at(3).hostState()
            && program.takeoff().terminal().equals(program.cruise().initial())
            && program.cruise().terminal().equals(program.landing().initial())
            && program.landing().modeChangeStep() == 7 && program.landing().terminal().velocity().equals(ZERO)
            && program.landing().terminal().support().orElseThrow() == 1, "three exact trajectory junctions");
        refuses(() -> PlayerModeProgram.build(ZERO, ground, air, position -> 1, 4, 4, 80, 6, 24));
        refuses(() -> PlayerModeProgram.build(ZERO, ground, air, position -> position.x() == 0 ? 1 : 0,
            4, 4, 80, 24, 24));
        System.out.println("PASS ordered mode boundaries, early or missing toggle refusal and bounded descent");
    }

    private static void flight() {
        var up = new Vec3(0, 1, 0);
        var direction = new Vec3(1, 1, 0);
        var order = new Order(OWNER, 3, 4, direction, -90, 0, 0, 3, false, Mode.FLIGHT);
        require(PlayerWire.order(PlayerWire.encode(order)).equals(order), "flight order round trip");
        refuses(() -> new Order(OWNER, 3, 4, up, -90));
        refuses(() -> new Order(OWNER, 3, 4, up, -90, 0, 1, 4, false, Mode.FLIGHT));
        refuses(() -> new Order(OWNER, 3, 4, new Vec3(0, 0.5, 0), -90, 0, 0, 4, false, Mode.FLIGHT));
        refuses(() -> new Applied(OWNER, 3, 1, 41, PlayerWire.JUMP | PlayerWire.DESCEND, ZERO, ZERO, Mode.FLIGHT));
        refuses(() -> new Applied(OWNER, 3, 1, 41, PlayerWire.DESCEND, ZERO, ZERO));
        var start = new Sample(10, ZERO);
        var window = new PlayerWindow(order, ACTIONS | PlayerWire.JUMP, start, 10, MOTION);
        var first = new Applied(OWNER, 3, 1, 41, ACTIONS | PlayerWire.JUMP, up, up, Mode.FLIGHT);
        require(PlayerWire.applied(PlayerWire.encode(first)).equals(first), "flight application round trip");
        refuses(() -> window.accept(new Applied(OWNER, 3, 1, 41, ACTIONS | PlayerWire.JUMP, up, up),
            first.actions(), airborne(11, 1)));
        window.accept(first, first.actions(), airborne(11, 1));
        window.accept(new Applied(OWNER, 3, 2, 42, first.actions(), up, up, Mode.FLIGHT),
            first.actions(), airborne(11, 2));
        window.accept(new Applied(OWNER, 3, 3, 43, first.actions(), up, up, Mode.FLIGHT),
            first.actions(), airborne(12, 2));
        window.accept(new Applied(OWNER, 3, 4, 44, 0, ZERO, ZERO, Mode.FLIGHT), 0, airborne(13, 2));
        window.observe(new Sample(13, new Vec3(0, 2, 0)));
        var motion = window.flightKinematics();
        require(window.complete() && motion.paired() == 2 && motion.moving() == 1 && motion.coalesced() == 1
            && motion.unmatched() == 1 && motion.peakStep() == 1 && motion.peakVerticalStep() == 1
            && motion.peakStepChange() == 0,
            "only corroborated samples contribute to flight bounds");
        var revoke = new Revoke(OWNER, 3);
        var stop = new PlayerStop(start, revoke, 10, 2, 0.01, Mode.FLIGHT);
        stop.confirmRelease(revoke);
        var settled = new Vec3(0, 0.5, 0);
        require(!stop.observe(new Sample(11, settled), true) && !stop.observe(new Sample(12, settled), true)
            && stop.observe(new Sample(13, settled), true), "flight rest can settle at a different height");
        System.out.println("PASS flight wire, matching mode, paired bounds and 3D rest");
    }

    private static Reading airborne(long tick, double height) {
        return new Reading(new Sample(tick, new Vec3(0, height, 0)), ZERO, false, OptionalDouble.empty());
    }

    private static void codec() {
        var first = application(1, 41);
        require(PlayerWire.order(PlayerWire.encode(ORDER)).equals(ORDER), "order round trip");
        require(PlayerWire.applied(PlayerWire.encode(first)).equals(first), "application round trip");
        var revoke = new Revoke(OWNER, ORDER.sequence());
        require(PlayerWire.revoke(PlayerWire.encode(revoke)).equals(revoke), "revocation round trip");
        refuses(() -> PlayerWire.revoke(Arrays.copyOf(PlayerWire.encode(revoke), PlayerWire.REVOKE_BYTES - 1)));
        refuses(() -> new Revoke(new Revision(1, 0), ORDER.sequence()));
        refuses(() -> PlayerWire.order(Arrays.copyOf(PlayerWire.encode(ORDER), PlayerWire.ORDER_BYTES + 1)));
        refuses(() -> new Order(OWNER, 3, 1, new Vec3(Double.NaN, 0, 0), 0));
        refuses(() -> new Applied(OWNER, 3, 1, 1, ACTIONS | PlayerWire.BACKWARD, ZERO, ZERO));
        refuses(() -> new Applied(OWNER, 3, 1, 1, ACTIONS, new Vec3(0, Double.NaN, 0), ZERO));
        refuses(() -> new Applied(OWNER, 3, 1, 1, ACTIONS, ZERO, new Vec3(0, Double.NaN, 0)));
        System.out.println("PASS fixed-width player probe wire and malformed records");
    }

    private static void heldInput() {
        var window = window();
        window.accept(application(1, 41), ACTIONS, reading(11));
        window.accept(application(2, 42), ACTIONS,
            new Reading(new Sample(11, new Vec3(0.5, 0, 0)), ZERO, true, GRASS));
        require(window.observed() == null && !window.complete(), "application samples cannot finish a window");
        window.observe(new Sample(11, new Vec3(1, 0, 0)));
        window.observe(new Sample(12, new Vec3(2, 0, 0)));
        require(window.observations() == 1, "duplicate observation without a new application");
        window.accept(application(3, 43), ACTIONS,
            new Reading(new Sample(13, new Vec3(1, 0, 0)), new Vec3(0.5, 0, 0), false, GRASS));
        window.observe(new Sample(13, new Vec3(3, 0, 0)));
        require(window.complete() && window.observations() == 2
            && window.previous().position().x() == 1 && window.observed().position().x() == 3,
            "constant input, independent position measurements, and coalesced Paper ticks");
        var motion = window.kinematics();
        require(motion.pairs() == 2 && motion.samePaperTick() == 1 && motion.movingWithinTick() == 1
            && motion.groundDisagreements() == 1 && motion.peakPaperError() == 0.5
            && motion.peakClientError() == 0.25 && motion.peakTickEndShift() == 2,
            "clock separation, raw velocity comparison, and support agreement");
        System.out.println("PASS held input and coalesced Paper observations");
    }

    private static void groundMotion() {
        var drive = new PlayerGroundMotion.Drive(0.21600002F, 0.98F, 0.003);
        require(Math.abs(drive.acceleration(0.1F, 0.6F) - 0.098) < 1e-7,
            "host attribute and ground friction determine the acceleration");
        var before = reading(11);
        var moved = new Reading(new Sample(11, new Vec3(0.2, 0, -0.1)), ZERO, true, GRASS);
        var estimate = MOTION.estimate(before, moved).orElseThrow();
        double retention = 0.91F * 0.6F;
        require(estimate.velocity().equals(new Vec3(0.2 * retention, 0, -0.1 * retention))
            && estimate.maximumError() == 0.0004 * retention + 1e-9,
            "horizontal retention and packet uncertainty apply even when Paper ticks repeat");
        require(MOTION.estimate(before, new Reading(moved.sample(), ZERO, true, OptionalDouble.empty())).isEmpty(),
            "missing verified support refuses a velocity estimate");
        require(MOTION.estimate(before, new Reading(moved.sample(), ZERO, true, OptionalDouble.of(0.98))).isEmpty(),
            "a changed material cannot use a uniform friction estimate");
        require(MOTION.estimate(before, new Reading(moved.sample(), ZERO, false, GRASS)).isEmpty(),
            "contact disagreement leaves the velocity unknown");
        require(MOTION.corroborated(before, moved, new Vec3(0.2, 0, -0.1))
            && !MOTION.corroborated(before, moved, ZERO), "a position carried across ticks is ambiguous");
        for (var position : new Vec3[]{new Vec3(0.0003, 0, 0), new Vec3(1, 0, 0), new Vec3(0.2, 0.01, 0)}) {
            require(MOTION.estimate(before, new Reading(new Sample(12, position), ZERO, true, GRASS)).isEmpty(),
                "packet-resolution, displacement and height guards");
        }
        var window = window();
        window.accept(application(1, 41), ACTIONS, before);
        window.accept(new Applied(OWNER, ORDER.sequence(), 2, 42, ACTIONS, ZERO, ZERO), ACTIONS, moved);
        var motion = window.kinematics();
        require(motion.estimates() == 0 && motion.ambiguousEstimates() == 1,
            "an ambiguous pair does not become a velocity estimate");
        System.out.println("PASS supported state reconstruction and unsupported velocity estimates");
    }

    private static void revoked() {
        var start = new Sample(10, ZERO);
        var revoke = new Revoke(OWNER, ORDER.sequence());
        var stop = new PlayerStop(start, revoke, 12, 2, 0.01);
        var unconfirmed = new PlayerStop(start, revoke, 3, 2, 0.01);
        require(!unconfirmed.observe(new Sample(11, ZERO), true)
            && !unconfirmed.observe(new Sample(12, ZERO), true), "rest without a release remains unresolved");
        refuses(() -> unconfirmed.confirmRelease(new Revoke(new Revision(1, 3), ORDER.sequence())));
        refuses(() -> unconfirmed.observe(new Sample(14, ZERO), true));
        stop.confirmRelease(revoke);
        refuses(() -> stop.confirmRelease(revoke));
        var coast = new Vec3(0.25, 0, 0);
        require(!stop.observe(new Sample(11, coast), true), "neutral while coasting is not rest");
        require(!stop.observe(new Sample(12, coast), true), "one quiet tick is insufficient");
        require(!stop.observe(new Sample(13, coast), false), "held input resets the proof");
        require(!stop.observe(new Sample(14, coast), true), "new proof begins");
        require(!stop.observe(new Sample(16, coast), true), "a missing observation resets the proof");
        require(!stop.observe(new Sample(17, coast), true), "one contiguous observation");
        refuses(() -> stop.observe(new Sample(17, coast), true));
        require(stop.observe(new Sample(18, coast), true), "neutral and stationary on consecutive ticks");
        refuses(() -> stop.observe(new Sample(23, coast), true));
        System.out.println("PASS revocation requires fresh neutral input and observed rest");
    }

    private static void identity() {
        var window = window();
        refuses(() -> window.accept(new Applied(new Revision(1, 3), 3, 1, 41, ACTIONS, ZERO, ZERO), ACTIONS, reading(11)));
        refuses(() -> window.accept(new Applied(OWNER, 4, 1, 41, ACTIONS, ZERO, ZERO), ACTIONS, reading(11)));
        refuses(() -> window.accept(application(1, 41), 0, reading(11)));
        window.accept(application(1, 41), ACTIONS, reading(11));
        refuses(() -> window.accept(application(1, 41), ACTIONS, reading(11)));
        refuses(() -> window.accept(application(3, 42), ACTIONS, reading(12)));
        refuses(() -> window.accept(application(2, 43), ACTIONS, reading(12)));
        window.accept(application(2, 42), ACTIONS, reading(12));
        refuses(() -> window.observe(new Sample(11, ZERO)));
        require(window.observed() == null, "sample from before the latest application cannot prove an effect");
        System.out.println("PASS ownership, order, replay and causal Paper sample checks");
    }

    private static void unresolved() {
        var window = window();
        window.accept(application(1, 41), ACTIONS, reading(11));
        window.observe(new Sample(11, new Vec3(1, 0, 0)));
        window.observe(new Sample(12, new Vec3(2, 0, 0)));
        require(window.expired(17) && !window.complete() && window.observed().position().x() == 1,
            "lost application cannot consume later movement as proof");
        refuses(() -> window.accept(application(2, 42), ACTIONS, reading(17)));
        System.out.println("PASS observation loss remains unresolved after timeout");
    }

    private static void jumpInput() {
        var order = new Order(OWNER, 3, 3, ORDER.direction(), -90, 15, 2);
        require(PlayerWire.order(PlayerWire.encode(order)).equals(order), "jump step and pitch round trip");
        refuses(() -> new Order(OWNER, 3, 3, ORDER.direction(), -90, 91, 2));
        refuses(() -> new Order(OWNER, 3, 3, ORDER.direction(), -90, 15, 4));
        var displacement = new Vec3(0.15, 0.4, 0);
        int jumping = ACTIONS | PlayerWire.JUMP;
        var second = new Applied(OWNER, 3, 2, 42, jumping, ZERO, displacement);
        require(PlayerWire.applied(PlayerWire.encode(second)).equals(second), "vertical displacement round trip");
        var start = new Sample(10, ZERO);
        var flight = new Reading(new Sample(12, displacement), ZERO, false, OptionalDouble.empty());
        var window = new PlayerWindow(order, ACTIONS, start, 6, MOTION);
        var unexpected = new Applied(OWNER, 3, 1, 41, jumping, ZERO, displacement);
        refuses(() -> window.accept(unexpected, jumping, reading(11)));
        refuses(() -> window().accept(new Applied(OWNER, 3, 1, 41, ACTIONS, ZERO, displacement), ACTIONS, reading(11)));
        window.accept(application(1, 41), ACTIONS, reading(11));
        refuses(() -> window.accept(second, ACTIONS, flight));
        window.accept(second, jumping, flight);
        refuses(() -> window.accept(new Applied(OWNER, 3, 3, 43, jumping, ZERO, displacement), jumping, flight));
        window.accept(application(3, 43), ACTIONS, new Reading(new Sample(13, displacement), ZERO, false,
            OptionalDouble.empty()));
        window.observe(new Sample(13, displacement));
        require(window.complete() && window.kinematics().estimates() == 0,
            "one-shot input leaves flight out of ground velocity reconstruction");
        var releasing = new Order(OWNER, 3, 3, ORDER.direction(), -90, 15, 2, 2, true);
        require(PlayerWire.order(PlayerWire.encode(releasing)).equals(releasing), "neutral tail and release round trip");
        refuses(() -> new Order(OWNER, 3, 3, ORDER.direction(), -90, 15, 2, 3, true));
        var released = new PlayerWindow(releasing, ACTIONS, start, 6, MOTION);
        released.accept(application(1, 41), ACTIONS, reading(11));
        released.accept(second, jumping, flight);
        refuses(() -> released.accept(application(3, 43), ACTIONS, reading(13)));
        released.accept(new Applied(OWNER, 3, 3, 43, 0, ZERO, ZERO), 0, reading(13));
        require(released.allApplied(), "the final action is neutral before the release");
        System.out.println("PASS jump input and Paper agreement on one step, with independent vertical observation");
    }

    private static void jumpObservation() {
        var settings = new PlayerJump.Settings(-90, 15, 4, 10, 2, 0.5, 0.7, 0.2);
        var start = new Sample(10, ZERO);
        var takeoff = new Sample(11, new Vec3(0.1, 0.4, 0));
        var apex = new Sample(12, new Vec3(0.2, 1, 0));
        var landing = new Sample(13, new Vec3(0.4, 0, 0));
        var unready = new PlayerJump(start, settings);
        unready.observe(start, true, -90, 15);
        unready.observe(start, true, 0, 15);
        refuses(() -> unready.observe(takeoff, false, -90, 15));
        var jump = new PlayerJump(start, settings);
        jump.observe(start, true, 270, 15);
        jump.observe(start, true, -90, 15);
        jump.observe(takeoff, false, -90, 15);
        require(!jump.landed(), "takeoff is not a receipt of landing");
        refuses(() -> jump.observe(landing, true, -90, 15));
        jump.observe(apex, false, -90, 15);
        jump.observe(landing, true, -90, 15);
        require(jump.landed() && jump.lookTicks() == 2 && jump.airTicks() == 2 && jump.rise() == 1
            && jump.landingTravel() == 0.4, "anticipated look, observed rise and landing support");
        refuses(() -> jump.observe(takeoff, false, -90, 15));
        System.out.println("PASS jump observation rejects missing gaze, early landing and a second takeoff");
    }

    private static void jumpPrediction() {
        var drive = new PlayerGroundMotion.Drive(0.21600002F, 0.98F, 0.003);
        var model = new PlayerJumpPrediction(drive.acceleration(0.1F, 0.6F), (double) 0.02F * drive.inputScale(),
            0.91F * 0.6F, 0.91F, 0.98F, 0.08, 0.42F, drive.deadZone());
        var settings = new PlayerJump.Settings(-90, 15, 7, 24, 3, 0.5, 0.7, 0.2);
        var start = new Sample(10, new Vec3(4.5, -60, 0.5));
        var trace = model.trace(start.position(), settings.jumpStep(), settings.steps());
        require(trace.steps().size() == 24 && trace.landingTick() == 18 && Math.abs(trace.rise() - 1.25220334) < 1e-8,
            "pinned impulse and drag produce the expected contact timeline");
        var stopped = model.trace(start.position(), 7, 24, 48);
        require(stopped.landingTick() == trace.landingTick() && stopped.steps().subList(0, 24).equals(trace.steps())
            && stopped.steps().getLast().terminal().velocity().x() == 0
            && stopped.steps().getLast().terminal().position().equals(stopped.steps().get(46).terminal().position()),
            "neutral braking preserves the jump and reaches stationary support");
        var takeoff = trace.steps().get(6);
        var touchdown = trace.steps().get(17);
        require(trace.steps().get(5).terminal().support().isPresent() && takeoff.terminal().support().isEmpty()
            && touchdown.terminal().support().isPresent() && touchdown.terminal().position().y() == start.position().y()
            && touchdown.sweep().minimum().y() == start.position().y()
            && touchdown.sweep().maximum().y() == trace.steps().get(16).terminal().position().y(),
            "sampled contact and sweep cover the actual descending tick");
        refuses(() -> model.trace(start.position(), 7, 8));
        refuses(() -> model.trace(start.position(), 0, 24));

        var verifier = new PlayerJump(start, settings);
        var first = trace.steps().getFirst().terminal();
        var displacement = new Vec3(first.position().x() - start.position().x(), 0, 0);
        var applied = new Applied(OWNER, 1, 1, 41, ACTIONS, first.velocity(), displacement);
        var observed = new Sample(11, first.position());
        refuses(() -> verifier.compare(trace, applied, start, Terrain.SUPPORT, MOTION.positionUncertainty()));
        refuses(() -> verifier.compare(trace, applied, observed, 0, MOTION.positionUncertainty()));
        verifier.compare(trace, applied, observed, Terrain.SUPPORT, MOTION.positionUncertainty());
        refuses(() -> verifier.compare(trace, applied, observed, Terrain.SUPPORT, MOTION.positionUncertainty()));
        require(verifier.comparedTicks() == 1 && verifier.positionError() == 0 && verifier.velocityError() == 0,
            "application samples are ordered and checked against Paper");
        System.out.println("PASS pinned jump prediction, contact envelope, and independent observation refusals");
    }

    private static void jumpBrakingObservation() {
        var drive = new PlayerGroundMotion.Drive(0.21600002F, 0.98F, 0.003);
        var model = new PlayerJumpPrediction(drive.acceleration(0.1F, 0.6F), (double) 0.02F * drive.inputScale(),
            0.91F * 0.6F, 0.91F, 0.98F, 0.08, 0.42F, drive.deadZone());
        var settings = new PlayerJump.Settings(-90, 15, 7, 24, 3, 0.5, 0.7, 0.2);
        var start = new Sample(10, new Vec3(4.5, -60, 0.5));
        var trace = model.trace(start.position(), settings.jumpStep(), settings.steps(), 48);
        var verifier = new PlayerJump(start, settings);
        double tolerance = MOTION.positionUncertainty();
        var previous = trace.initial();
        int step = 0;
        for (var prediction : trace.steps()) {
            ++step;
            var state = prediction.terminal();
            var displacement = new Vec3(state.position().x() - previous.position().x(),
                state.position().y() - previous.position().y(), state.position().z() - previous.position().z());
            var applied = new Applied(OWNER, 1, step, 40 + step,
                step <= settings.steps() ? ACTIONS : 0, state.velocity(), displacement);
            var sample = new Sample(10 + step, state.position());
            long support = state.support().orElse(0);
            if (step == 29) {
                var ahead = new Sample(sample.tick(), trace.steps().get(step).terminal().position());
                var behind = new Sample(sample.tick(), trace.steps().get(step - 3).terminal().position());
                var wrongVelocity = new Applied(OWNER, 1, step, 40 + step, 0, ZERO, displacement);
                var delayed = new Sample(sample.tick(), previous.position());
                refuses(() -> verifier.compare(trace, applied, ahead, support, tolerance));
                refuses(() -> verifier.compare(trace, applied, behind, support, tolerance));
                refuses(() -> verifier.compare(trace, wrongVelocity, delayed, support, tolerance));
                sample = delayed;
            }
            verifier.compare(trace, applied, sample, support, tolerance);
            previous = state;
        }
        require(verifier.deferredTicks() == 1 && verifier.positionError() == 0,
            "late braking pose matches only an already applied tick");
        var terminal = new Sample(59, previous.position());
        require(verifier.observeRest(trace, terminal, Terrain.SUPPORT, tolerance), "Paper confirmed the terminal pose");
        var back = new Sample(60, trace.steps().get(27).terminal().position());
        refuses(() -> verifier.observeRest(trace, back, Terrain.SUPPORT, tolerance));
        refuses(() -> verifier.observeRest(trace, terminal, Terrain.SUPPORT + 1, tolerance));
        System.out.println("PASS monotone braking observations and terminal support");
    }

    private static PlayerWindow window() {
        return new PlayerWindow(ORDER, ACTIONS, new Sample(10, ZERO), 6, MOTION);
    }

    private static Applied application(int step, long tick) {
        return new Applied(OWNER, ORDER.sequence(), step, tick, ACTIONS,
            new Vec3(0.25, 0, 0), new Vec3(0.5, 0, 0));
    }

    private static Reading reading(long tick) {
        return new Reading(new Sample(tick, ZERO), ZERO, true, GRASS);
    }

    private static void refuses(Runnable action) {
        try {
            action.run();
        } catch (IllegalArgumentException | IllegalStateException expected) {
            return;
        }
        throw new AssertionError("Invalid record or transition was accepted");
    }

    private static void require(boolean value, String message) {
        if (!value) {
            throw new AssertionError(message);
        }
    }
}

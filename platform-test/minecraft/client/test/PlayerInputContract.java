// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.client;

import java.nio.file.Path;
import net.minecraft.client.player.ClientInput;
import net.minecraft.world.entity.player.Input;
import net.minecraft.world.phys.Vec2;
import rgn.GroundRequest.Revision;
import rgn.GroundRequest.Vec3;
import rgn.motion.controls.PlanarControls;
import rgn.motion.controls.PlanarControls.Settings;
import rgn.minecraft.client.PlayerInputPort.Intent;
import rgn.minecraft.client.PlayerInputPort.View;
import rgn.minecraft.transport.PlayerWire.Mode;

public final class PlayerInputContract {
    private static final Revision GRANT = new Revision(12, 1);
    private static final Vec3 UP = new Vec3(0, 1, 0);
    private static final Vec3 EAST = new Vec3(1, 0, 0);
    private static final Vec3 SOUTH = new Vec3(0, 0, 1);
    private static final Vec3 ZERO = new Vec3(0, 0, 0);
    private static final Settings SETTINGS = new Settings(UP, .01, 1e-12, true);
    private static final Input MANUAL = new Input(false, true, false, false, false, false, false);

    private View view;
    private final PlayerInputPort input;

    private PlayerInputContract(PlanarControls controls) {
        var manual = new ClientInput() {
            @Override
            public void tick() {
                keyPresses = MANUAL;
                moveVector = new Vec2(0, -1);
            }
        };
        input = new PlayerInputPort(manual, controls, SETTINGS, () -> view);
    }

    public static void main(String[] args) throws Exception {
        var controls = PlanarControls.load(Path.of(args[0]));
        var test = new PlayerInputContract(controls);
        switch (args[1]) {
            case "directions" -> test.directions();
            case "freshness" -> test.freshness();
            case "release" -> test.release();
            case "refusals" -> test.refusals();
            case "flight" -> test.flight();
            default -> throw new AssertionError("Unknown client input category");
        }
        System.out.println("Minecraft 26.1.2 client input " + args[1] + " passed");
    }

    private void directions() {
        require(input.acquire(GRANT), "acquire");
        drive(1, EAST, EAST, false);
        require(input.keyPresses.forward() && input.hasForwardImpulse() && input.appliedTick() == 1,
            "forward action has the consumed client tick");
        drive(2, EAST, SOUTH, false);
        require(input.keyPresses.left() && !input.keyPresses.forward()
            && input.getMoveVector().x == 1, "lateral action after a view change");
        drive(3, new Vec3(1, 0, 1), EAST, true);
        require(input.keyPresses.forward() && input.keyPresses.right() && input.keyPresses.jump()
            && Math.abs(input.getMoveVector().length() - 1) < 1e-6
            && input.getMoveVector().x < 0, "vanilla diagonal normalization and explicit jump");
    }

    private void freshness() {
        require(input.acquire(GRANT), "acquire");
        drive(1, EAST, EAST, false);
        require(!input.stage(new Intent(GRANT, 1, EAST, false)), "consumed command cannot replay");
        input.tick();
        require(neutral() && input.appliedTick() == 0, "a repeated callback cannot report an application");
        view = new View(GRANT, 3, EAST);
        require(input.stage(new Intent(GRANT, 2, EAST, true))
            && !input.stage(new Intent(GRANT, 3, EAST, false)), "one pending slot");
        input.tick();
        require(neutral() && !input.stage(new Intent(GRANT, 3, EAST, false)),
            "late command is discarded and cannot fill the expired tick");
    }

    private void release() {
        input.tick();
        require(input.keyPresses.equals(MANUAL), "manual before acquisition");
        require(input.acquire(GRANT), "acquire");
        drive(1, EAST, EAST, true);
        view = null;
        input.tick();
        require(neutral(), "view loss takes automated actions to neutral");
        require(input.stage(new Intent(GRANT, 2, EAST, true)), "stage before release");
        input.release(new Revision(12, 2));
        require(!input.acquire(new Revision(12, 2)), "wrong grant cannot release a held lease");
        input.release(GRANT);
        require(neutral(), "release immediately discards held input");
        input.tick();
        require(input.keyPresses.equals(MANUAL), "manual restored without changing its actions");
    }

    private void refusals() {
        require(input.acquire(GRANT), "acquire");
        drive(1, EAST, UP, true);
        require(neutral(), "invalid view also refuses a staged jump");
        view = new View(new Revision(12, 2), 2, EAST);
        require(input.stage(new Intent(GRANT, 2, EAST, true)), "matching intent owner");
        input.tick();
        require(neutral(), "view under a different owner cannot apply input");
        drive(3, ZERO, EAST, false);
        require(neutral() && input.appliedTick() == 3, "a valid stop applies neutral for its tick");
    }

    private void flight() {
        require(input.acquire(GRANT), "acquire flight");
        fly(1, UP, Mode.FLIGHT);
        require(input.keyPresses.jump() && input.getMoveVector().equals(Vec2.ZERO), "pure ascent");
        fly(2, new Vec3(1, 1, 0), Mode.FLIGHT);
        require(input.keyPresses.jump() && input.keyPresses.forward(), "held ascent can compose");
        fly(3, ZERO, Mode.FLIGHT);
        require(neutral() && input.appliedTick() == 3, "neutral flight tick");
        fly(4, UP, Mode.FLIGHT);
        require(neutral() && input.appliedTick() == 0, "refuse a second ascent within the vanilla toggle horizon");
        require(!input.stage(new Intent(GRANT, 4, UP, false, Mode.FLIGHT)), "expired ascent cannot replay");
        fly(9, UP, Mode.FLIGHT);
        require(input.keyPresses.jump() && input.appliedTick() == 9, "ascent can resume outside the horizon");
        fly(10, UP, Mode.GROUND);
        require(neutral() && input.appliedTick() == 0, "flight command with a Ground observation must be neutral");
        fly(11, new Vec3(1, -1, 0), Mode.FLIGHT);
        require(input.keyPresses.shift() && !input.keyPresses.jump() && input.keyPresses.forward(),
            "descent has its own key and can compose");
        input.release(GRANT);
        require(neutral(), "release clears vertical inputs");
    }

    private void fly(long tick, Vec3 direction, Mode observed) {
        view = new View(GRANT, tick, EAST, observed);
        require(input.stage(new Intent(GRANT, tick, direction, false, Mode.FLIGHT)), "stage fresh flight");
        input.tick();
    }

    private void drive(long tick, Vec3 direction, Vec3 forward, boolean jump) {
        view = new View(GRANT, tick, forward);
        require(input.stage(new Intent(GRANT, tick, direction, jump)), "stage fresh input");
        input.tick();
    }

    private boolean neutral() {
        return input.keyPresses.equals(Input.EMPTY) && input.getMoveVector().equals(Vec2.ZERO);
    }

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new AssertionError(message);
        }
    }
}

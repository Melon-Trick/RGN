// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.client;

import java.util.function.Supplier;
import net.minecraft.client.player.ClientInput;
import net.minecraft.world.entity.player.Input;
import net.minecraft.world.phys.Vec2;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Revision;
import rgn.GroundRequest.Vec3;
import rgn.motion.controls.PlanarControls;
import rgn.motion.controls.PlanarControls.Settings;
import rgn.minecraft.transport.PlayerWire;
import rgn.minecraft.transport.PlayerWire.Mode;

/** Client-thread input port. An applied action is independent of any physical receipt. */
final class PlayerInputPort extends ClientInput {
    // LocalPlayer in the pinned client retains its double-tap timer for seven ticks.
    private static final int FLIGHT_TOGGLE_TICKS = 7;

    record View(Revision owner, long tick, Vec3 forward, Mode mode) {
        View(Revision owner, long tick, Vec3 forward) { this(owner, tick, forward, Mode.GROUND); }
    }
    record Intent(Revision owner, long tick, Vec3 direction, boolean jump, Mode mode) {
        Intent(Revision owner, long tick, Vec3 direction, boolean jump) {
            this(owner, tick, direction, jump, Mode.GROUND);
        }
    }

    private final ClientInput manual;
    private final PlanarControls controls;
    private final Settings settings;
    private final Supplier<View> observe;
    private Revision owner;
    private Intent pending;
    private long consumedTick;
    private long appliedTick;
    private long lastAscentPress;

    PlayerInputPort(ClientInput manual, PlanarControls controls, Settings settings, Supplier<View> observe) {
        this.manual = manual;
        this.controls = controls;
        this.settings = settings;
        this.observe = observe;
    }

    boolean acquire(Revision grant) {
        if (owner != null || grant.identity() == 0 || grant.revision() == 0) {
            return false;
        }
        owner = grant;
        return true;
    }

    boolean stage(Intent intent) {
        if (owner == null || !owner.equals(intent.owner()) || pending != null || intent.tick() <= consumedTick
            || !PlayerWire.validDirection(intent.direction(), intent.mode()) || intent.mode() == Mode.FLIGHT && intent.jump()) {
            return false;
        }
        pending = intent;
        return true;
    }

    void release(Revision grant) {
        if (owner != null && owner.equals(grant)) {
            owner = null;
            pending = null;
            appliedTick = 0;
            neutral();
        }
    }

    long appliedTick() { return appliedTick; }

    @Override
    public void tick() {
        appliedTick = 0;
        if (owner == null) {
            manual.tick();
            keyPresses = manual.keyPresses;
            moveVector = manual.getMoveVector();
            return;
        }
        boolean previouslyAscending = keyPresses.jump();
        neutral();
        var intent = pending;
        pending = null;
        var view = observe.get();
        if (view == null || !owner.equals(view.owner()) || view.tick() <= consumedTick) {
            return;
        }
        consumedTick = view.tick();
        if (intent == null || intent.tick() != consumedTick || intent.mode() != view.mode()) {
            return;
        }
        var direction = intent.direction();
        boolean ascent = intent.mode() == Mode.FLIGHT && direction.y() > 0;
        if (ascent && !previouslyAscending && lastAscentPress != 0
            && consumedTick - lastAscentPress <= FLIGHT_TOGGLE_TICKS) {
            return;
        }
        var planar = direction.y() == 0 ? direction : new Vec3(direction.x(), 0, direction.z());
        var selected = controls.select(planar, view.forward(), settings);
        if (selected.status() != Status.READY && selected.status() != Status.ABSENT) {
            return;
        }
        var longitudinal = selected.longitudinal();
        var lateral = selected.lateral();
        keyPresses = new Input(longitudinal > 0, longitudinal < 0, lateral < 0, lateral > 0,
            intent.jump() || ascent, intent.mode() == Mode.FLIGHT && direction.y() < 0, false);
        moveVector = new Vec2(-lateral, longitudinal).normalized();
        if (ascent && !previouslyAscending) {
            lastAscentPress = consumedTick;
        }
        appliedTick = consumedTick;
    }

    private void neutral() {
        keyPresses = Input.EMPTY;
        moveVector = Vec2.ZERO;
    }
}

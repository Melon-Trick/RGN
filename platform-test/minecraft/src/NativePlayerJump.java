// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import java.util.List;
import java.util.OptionalLong;
import org.bukkit.entity.Player;
import rgn.geometry.Vec3;
import rgn.minecraft.probe.BlockCollision.Axis;
import rgn.minecraft.probe.PlayerJump.Settings;
import rgn.minecraft.probe.PlayerJumpPrediction.Trace;
import rgn.minecraft.probe.PlayerWindow.Sample;
import rgn.minecraft.transport.PlayerWire.Order;
import rgn.minecraft.transport.PlayerWire.Revoke;
import rgn.movement.Contact;
import rgn.movement.SampledMovement;
import rgn.movement.SampledMovementStep;
import rgn.movement.State;
import rgn.movement.preparation.MovementSequenceRequest;
import rgn.movement.preparation.PreparationSettings;
import rgn.support.Revision;
import rgn.support.Status;

/** Adapts one prepared tick batch to the existing observed native authority. */
final class NativePlayerJump {
    private static final Vec3 REST = new Vec3(0, 0, 0);
    private final Player player;
    private final Terrain terrain;
    private final NativeGroundBatch batch;
    private final Revision owner;
    private final Settings look;
    private final boolean distinctSupports;
    private final double supportHeight;
    private final State initial;
    private boolean crossedGap;

    NativePlayerJump(Player player, Revision owner, Terrain terrain, Trace trace, Settings settings, double tolerance) {
        this.player = player;
        this.owner = owner;
        this.terrain = terrain;
        initial = effective(trace.initial());
        var last = effective(trace.steps().getLast().terminal());
        require(last.velocity().equals(REST) && last.support().isPresent(), "Jump batch must finish at rest on support");
        distinctSupports = !initial.support().equals(last.support());
        supportHeight = initial.position().y();
        var world = player.getWorld();
        var source = new Revision(world.getUID().getMostSignificantBits() | 1L, owner.revision());
        var steps = trace.steps().stream().map(step -> new SampledMovementStep(effective(step.terminal()), step.sweep())).toList();
        var model = new SampledMovement(new Revision(1, 1), initial, steps, Contact.TAKEOFF_AND_LANDING,
            0, 0, NativeGroundBatch.traceBytes());
        int duration = steps.size();
        var request = new MovementSequenceRequest(source, new Revision(2, owner.revision()), player.getEntityId(),
            new Vec3(0, -trace.gravity(), 0), initial, last, List.of(), List.of(model),
            List.of(new MovementSequenceRequest.Phase(0, last, duration)),
            new PreparationSettings(tolerance, tolerance, 0, duration), NativeGroundBatch.limits());
        var landing = steps.get(trace.landingTick() - 1).terminal();
        require(landing.support().equals(last.support()), "Landing is outside the admitted support");
        look = aim(settings, player.getEyeHeight(), initial.position(), landing.position());
        batch = new NativeGroundBatch(owner, request, new SampledGround(terrain, model));
    }

    private static Settings aim(Settings settings, double eyeHeight, Vec3 start, Vec3 landing) {
        double x = landing.x() - start.x();
        double z = landing.z() - start.z();
        double y = landing.y() - start.y() - eyeHeight;
        return settings.withLook((float) Math.toDegrees(Math.atan2(-x, z)),
            (float) Math.toDegrees(Math.atan2(-y, Math.hypot(x, z))));
    }

    Settings look() { return look; }

    Order begin(int neutralSteps) {
        return new Order(owner, batch.begin(), neutralSteps, REST, look.yaw(), look.pitch(), 0);
    }

    long advance(Sample sample) {
        require(sample.position().equals(initial.position()), "Player moved while the jump port was arming");
        return batch.advance(state(sample));
    }

    Revoke release() { return batch.release(); }

    long support(Sample sample) {
        var box = player.getBoundingBox();
        require(terrain.current(player.getWorld())
            && terrain.coversShape(Terrain.relative(box, sample.position())),
            "World or player body changed during the native jump");
        var contact = terrain.supportAt(Terrain.relative(box, REST), terrain.cellCount());
        require(contact.status() == Status.READY || contact.status() == Status.ABSENT,
            "No observed contact coverage for native jump");
        if (distinctSupports && !crossedGap && sample.position().y() > supportHeight) {
            box.shift(0, supportHeight - sample.position().y(), 0);
            // The entire footprint must have room through one full block
            // below the departure plane. An occupied but covered top face
            // on the raised platform is not evidence of open space.
            var below = BlockCollision.clip(terrain, Axis.VERTICAL, Terrain.relative(box, REST), -1, terrain.cellCount());
            crossedGap = below.status() == Status.READY && below.distance() == -1;
        }
        return contact.id();
    }

    long complete(Sample sample, int appliedTicks) {
        require(!distinctSupports || crossedGap, "Missing airborne gap crossing");
        return batch.complete(state(sample), appliedTicks);
    }

    void unresolved() {
        batch.unresolved();
    }

    private State state(Sample sample) {
        long support = support(sample);
        require(support != 0, "The native jump receipt needs an observed support");
        return new State(sample.position(), REST, OptionalLong.of(support), initial.hostState());
    }

    private static State effective(State raw) {
        var velocity = raw.velocity();
        return raw.support().isPresent()
            ? new State(raw.position(), new Vec3(velocity.x(), 0, velocity.z()), raw.support(), raw.hostState())
            : raw;
    }

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new IllegalStateException(message);
        }
    }
}

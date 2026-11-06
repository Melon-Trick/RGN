// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import java.io.IOException;
import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.OptionalLong;
import org.bukkit.entity.Player;
import rgn.GroundExecution;
import rgn.GroundExecution.Command;
import rgn.GroundExecution.CommandKind;
import rgn.GroundExecution.Disposition;
import rgn.GroundExecution.Event;
import rgn.GroundExecution.Issue;
import rgn.GroundExecution.Observation;
import rgn.GroundExecution.Receipt;
import rgn.GroundPlanner;
import rgn.GroundPlanner.Plan;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Contact;
import rgn.GroundRequest.Revision;
import rgn.GroundRequest.State;
import rgn.GroundRequest.Vec3;
import rgn.GroundSequenceRequest;
import rgn.GroundSequenceRequest.SampledMove;
import rgn.GroundSequenceRequest.SampledStep;
import rgn.minecraft.probe.BlockCollision.Axis;
import rgn.minecraft.probe.PlayerJump.Settings;
import rgn.minecraft.probe.PlayerJumpPrediction.Trace;
import rgn.minecraft.probe.PlayerWindow.Sample;
import rgn.minecraft.transport.PlayerWire.Order;
import rgn.minecraft.transport.PlayerWire.Revoke;

/** Adapts one prepared tick batch to the existing observed native authority. */
final class NativePlayerJump {
    private static final Vec3 REST = new Vec3(0, 0, 0);
    private final Player player;
    private final Terrain terrain;
    private final Plan plan;
    private final GroundExecution execution;
    private final Revision owner;
    private final Settings look;
    private final boolean distinctSupports;
    private final double supportHeight;
    private Observation observed;
    private Command pending;
    private boolean crossedGap;

    NativePlayerJump(Player player, Revision owner, Terrain terrain, Trace trace, Settings settings, double tolerance) {
        this.player = player;
        this.owner = owner;
        this.terrain = terrain;
        var initial = effective(trace.initial());
        var last = effective(trace.steps().getLast().terminal());
        require(last.velocity().equals(REST) && last.support().isPresent(), "Jump batch must finish at rest on support");
        distinctSupports = !initial.support().equals(last.support());
        supportHeight = initial.position().y();
        var world = player.getWorld();
        var source = new Revision(world.getUID().getMostSignificantBits() | 1L, owner.revision());
        var steps = trace.steps().stream().map(step -> new SampledStep(effective(step.terminal()), step.sweep())).toList();
        var model = new SampledMove(new Revision(1, 1), initial, steps, Contact.TAKEOFF_AND_LANDING,
            0, 0, Long.getLong("rgn.minecraft.player.jump-trace-bytes", 0));
        int duration = steps.size();
        long bytes = Long.getLong("rgn.minecraft.player.phase-bytes", 0);
        var limits = new GroundSequenceRequest.Limits(Long.getLong("rgn.minecraft.player.phase-work", 0),
            Long.getLong("rgn.minecraft.player.jump-input-bytes", 0), 1, 1, bytes, bytes, bytes, bytes);
        var request = new GroundSequenceRequest(source, new Revision(2, owner.revision()), player.getEntityId(),
            new Vec3(0, -trace.gravity(), 0), initial, last, List.of(), List.of(model),
            List.of(new GroundSequenceRequest.Phase(0, last, duration)),
            new GroundSequenceRequest.Settings(tolerance, tolerance, 0, duration), limits);
        try {
            plan = GroundPlanner.load(Path.of(System.getProperty("rgn.minecraft.native")))
                .prepare(request, new SampledGround(terrain, model));
        } catch (IOException error) {
            throw new IllegalStateException("Cannot load native jump planning", error);
        }
        try {
            var phase = plan.phase(0).orElseThrow();
            require(phase.initial().equals(initial) && phase.terminal().equals(last)
                && phase.duration() == duration && phase.contact() == Contact.TAKEOFF_AND_LANDING,
                "Prepared jump lost its contact or endpoint");
            var landing = steps.get(trace.landingTick() - 1).terminal();
            require(landing.support().equals(phase.terminal().support()), "Landing is outside the admitted support");
            look = aim(settings, player.getEyeHeight(), phase.initial().position(), landing.position());
            execution = plan.admit(owner);
        } catch (RuntimeException | Error error) {
            plan.close();
            throw error;
        }
        observed = new Observation(player.getEntityId(), source, 1, 0, initial, Optional.empty());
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
        propose(CommandKind.BEGIN);
        return new Order(owner, pending.sequence(), neutralSteps, REST, look.yaw(), look.pitch(), 0);
    }

    long advance(Sample sample) {
        require(sample.position().equals(observed.state().position()), "Player moved while the jump port was arming");
        acknowledge(sample, 0, Optional.of(owner), Event.BEGAN);
        propose(CommandKind.ADVANCE);
        require(pending.finalAdvance() && pending.begin() == 0, "The sampled jump needs one complete native batch");
        return pending.sequence();
    }

    Revoke release() { return new Revoke(owner, pending.sequence()); }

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
        require(pending != null && pending.end() == appliedTicks && (!distinctSupports || crossedGap),
            "Incomplete native jump receipt or missing airborne gap crossing");
        acknowledge(sample, appliedTicks, Optional.empty(), Event.COMPLETED);
        require(execution.report().arrival().orElseThrow().equals(observed), "Native arrival must match the observed body");
        long work = execution.report().work();
        plan.close();
        return work;
    }

    void unresolved() {
        if (pending != null) {
            execution.acknowledge(new Receipt(owner, pending.sequence(), Disposition.UNKNOWN,
                Issue.NONE, Status.READY, Optional.empty()));
        }
    }

    private void propose(CommandKind kind) {
        pending = execution.propose(observed, plan.report().duration()).command().orElseThrow();
        require(pending.kind() == kind, "Unexpected native jump command");
    }

    private void acknowledge(Sample sample, double time, Optional<Revision> holder, Event expected) {
        long support = support(sample);
        require(support != 0, "The native jump receipt needs an observed support");
        var state = new State(sample.position(), REST, OptionalLong.of(support), observed.state().hostState());
        observed = new Observation(observed.body(), observed.source(), observed.version() + 1, time, state, holder);
        var receipt = new Receipt(owner, pending.sequence(), Disposition.APPLIED, Issue.NONE, Status.READY,
            Optional.of(observed));
        var report = execution.acknowledge(receipt);
        pending = null;
        require(report.event() == expected, "Native jump receipt was refused: " + report);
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

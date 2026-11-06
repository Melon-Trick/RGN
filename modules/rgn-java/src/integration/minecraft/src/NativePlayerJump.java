// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import java.io.IOException;
import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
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
    private Observation observed;
    private Command pending;

    NativePlayerJump(Player player, Revision owner, Trace trace, Settings settings, double tolerance,
                     boolean obstructed) {
        this.player = player;
        this.owner = owner;
        var initial = effective(trace.initial());
        var last = effective(trace.steps().getLast().terminal());
        require(last.velocity().equals(REST) && last.support().isPresent(), "Jump batch must finish at rest on support");
        terrain = capture(player, trace, tolerance, obstructed);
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
            plan = GroundPlanner.load(Path.of(System.getProperty("rgn.minecraft.native"))).prepare(request, terrain);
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

    private static Terrain capture(Player player, Trace trace, double tolerance, boolean obstructed) {
        var world = player.getWorld();
        var start = trace.initial().position();
        var last = trace.steps().getLast().terminal().position();
        var shape = Terrain.relative(player.getBoundingBox(), start);
        var box = player.getBoundingBox().expandDirectional(last.x() - start.x(), trace.rise(), 0)
            .expand(tolerance, 0, tolerance);
        int floor = (int) Math.floor(Math.nextDown(box.getMinY()));
        var region = new Terrain.Region((int) Math.floor(box.getMinX()), (int) Math.ceil(box.getMaxX()), floor,
            (int) Math.ceil(box.getMaxY()), (int) Math.floor(box.getMinZ()), (int) Math.ceil(box.getMaxZ()));
        long width = (long) region.maxX() - region.minX();
        long height = (long) region.ceiling() - region.floor();
        long depth = (long) region.maxZ() - region.minZ();
        int cap = Integer.getInteger("rgn.minecraft.player.maximum-phase-cells", 0);
        require(width > 0 && height > 0 && depth > 0 && width <= cap / height / depth && region.loaded(world),
            "Jump snapshot exceeds its loaded fixture budget");
        int z = (int) Math.floor(start.z());
        var material = world.getBlockAt((int) Math.floor(start.x()), floor, z).getType();
        if (obstructed) {
            var landing = trace.steps().get(trace.landingTick() - 1).terminal().position();
            var block = world.getBlockAt((int) Math.floor(landing.x()), floor + 1, z);
            require(block.getType().isAir(), "Jump obstruction fixture requires air at reception");
            block.setType(material, false);
        }
        return Terrain.capture(world, region, material, shape, player.getEntityId());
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
        verify(sample);
        require(sample.position().equals(observed.state().position()), "Player moved while the jump port was arming");
        acknowledge(sample, 0, Optional.of(owner), Event.BEGAN);
        propose(CommandKind.ADVANCE);
        require(pending.finalAdvance() && pending.begin() == 0, "The sampled jump needs one complete native batch");
        return pending.sequence();
    }

    Revoke release() { return new Revoke(owner, pending.sequence()); }

    void verify(Sample sample) {
        require(terrain.current(player.getWorld())
            && terrain.coversShape(Terrain.relative(player.getBoundingBox(), sample.position())),
            "World or player body changed during the native jump");
    }

    long complete(Sample sample, int appliedTicks) {
        verify(sample);
        require(pending != null && pending.end() == appliedTicks, "Incomplete native jump receipt");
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
        var state = new State(sample.position(), REST, observed.state().support(), observed.state().hostState());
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

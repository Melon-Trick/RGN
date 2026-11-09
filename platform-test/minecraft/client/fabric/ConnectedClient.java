// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.client;

import java.io.IOException;
import java.net.InetSocketAddress;
import java.nio.file.Path;
import net.fabricmc.api.ClientModInitializer;
import net.fabricmc.fabric.api.client.event.lifecycle.v1.ClientTickEvents;
import net.fabricmc.fabric.api.client.networking.v1.ClientPlayConnectionEvents;
import net.fabricmc.fabric.api.client.networking.v1.ClientPlayNetworking;
import net.fabricmc.fabric.api.networking.v1.PayloadTypeRegistry;
import net.minecraft.client.Minecraft;
import net.minecraft.client.player.ClientInput;
import net.minecraft.client.player.LocalPlayer;
import net.minecraft.network.RegistryFriendlyByteBuf;
import net.minecraft.network.codec.StreamCodec;
import net.minecraft.network.protocol.common.custom.CustomPacketPayload;
import net.minecraft.resources.Identifier;
import rgn.GroundRequest.Revision;
import rgn.GroundRequest.Vec3;
import rgn.motion.controls.PlanarControls;
import rgn.motion.controls.PlanarControls.Settings;
import rgn.minecraft.client.PlayerInputPort.Intent;
import rgn.minecraft.client.PlayerInputPort.View;
import rgn.minecraft.transport.PlayerWire;
import rgn.minecraft.transport.PlayerWire.Mode;
import rgn.minecraft.transport.PlayerWire.Applied;
import rgn.minecraft.transport.PlayerWire.Order;
import rgn.minecraft.transport.PlayerWire.Revoke;

/** Opt-in loopback fixture. LocalPlayer retains ownership of simulation and packet emission. */
public final class ConnectedClient implements ClientModInitializer {
    private static final Vec3 NEUTRAL = new Vec3(0, 0, 0);
    private record Incoming(Order order) implements CustomPacketPayload {
        static final Type<Incoming> TYPE =
            new Type<>(Identifier.fromNamespaceAndPath(PlayerWire.NAMESPACE, PlayerWire.ORDER_PATH));
        static final StreamCodec<RegistryFriendlyByteBuf, Incoming> CODEC = StreamCodec.of(
            (buffer, value) -> buffer.writeBytes(PlayerWire.encode(value.order)),
            buffer -> new Incoming(PlayerWire.order(read(buffer, PlayerWire.ORDER_BYTES))));

        @Override
        public Type<Incoming> type() { return TYPE; }
    }

    private record Application(Applied applied) implements CustomPacketPayload {
        static final Type<Application> TYPE =
            new Type<>(Identifier.fromNamespaceAndPath(PlayerWire.NAMESPACE, PlayerWire.APPLIED_PATH));
        static final StreamCodec<RegistryFriendlyByteBuf, Application> CODEC = StreamCodec.of(
            (buffer, value) -> buffer.writeBytes(PlayerWire.encode(value.applied)),
            buffer -> new Application(PlayerWire.applied(read(buffer, PlayerWire.APPLIED_BYTES))));

        @Override
        public Type<Application> type() { return TYPE; }
    }

    private record Revocation(Revoke revoke) implements CustomPacketPayload {
        static final Type<Revocation> TYPE =
            new Type<>(Identifier.fromNamespaceAndPath(PlayerWire.NAMESPACE, PlayerWire.REVOKE_PATH));
        static final StreamCodec<RegistryFriendlyByteBuf, Revocation> CODEC = StreamCodec.of(
            (buffer, value) -> buffer.writeBytes(PlayerWire.encode(value.revoke)),
            buffer -> new Revocation(PlayerWire.revoke(read(buffer, PlayerWire.REVOKE_BYTES))));

        @Override
        public Type<Revocation> type() { return TYPE; }
    }

    private int serverPort;
    private PlanarControls controls;
    private Settings settings;
    private LocalPlayer attached;
    private ClientInput manual;
    private PlayerInputPort port;
    private Revision owner;
    private Order active;
    private long tick;
    private long sequence;
    private int steps;
    private boolean invalidated;
    private boolean dropAdvance;
    private double startX;
    private double startY;
    private double startZ;

    @Override
    public void onInitializeClient() {
        var nativePath = System.getProperty("rgn.minecraft.player.native");
        if (nativePath == null) {
            return;
        }
        dropAdvance = Boolean.getBoolean("rgn.minecraft.player.drop-advance");
        serverPort = Integer.getInteger("rgn.minecraft.player.server-port", 0);
        if (serverPort <= 0 || serverPort > 65535) {
            throw new IllegalArgumentException("The local fixture port is required");
        }
        settings = new Settings(new Vec3(0, 1, 0),
            Double.parseDouble(System.getProperty("rgn.minecraft.player.planar")),
            Double.parseDouble(System.getProperty("rgn.minecraft.player.tie")), true);
        try {
            controls = PlanarControls.load(Path.of(nativePath));
        } catch (IOException error) {
            throw new IllegalStateException("Cannot load the local fixture controller", error);
        }
        PayloadTypeRegistry.clientboundPlay().register(Incoming.TYPE, Incoming.CODEC);
        PayloadTypeRegistry.clientboundPlay().register(Revocation.TYPE, Revocation.CODEC);
        PayloadTypeRegistry.serverboundPlay().register(Application.TYPE, Application.CODEC);
        PayloadTypeRegistry.serverboundPlay().register(Revocation.TYPE, Revocation.CODEC);
        ClientPlayNetworking.registerGlobalReceiver(Incoming.TYPE,
            (payload, context) -> receive(context.client(), payload.order));
        ClientPlayNetworking.registerGlobalReceiver(Revocation.TYPE,
            (payload, context) -> revoke(context.client(), payload.revoke));
        ClientPlayConnectionEvents.DISCONNECT.register((listener, client) -> {
            detach();
            invalidated = false;
            sequence = 0;
        });
        ClientTickEvents.START_CLIENT_TICK.register(this::start);
        ClientTickEvents.END_CLIENT_TICK.register(this::end);
    }

    private void receive(Minecraft client, Order order) {
        if (!local(client) || invalidated) {
            return;
        }
        if (active != null || order.sequence() != sequence + 1
            || (owner != null && !owner.equals(order.owner()))) {
            invalidate();
            return;
        }
        active = order;
        sequence = order.sequence();
        steps = 0;
    }

    private void revoke(Minecraft client, Revoke revoke) {
        var currentOwner = active == null ? owner : active.owner();
        if (local(client) && revoke.owner().equals(currentOwner) && revoke.sequence() == sequence) {
            invalidate();
            if (ClientPlayNetworking.canSend(Revocation.TYPE)) {
                ClientPlayNetworking.send(new Revocation(revoke));
            }
        }
    }

    private void start(Minecraft client) {
        ++tick;
        if (attached != null && (!eligible(client) || client.player != attached || attached.input != port)) {
            invalidate();
        }
        if (active == null || !eligible(client)) {
            return;
        }
        int nextStep = steps + 1;
        var mode = active.modeAt(nextStep);
        if (mode != Mode.observed(client.player.getAbilities().flying)) {
            invalidate();
            return;
        }
        if (port == null) {
            attached = client.player;
            manual = attached.input;
            owner = active.owner();
            port = new PlayerInputPort(manual, controls, settings, () -> view(client));
            if (!port.acquire(owner)) {
                invalidate();
                return;
            }
            attached.input = port;
        }
        if (steps == 0) {
            attached.setYRot(active.yaw());
            attached.setXRot(active.pitch());
        }
        var direction = active.drivesAt(nextStep) ? active.direction() : NEUTRAL;
        if (!port.stage(new Intent(owner, tick, direction, active.jumpsAt(nextStep), mode))) {
            invalidate();
            return;
        }
        startX = attached.getX();
        startY = attached.getY();
        startZ = attached.getZ();
    }

    private void end(Minecraft client) {
        if (active == null || port == null || port.appliedTick() != tick) {
            return;
        }
        var endMode = Mode.observed(attached.getAbilities().flying);
        if (!eligible(client) || client.player != attached || attached.input != port
            || active.endModeAt(steps + 1) != endMode) {
            invalidate();
            return;
        }
        var input = port.keyPresses;
        int actions = PlayerWire.actions(input.forward(), input.backward(), input.left(), input.right(), input.jump(), input.shift());
        var velocity = attached.getDeltaMovement();
        ++steps;
        if (!dropAdvance || !dropsApplication(actions)) {
            ClientPlayNetworking.send(new Application(new Applied(owner, sequence, steps, tick, actions,
                new Vec3(velocity.x, velocity.y, velocity.z),
                new Vec3(attached.getX() - startX, attached.getY() - startY, attached.getZ() - startZ),
                active.modeAt(steps), endMode)));
        }
        if (steps == active.steps()) {
            if (active.release()) {
                var confirmation = new Revoke(owner, sequence);
                detach();
                ClientPlayNetworking.send(new Revocation(confirmation));
            } else {
                active = null;
            }
        }
    }

    private boolean dropsApplication(int actions) {
        return active.mode() == Mode.FLIGHT ? active.release() && steps == active.steps()
            : active.steps() == 1 && actions != 0;
    }

    private View view(Minecraft client) {
        if (!eligible(client) || client.player != attached) {
            return null;
        }
        var forward = attached.getViewVector(1);
        return new View(owner, tick, new Vec3(forward.x, forward.y, forward.z), Mode.observed(attached.getAbilities().flying));
    }

    private boolean eligible(Minecraft client) {
        return local(client) && client.player != null && client.screen == null && client.isWindowActive()
            && ClientPlayNetworking.canSend(Application.TYPE);
    }

    private boolean local(Minecraft client) {
        var connection = client.getConnection();
        return connection != null && connection.getConnection().getRemoteAddress()
            instanceof InetSocketAddress address && address.getPort() == serverPort
            && address.getAddress() != null && address.getAddress().isLoopbackAddress();
    }

    private void invalidate() {
        detach();
        invalidated = true;
    }

    private void detach() {
        if (port != null) {
            port.release(owner);
            if (attached.input == port) {
                attached.input = manual;
            }
        }
        attached = null;
        manual = null;
        port = null;
        owner = null;
        active = null;
    }

    private static byte[] read(RegistryFriendlyByteBuf buffer, int length) {
        if (buffer.readableBytes() != length) {
            throw new IllegalArgumentException("Invalid fixture payload length");
        }
        var bytes = new byte[length];
        buffer.readBytes(bytes);
        return bytes;
    }
}

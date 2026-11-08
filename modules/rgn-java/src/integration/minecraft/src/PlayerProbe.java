// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import java.util.OptionalDouble;
import java.util.logging.Level;
import com.destroystokyo.paper.event.server.ServerTickEndEvent;
import io.papermc.paper.event.packet.ClientTickEndEvent;
import org.bukkit.Bukkit;
import org.bukkit.World;
import org.bukkit.entity.Player;
import org.bukkit.event.EventHandler;
import org.bukkit.event.EventPriority;
import org.bukkit.event.Listener;
import org.bukkit.event.player.PlayerQuitEvent;
import org.bukkit.event.player.PlayerTeleportEvent;
import org.bukkit.event.player.PlayerVelocityEvent;
import org.bukkit.plugin.java.JavaPlugin;
import org.bukkit.plugin.messaging.PluginMessageListener;
import rgn.GroundPlanner.PlanningException;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Revision;
import rgn.GroundRequest.Vec3;
import rgn.minecraft.probe.PlayerWindow.Reading;
import rgn.minecraft.probe.PlayerWindow.Sample;
import rgn.minecraft.probe.NativePlayerFlight.Scenario;
import rgn.minecraft.probe.NativePlayerFlight.Refusal;
import rgn.minecraft.probe.NativePlayerStep.StepScenario;
import rgn.minecraft.probe.PlayerModeProbe.ModeScenario;
import rgn.minecraft.transport.PlayerWire;
import rgn.minecraft.transport.PlayerWire.Mode;
import rgn.minecraft.transport.PlayerWire.Order;
import rgn.minecraft.transport.PlayerWire.Revoke;

/** Paper endpoint for a single local probe player. Only the client drives the body. */
final class PlayerProbe implements Listener, PluginMessageListener {
    private enum NativeCase { PHASE, BLOCKED, LOST }

    private enum Step {
        FORWARD(new Vec3(1, 0, 0), -90, PlayerWire.FORWARD),
        LATERAL(new Vec3(1, 0, 0), 0, PlayerWire.LEFT),
        DIAGONAL(new Vec3(1, 0, 1), -90, PlayerWire.FORWARD | PlayerWire.RIGHT),
        STOP(new Vec3(0, 0, 0), -90, 0),
        REVOKE(new Vec3(1, 0, 0), -90, PlayerWire.FORWARD);

        final Vec3 direction;
        final float yaw;
        final int actions;

        Step(Vec3 direction, float yaw, int actions) {
            this.direction = direction;
            this.yaw = yaw;
            this.actions = actions;
        }
    }

    private record Settings(String player, int startupTicks, int timeoutTicks,
                            int movementSteps, int stopSteps, int revokeSteps,
                            double distance, double rest, PlayerGroundMotion motion, int surfaceCells) {
        static Settings load() {
            var value = new Settings(System.getProperty("rgn.minecraft.player.name"),
                Integer.getInteger("rgn.minecraft.player.startup", 0),
                Integer.getInteger("rgn.minecraft.player.timeout", 0),
                Integer.getInteger("rgn.minecraft.player.movement", 0),
                Integer.getInteger("rgn.minecraft.player.stop", 0),
                Integer.getInteger("rgn.minecraft.player.revoke", 0),
                Double.parseDouble(System.getProperty("rgn.minecraft.player.distance")),
                Double.parseDouble(System.getProperty("rgn.minecraft.player.rest")),
                new PlayerGroundMotion(Float.parseFloat(System.getProperty("rgn.minecraft.player.drag")),
                    Double.parseDouble(System.getProperty("rgn.minecraft.player.packet-distance")),
                    Double.parseDouble(System.getProperty("rgn.minecraft.player.maximum-step")),
                    Double.parseDouble(System.getProperty("rgn.minecraft.player.numeric-tolerance"))),
                Integer.getInteger("rgn.minecraft.player.surface-cells", 0));
            require(value.player != null && value.player.matches("[A-Za-z0-9_]{1,16}")
                && value.startupTicks > 0 && value.timeoutTicks > 0
                && value.movementSteps >= 2 && value.movementSteps <= PlayerWire.MAXIMUM_STEPS
                && value.stopSteps >= 2 && value.stopSteps <= PlayerWire.MAXIMUM_STEPS
                && value.revokeSteps > value.movementSteps && value.revokeSteps <= PlayerWire.MAXIMUM_STEPS
                && value.timeoutTicks > value.stopSteps
                && value.surfaceCells > 0
                && Double.isFinite(value.distance) && value.distance > 0
                && Double.isFinite(value.rest) && value.rest >= 0, "invalid player probe settings");
            return value;
        }
    }

    private static final Step[] STEPS = Step.values();
    private static final long JUMP_SEQUENCE = 2;
    private final JavaPlugin plugin;
    private final Settings settings;
    private final NativeCase nativeCase;
    private final StepScenario stepScenario;
    private final StepBodyProfile stepProfile;
    private final PlayerJump.Settings jumpSettings;
    private final boolean nativeJumpCase;
    private final int jumpGapColumns;
    private final int jumpReceptionHeight;
    private final boolean unreachableJump;
    private final boolean obstructedJump;
    private final PlayerFlight flight;
    private final PlayerFlight modeFlight;
    private final ModeScenario modeScenario;
    private final Scenario flightScenario;
    private long startTick = -1;
    private long lastObservedTick;
    private Player player;
    private World world;
    private Revision owner;
    private PlayerWindow window;
    private PlayerStop stop;
    private PlayerJump jump;
    private PlayerJumpPrediction.Trace jumpTrace;
    private NativePlayerJump nativeJump;
    private Sample neutralJumpPose;
    private int neutralJumpTicks;
    private NativePlayerPhase nativePhase;
    private NativePlayerStep nativeStep;
    private boolean drivingStep;
    private NativePlayerFlight nativeFlight;
    private PlayerModeProbe modeProbe;
    private Sample flightRest;
    private int flightRestTicks;
    private Sample blockedAt;
    private int blockedClientTicks;
    private int phase;
    private Sample rejectedAt;
    private float rejectedYaw;
    private int rejectedClientTicks;
    private boolean done;

    PlayerProbe(JavaPlugin plugin) {
        this.plugin = plugin;
        require("127.0.0.1".equals(Bukkit.getIp()) && !Bukkit.getOnlineMode(),
            "player probe requires its isolated loopback server");
        settings = Settings.load();
        var selectedCase = System.getProperty("rgn.minecraft.player.native-case");
        nativeCase = selectedCase == null ? null : NativeCase.valueOf(selectedCase);
        var stepCase = System.getProperty("rgn.minecraft.player.native-step");
        stepScenario = stepCase == null ? null : StepScenario.valueOf(stepCase);
        stepProfile = stepScenario != null && stepScenario.profile()
            ? new StepBodyProfile(stepScenario != StepScenario.PROFILE_TALL) : null;
        jumpSettings = Boolean.getBoolean("rgn.minecraft.player.jump") ? PlayerJump.Settings.load(settings.distance) : null;
        nativeJumpCase = Boolean.getBoolean("rgn.minecraft.player.native-jump");
        jumpGapColumns = Integer.getInteger("rgn.minecraft.player.jump-gap-columns", 0);
        jumpReceptionHeight = Integer.getInteger("rgn.minecraft.player.jump-reception-height", 0);
        unreachableJump = Boolean.getBoolean("rgn.minecraft.player.unreachable-jump");
        obstructedJump = Boolean.getBoolean("rgn.minecraft.player.obstructed-jump");
        var flightCase = System.getProperty("rgn.minecraft.player.flight");
        flightScenario = switch (flightCase == null ? "" : flightCase) {
            case "", "normal", "wrong-mode" -> null;
            case "native" -> Scenario.FREE;
            case "blocked" -> Scenario.BLOCKED;
            case "missing" -> Scenario.MISSING;
            case "lost" -> Scenario.LOST;
            case "direct-route" -> Scenario.DIRECT;
            case "detour" -> Scenario.DETOUR;
            case "sealed-route" -> Scenario.SEALED;
            case "missing-route" -> Scenario.ROUTE_MISSING;
            case "lost-route" -> Scenario.ROUTE_LOST;
            case "slab-pass" -> Scenario.SLAB_PASS;
            case "slab-hit" -> Scenario.SLAB_HIT;
            default -> throw new IllegalStateException("Invalid flight probe case");
        };
        flight = flightCase == null ? null : new PlayerFlight(flightCase.equals("wrong-mode"));
        var modeCase = System.getProperty("rgn.minecraft.player.mode-probe");
        modeScenario = modeCase == null ? null : ModeScenario.valueOf(modeCase);
        modeFlight = modeScenario == null ? null : new PlayerFlight(false);
        require(nativeCase == null || jumpSettings == null, "Conflicting player probe cases");
        require(flight == null || nativeCase == null && jumpSettings == null, "Conflicting flight probe case");
        require(stepScenario == null || nativeCase == null && jumpSettings == null && flight == null,
            "Conflicting rising step case");
        require(modeFlight == null || nativeCase == null && jumpSettings == null && flight == null
            && stepScenario == null, "Conflicting mode probe case");
        require((!nativeJumpCase || jumpSettings != null) && (!obstructedJump || nativeJumpCase), "Invalid jump probe case");
        require(jumpGapColumns >= 0 && (jumpGapColumns == 0 || nativeJumpCase)
            && (jumpReceptionHeight == 0 || jumpGapColumns > 0)
            && (!unreachableJump || (jumpGapColumns > 0 && !obstructedJump && jumpReceptionHeight == 0)),
            "Invalid jump gap case");
        require(jumpSettings == null || Math.IEEEremainder(jumpSettings.yaw() + 90.0, 360) == 0,
            "The jump forecast requires the fixture view along positive X");
        var messenger = plugin.getServer().getMessenger();
        messenger.registerOutgoingPluginChannel(plugin, PlayerWire.ORDER_CHANNEL);
        messenger.registerOutgoingPluginChannel(plugin, PlayerWire.REVOKE_CHANNEL);
        messenger.registerIncomingPluginChannel(plugin, PlayerWire.APPLIED_CHANNEL, this);
        messenger.registerIncomingPluginChannel(plugin, PlayerWire.REVOKE_CHANNEL, this);
        plugin.getServer().getPluginManager().registerEvents(this, plugin);
        plugin.getLogger().info("RGN_PLAYER_CHANNELS_READY");
    }

    @Override
    public void onPluginMessageReceived(String channel, Player sender, byte[] message) {
        if (done || !sender.equals(player)) {
            return;
        }
        try {
            require(Bukkit.isPrimaryThread() && window != null, "unexpected application");
            if (PlayerWire.REVOKE_CHANNEL.equals(channel)) {
                var confirmation = PlayerWire.revoke(message);
                if (modeScenario == ModeScenario.LOST && stop == null) {
                    var sample = observe(lastObservedTick + 1);
                    modeProbe.loseFinal(confirmation, sample, window.appliedSteps());
                    stop = new PlayerStop(sample, confirmation, settings.timeoutTicks, settings.stopSteps,
                        settings.motion.packetDistance());
                }
                if (flightScenario != null && flightScenario.lost() && stop == null) {
                    nativeFlight.loseFinalApplication(confirmation);
                    var sample = observe(lastObservedTick + 1);
                    stop = new PlayerStop(sample, confirmation, settings.timeoutTicks,
                        flight.quietTicks(), settings.motion.packetDistance(), Mode.FLIGHT);
                }
                require(stop != null, "unsolicited player authority release");
                stop.confirmRelease(confirmation);
                return;
            }
            require(PlayerWire.APPLIED_CHANNEL.equals(channel), "unexpected player channel");
            var input = player.getCurrentInput();
            int actions = PlayerWire.actions(input.isForward(), input.isBackward(),
                input.isLeft(), input.isRight(), input.isJump(), input.isSneak());
            var application = PlayerWire.applied(message);
            var reading = readApplication(lastObservedTick + 1);
            window.accept(application, actions, reading);
            if (modeProbe != null) {
                modeProbe.accept(application, reading);
                if (modeProbe.resting() && window.allApplied()) {
                    require(modeScenario != ModeScenario.LOST, "Expected the final mode application to be lost");
                    stop = new PlayerStop(reading.sample(), modeProbe.release(),
                        settings.timeoutTicks, settings.stopSteps, settings.motion.packetDistance());
                }
                return;
            }
            if (drivingStep) {
                nativeStep.compare(application, reading);
                if (window.allApplied()) {
                    stop = new PlayerStop(reading.sample(), nativeStep.release(), settings.timeoutTicks,
                        settings.stopSteps, settings.motion.packetDistance());
                }
            } else if (nativeStep != null) {
                nativeStep.observeArming(reading);
            }
            if (nativeFlight != null) {
                nativeFlight.compare(application, reading);
                if (nativeFlight.advancing() && nativeFlight.finalLeg() && window.allApplied()) {
                    require(!flightScenario.lost(), "Expected the final flight application to be lost");
                    stop = new PlayerStop(reading.sample(), new Revoke(owner, application.sequence()),
                        settings.timeoutTicks, flight.quietTicks(), settings.motion.packetDistance(), Mode.FLIGHT);
                }
            }
            if (jump != null) {
                jump.compare(jumpTrace, application, reading.sample(), jumpSupport(reading.sample()),
                    settings.motion.positionUncertainty());
                if (nativeJump != null) {
                    if (window.allApplied()) {
                        stop = new PlayerStop(reading.sample(), nativeJump.release(), settings.timeoutTicks,
                            settings.stopSteps, settings.motion.packetDistance());
                    }
                }
            }
            if (nativePhase != null) {
                if (nativePhase.advancing()) {
                    releaseForStop(reading.sample(), nativePhase.advance(application, reading));
                } else {
                    nativePhase.observeArming(reading);
                }
            }
        } catch (RuntimeException error) {
            fail(error);
        }
    }

    @SuppressWarnings("deprecation") // The vanilla flag is compared against geometry for diagnosis.
    private Reading readApplication(long tick) {
        var sample = observe(tick);
        var velocity = player.getVelocity();
        return new Reading(sample, new Vec3(velocity.getX(), velocity.getY(), velocity.getZ()),
            player.isOnGround(), jump != null || flight != null || stepScenario != null || modeFlight != null
                ? OptionalDouble.empty()
                : PlayerGroundSurface.slipperiness(player, settings.motion.maximumStep(),
                settings.surfaceCells));
    }

    @EventHandler
    @SuppressWarnings("deprecation") // The vanilla flag corroborates the flat geometry at arming.
    public void clientTick(ClientTickEndEvent event) {
        if (!done && stepProfile != null) {
            stepProfile.clientTick(event.getPlayer());
        }
        if (done || !event.getPlayer().equals(player)) {
            return;
        }
        if (rejectedAt != null) {
            if (!neutral()) {
                fail(new IllegalStateException("A refused flight order changed the player's input"));
                return;
            }
            ++rejectedClientTicks;
        } else if (jump != null) {
            try {
                var location = player.getLocation();
                var sample = observe(lastObservedTick + 1);
                jump.observe(sample, jumpSupport(sample) != 0, location.getYaw(), location.getPitch());
            } catch (RuntimeException error) {
                fail(error);
            }
        } else if (blockedAt != null && blockedClientTicks < settings.stopSteps && neutral()) {
            ++blockedClientTicks;
        } else if (nativeJumpCase && window == null) {
            var location = player.getLocation();
            var position = new Vec3(location.getX(), location.getY(), location.getZ());
            if (neutral() && supported(player) && player.isOnGround()) {
                neutralJumpTicks = neutralJumpPose != null && neutralJumpPose.position().equals(position)
                    ? Math.min(settings.stopSteps, neutralJumpTicks + 1) : 1;
                neutralJumpPose = new Sample(lastObservedTick + 1, position);
            } else {
                neutralJumpPose = null;
                neutralJumpTicks = 0;
            }
        } else if (nativePhase != null && stop != null && stop.released()) {
            nativePhase.clientTick(neutral());
        }
    }

    @EventHandler
    public void quit(PlayerQuitEvent event) {
        if (!done && event.getPlayer().equals(player)) {
            fail(new IllegalStateException("Player disconnected with physical result unresolved"));
        }
    }

    @EventHandler(priority = EventPriority.MONITOR, ignoreCancelled = true)
    public void teleport(PlayerTeleportEvent event) {
        if (!done && event.getPlayer().equals(player)) {
            fail(new IllegalStateException("Player teleported during a physical observation"));
        }
    }

    @EventHandler(priority = EventPriority.MONITOR, ignoreCancelled = true)
    public void externalVelocity(PlayerVelocityEvent event) {
        if (!done && event.getPlayer().equals(player)) {
            fail(new IllegalStateException("Player received an external velocity during a physical observation"));
        }
    }

    @EventHandler
    public void end(ServerTickEndEvent event) {
        if (done) {
            return;
        }
        try {
            long tick = event.getTickNumber();
            lastObservedTick = tick;
            if (startTick < 0) {
                startTick = tick;
            }
            if (player == null) {
                require(tick - startTick <= settings.startupTicks, "player did not become ready");
                var candidate = Bukkit.getPlayerExact(settings.player);
                if (candidate == null || Bukkit.getOnlinePlayers().size() != 1
                    || !candidate.getListeningPluginChannels().contains(PlayerWire.ORDER_CHANNEL)
                    || !candidate.getListeningPluginChannels().contains(PlayerWire.REVOKE_CHANNEL)) {
                    return;
                }
                if (flight == null ? !supported(candidate) : !flight.arm(candidate, tick)) {
                    return;
                }
                if (stepScenario != null) {
                    if (stepProfile != null && !stepProfile.prepare(candidate)) {
                        return;
                    }
                    NativePlayerStep.place(candidate, stepScenario, PlayerGroundMotion.Drive.load(), settings.motion,
                        Double.parseDouble(System.getProperty("rgn.minecraft.player.step-edge-fraction")),
                        stepProfile == null ? 0 : stepProfile.ceiling());
                }
                if (modeFlight != null && modeScenario != ModeScenario.NO_CAPABILITY) {
                    modeFlight.configure(candidate);
                }
                if (modeScenario == ModeScenario.CEILING) {
                    var box = candidate.getBoundingBox();
                    var terrain = candidate.getWorld();
                    int x = (int) Math.floor(box.getCenterX()), z = (int) Math.floor(box.getCenterZ());
                    int floor = (int) Math.floor(Math.nextDown(box.getMinY()));
                    var roof = terrain.getBlockAt(x, (int) Math.ceil(box.getMaxY()), z);
                    require(roof.getType().isAir(), "Mode fixture needs a clear departure cell above the player");
                    roof.setType(terrain.getBlockAt(x, floor, z).getType(), false);
                }
                player = candidate;
                world = player.getWorld();
                owner = new Revision(player.getEntityId(), Math.max(1, tick));
                if (nativeCase != null) {
                    prepareNative(tick);
                }
            }
            var sample = observe(tick);
            if (blockedAt != null) {
                observeBlocked(sample);
                return;
            }
            if (modeFlight != null) {
                observeMode(sample);
                return;
            }
            if (flightScenario != null) {
                observeNativeFlight(sample);
                return;
            }
            if (flight != null) {
                observeFlight(sample);
                return;
            }
            if (nativePhase != null) {
                observeNative(sample);
                return;
            }
            if (stepScenario != null) {
                observeStep(sample);
                return;
            }
            if (jumpSettings != null) {
                observeJump(sample);
                return;
            }
            if (stop != null) {
                require(!window.allApplied(), "movement order ran to completion after revocation");
                if (stop.observe(sample, neutral())) {
                    advance(STEPS[phase], stop.quietTicks(), stop.start(), sample);
                }
                return;
            }
            if (window == null) {
                issue(sample);
                return;
            }
            require(!window.expired(tick), "application or physical observation timed out");
            window.observe(sample);
            if (STEPS[phase] == Step.REVOKE) {
                require(!window.allApplied(), "movement ended before revocation could be exercised");
                if (window.observations() >= 2
                    && window.observed().position().x() - window.start().position().x() >= settings.distance) {
                    var revoke = new Revoke(owner, phase + 1);
                    stop = new PlayerStop(sample, revoke, settings.timeoutTicks, settings.stopSteps, settings.rest);
                    player.sendPluginMessage(plugin, PlayerWire.REVOKE_CHANNEL,
                        PlayerWire.encode(revoke));
                }
                return;
            }
            if (window.complete()) {
                finish();
                window = null;
            }
        } catch (RuntimeException error) {
            fail(error);
        }
    }

    private void observeFlight(Sample sample) {
        if (rejectedAt != null) {
            observeFlightRefusal(sample, flight.wrongMode() ? "mode" : "stale");
            return;
        }
        if (flight.wrongMode()) {
            refuseFlight(flight.wrongOrder(owner, settings.movementSteps), sample);
            return;
        }
        var step = flight.step(phase);
        if (stop != null) {
            require(!window.allApplied(), "flight order ran to completion after revocation");
            if (stop.observe(sample, neutral())) {
                logFlight(step, window.observed(), " quiet=" + stop.quietTicks());
                window = null;
                refuseFlight(flight.order(owner, phase, settings.movementSteps, settings.revokeSteps), sample);
            }
            return;
        }
        if (window == null) {
            send(flight.order(owner, phase, settings.movementSteps, settings.revokeSteps), step.actions, sample);
            return;
        }
        require(!window.expired(sample.tick()), "flight application or observation timed out");
        window.observe(sample);
        if (step == PlayerFlight.Step.REVOKE) {
            require(!window.allApplied(), "flight ended before revocation could be exercised");
            if (window.observations() >= 3
                && window.observed().position().y() - window.start().position().y() <= -settings.distance) {
                var revoke = new Revoke(owner, phase + 1);
                stop = new PlayerStop(sample, revoke, settings.timeoutTicks, flight.quietTicks(),
                    settings.motion.packetDistance(), Mode.FLIGHT);
                player.sendPluginMessage(plugin, PlayerWire.REVOKE_CHANNEL, PlayerWire.encode(revoke));
            }
        } else if (window.complete()) {
            logFlight(step, window.observed(), "");
            ++phase;
            window = null;
        }
    }

    private void observeMode(Sample sample) {
        if (modeProbe == null) {
            if (modeScenario == ModeScenario.NO_CAPABILITY) {
                require(!player.getAllowFlight(), "Expected a player without flight capability");
                blockedAt = sample;
                return;
            }
            try {
                modeProbe = new PlayerModeProbe(player, owner, sample, modeFlight, settings.motion,
                    settings.stopSteps, settings.surfaceCells);
                require(modeScenario != ModeScenario.CEILING, "Native mode sequence unexpectedly accepted the ceiling");
            } catch (PlanningException error) {
                if (modeScenario != ModeScenario.CEILING || error.report().status() != Status.COLLISION) {
                    throw error;
                }
                blockedAt = sample;
                return;
            }
            send(modeProbe.begin(), 0, sample);
            return;
        }
        modeProbe.verify(sample);
        if (stop != null) {
            if (sample.tick() > stop.start().tick() && stop.observe(sample, neutral())) {
                var evidence = modeScenario == ModeScenario.LOST
                    ? "RGN_PLAYER_MODE_LOST sequence=" + modeProbe.completeUnknown(sample)
                    : "RGN_PLAYER_MODE_ROUND_TRIP" + modeProbe.result(sample);
                plugin.getLogger().info(evidence + " quiet=" + stop.quietTicks());
                finishProbe();
            }
            return;
        }
        require(!window.expired(sample.tick()), "The mode probe lost its observed input");
        window.observe(sample);
        if (window.complete()) {
            send(modeProbe.next(window, sample), modeProbe.expectedActions(), sample);
        }
    }

    private void logFlight(PlayerFlight.Step step, Sample sample, String suffix) {
        require(window.observations() >= 2, "too few independent Paper flight observations");
        plugin.getLogger().info("RGN_PLAYER_FLIGHT_" + step + " samples=" + window.observations()
            + " clientTicks=" + window.appliedSteps() + " serverTicks=" + (sample.tick() - window.start().tick())
            + flight.confirm(step, window, sample, settings.distance, settings.rest, settings.motion.positionUncertainty())
            + suffix);
    }

    private void refuseFlight(Order order, Sample sample) {
        markFlightRefusal(sample);
        player.sendPluginMessage(plugin, PlayerWire.ORDER_CHANNEL, PlayerWire.encode(order));
    }

    private void markFlightRefusal(Sample sample) {
        rejectedAt = sample;
        rejectedYaw = player.getLocation().getYaw();
    }

    private void observeFlightRefusal(Sample sample, String reason) {
        require(sample.tick() - rejectedAt.tick() <= settings.timeoutTicks && neutral()
            && player.getLocation().getYaw() == rejectedYaw
            && TickJourney.length(TickJourney.subtract(sample.position(), rejectedAt.position()))
                <= settings.motion.positionUncertainty(), "refused flight order affected the player or timed out");
        if (rejectedClientTicks >= flight.quietTicks() && sample.tick() - rejectedAt.tick() >= flight.quietTicks()) {
            plugin.getLogger().info("RGN_PLAYER_FLIGHT_REFUSED reason=" + reason
                + " clientTicks=" + rejectedClientTicks + " serverTicks=" + (sample.tick() - rejectedAt.tick()));
            finishProbe();
        }
    }

    private void observeNativeFlight(Sample sample) {
        if (rejectedAt != null) {
            String reason = switch (flightScenario.refusal()) {
                case COLLISION -> flightScenario.partial() ? "slab" : "collision";
                case NO_PATH -> "sealed";
                default -> "missing";
            };
            observeFlightRefusal(sample, reason);
            return;
        }
        require(!player.isSprinting() && !player.isSwimming() && player.getActivePotionEffects().isEmpty(),
            "Flight body does not match the predicted profile");
        if (nativeFlight == null) {
            armNativeFlight(sample);
            return;
        }
        nativeFlight.verifyWorld(sample);
        require(!window.expired(sample.tick()) || stop != null, "Flight application or observation timed out");
        if (stop != null) {
            if (sample.tick() > stop.start().tick() && stop.observe(sample, neutral())) {
                var prefix = flightScenario.searched() ? "RGN_PLAYER_NATIVE_ROUTE"
                    : flightScenario.partial() ? "RGN_PLAYER_SLAB_FLIGHT" : "RGN_PLAYER_NATIVE_FLIGHT";
                var evidence = flightScenario.lost() ? prefix + "_LOST" + nativeFlight.completeUnknown(sample)
                    : prefix + (flightScenario.searched()
                        ? " phases=" + nativeFlight.phases() + " rise=" + nativeFlight.rise() : "")
                        + nativeFlight.complete(sample);
                plugin.getLogger().info(evidence + " quiet=" + stop.quietTicks());
                finishProbe();
            }
            return;
        }
        window.observe(sample);
        if (window.complete()) {
            require(window.observations() >= 2 && neutral(), "Flight begin requires independently observed rest");
            if (nativeFlight.advancing()) {
                armFlightWindow(nativeFlight.transition(sample), sample);
            } else {
                long sequence = nativeFlight.advance(sample);
                var leg = nativeFlight.leg();
                send(flight.nativeOrder(owner, sequence, leg.direction(), settings.movementSteps,
                    nativeFlight.duration(), nativeFlight.finalLeg()), leg.actions(), sample);
            }
        }
    }

    private void armNativeFlight(Sample sample) {
        if (flightRest != null && flightRest.position().equals(sample.position()) && neutral()) {
            ++flightRestTicks;
        } else {
            flightRestTicks = 0;
        }
        flightRest = sample;
        require(sample.tick() - owner.revision() <= settings.timeoutTicks, "Could not observe initial flight rest");
        if (flightRestTicks < flight.quietTicks()) {
            return;
        }
        int duration = Math.addExact(settings.movementSteps, flight.neutralSteps());
        require(duration < settings.timeoutTicks, "Flight duration exceeds the application deadline");
        try {
            nativeFlight = new NativePlayerFlight(player, owner, sample.position(), flight.prediction(settings.motion.drag()),
                settings.movementSteps, duration, flightScenario, settings.motion);
        } catch (Refusal error) {
            if (error.status == flightScenario.refusal()) {
                markFlightRefusal(sample);
                return;
            }
            throw error;
        }
        armFlightWindow(nativeFlight.begin(), sample);
    }

    private void armFlightWindow(long sequence, Sample sample) {
        send(flight.nativeOrder(owner, sequence, Fixture.ZERO, 0, flight.quietTicks(), false), 0, sample);
    }

    private void prepareNative(long tick) {
        var reading = readApplication(tick);
        if (nativeCase == NativeCase.BLOCKED) {
            var body = player.getBoundingBox();
            int x = (int) Math.ceil(body.getMaxX());
            int y = (int) Math.floor(body.getMinY());
            int z = (int) Math.floor(body.getCenterZ());
            require(world.isChunkLoaded(x >> 4, z >> 4), "The fixture wall requires a loaded chunk");
            var wall = world.getBlockAt(x, y, z);
            require(wall.getType().isAir(), "The fixture wall requires a clear starting volume");
            wall.setType(world.getBlockAt(x, y - 1, z).getType(), false);
        }
        try {
            nativePhase = new NativePlayerPhase(player, reading, owner, settings.motion,
                PlayerGroundMotion.Drive.load(),
                Double.parseDouble(System.getProperty("rgn.minecraft.player.acceleration-limit")),
                settings.stopSteps);
            require(nativeCase != NativeCase.BLOCKED, "The native plan unexpectedly accepted the fixture wall");
        } catch (PlanningException error) {
            if (nativeCase != NativeCase.BLOCKED || error.report().status() != Status.COLLISION) {
                throw error;
            }
            blockedAt = reading.sample();
        }
    }

    private void observeBlocked(Sample sample) {
        require(window == null && sample.position().equals(blockedAt.position()) && neutral(),
            "Player moved after native refusal");
        require(stepScenario == null && modeScenario == null || supported(player),
            "Player lost the departure support after refusal");
        require(sample.tick() - blockedAt.tick() <= settings.timeoutTicks, "No live client after native refusal");
        if (blockedClientTicks >= settings.stopSteps && sample.tick() - blockedAt.tick() >= settings.stopSteps) {
            String event = stepProfile != null
                ? "RGN_PLAYER_STEP_PROFILE_BLOCKED reason="
                    + (stepScenario == StepScenario.PROFILE_CHANGED ? "BODY_CHANGED" : "COLLISION")
                    + stepProfile.evidence(player)
                : modeScenario != null
                ? "RGN_PLAYER_MODE_BLOCKED reason=" + (modeScenario == ModeScenario.CEILING ? "COLLISION" : "NO_CAPABILITY")
                : stepScenario != null ? "RGN_PLAYER_NATIVE_STEP_BLOCKED status=" + stepScenario.status
                : jumpReceptionHeight != 0 ? "RGN_PLAYER_NATIVE_HEIGHT_BLOCKED"
                : jumpGapColumns > 0
                    ? "RGN_PLAYER_NATIVE_GAP_BLOCKED reason=" + (unreachableJump ? "unreachable" : "collision")
                : obstructedJump ? "RGN_PLAYER_NATIVE_JUMP_BLOCKED" : "RGN_PLAYER_NATIVE_BLOCKED";
            plugin.getLogger().info(event + " clientTicks=" + blockedClientTicks
                + " serverTicks=" + (sample.tick() - blockedAt.tick()));
            finishProbe();
        }
    }

    private void releaseForStop(Sample sample, Revoke revoke) {
        stop = new PlayerStop(sample, revoke, settings.timeoutTicks, settings.stopSteps,
            settings.motion.packetDistance());
        player.sendPluginMessage(plugin, PlayerWire.REVOKE_CHANNEL, PlayerWire.encode(revoke));
    }

    private void observeNative(Sample sample) {
        if (stop != null) {
            nativePhase.observeBrake(sample);
            if (sample.tick() > stop.start().tick() && stop.observe(sample, neutral()) && nativePhase.resting()) {
                finishNative(sample);
            }
            return;
        }
        if (window == null) {
            send(nativePhase.begin(), 0, sample);
            return;
        }
        if (nativeCase == NativeCase.LOST && window.expired(sample.tick()) && nativePhase.advancing()) {
            releaseForStop(sample, nativePhase.loseAdvance(sample));
            return;
        }
        require(!window.expired(sample.tick()), "Native command lost its physical observation");
        window.observe(sample);
        if (window.complete()) {
            require(window.observations() >= 2 && neutral(), "Native admission needs observed rest");
            send(nativePhase.drive(window.latestReading(), sample), PlayerWire.FORWARD, sample);
        }
    }

    private void observeStep(Sample sample) {
        if (window == null) {
            if (nativeStep == null) {
                try {
                    nativeStep = new NativePlayerStep(player, owner, sample, settings.motion,
                        PlayerGroundMotion.Drive.load(), settings.stopSteps);
                    require(stepScenario.status == Status.READY, "Native step unexpectedly passed " + stepScenario);
                } catch (PlanningException error) {
                    if (stepScenario.status == Status.READY || stepScenario.status != error.report().status()) {
                        throw error;
                    }
                    blockedAt = sample;
                    return;
                }
            }
            if (stepScenario == StepScenario.PROFILE_CHANGED) {
                require(sample.tick() - owner.revision() <= settings.timeoutTicks && neutral(),
                    "No neutral observation while changing the body profile");
                if (!stepProfile.enlarge(player)) {
                    return;
                }
                nativeStep.rejectChangedBody(sample);
                blockedAt = sample;
                return;
            }
            send(nativeStep.begin(settings.stopSteps), 0, sample);
            return;
        }
        if (stop != null) {
            if (sample.tick() > stop.start().tick() && stop.observe(sample, neutral())) {
                long work = nativeStep.complete(sample);
                String event = stepProfile == null ? "RGN_PLAYER_NATIVE_STEP surface=" + stepScenario
                    : "RGN_PLAYER_STEP_PROFILE_READY" + stepProfile.evidence(player);
                plugin.getLogger().info(event + " rise=" + nativeStep.rise() + " limit=" + nativeStep.maximumRise()
                    + " compared=" + nativeStep.compared() + " deferred=" + nativeStep.deferred()
                    + " quiet=" + stop.quietTicks() + " work=" + work);
                finishProbe();
            }
            return;
        }
        require(!window.expired(sample.tick()), "Step command lost its physical observation");
        window.observe(sample);
        if (!drivingStep && window.complete()) {
            require(window.observations() >= 2 && neutral(), "Step admission needs observed rest");
            drivingStep = true;
            send(nativeStep.drive(sample), PlayerWire.FORWARD, sample);
        }
    }

    private void finishNative(Sample sample) {
        if (nativeCase == NativeCase.LOST) {
            var result = nativePhase.completeUnknown(sample);
            plugin.getLogger().info("RGN_PLAYER_NATIVE_LOST sequence=" + result.sequence()
                + " dx=" + result.dx() + " quiet=" + stop.quietTicks());
        } else {
            var result = nativePhase.complete(sample);
            plugin.getLogger().info("RGN_PLAYER_NATIVE_PHASE work=" + result.work() + " dx="
                + result.dx() + " vx=" + result.velocity() + " brakeDx="
                + (sample.position().x() - stop.start().position().x()) + " quiet=" + stop.quietTicks());
        }
        finishProbe();
    }

    private void observeJump(Sample sample) {
        if (jump == null) {
            if (window == null) {
                beginJump(sample);
                return;
            }
            require(supported(player) && neutral(), "Jump fixture requires an observed departure support");
            require(!window.expired(sample.tick()), "Jump arming did not receive neutral input");
            require(window.start().position().equals(sample.position()), "Player moved during jump arming");
            window.observe(sample);
            if (!window.complete()) {
                return;
            }
            require(window.observations() >= 2 && window.latestReading().clientGroundFlag()
                && window.latestReading().sample().position().equals(sample.position()),
                "Jump arming requires consecutive support observations at rest");
            if (nativeJump != null) {
                jump = new PlayerJump(sample, nativeJump.look(), jumpTrace.steps().getLast().terminal().position().y());
                send(jump.order(owner, nativeJump.advance(sample), jumpTrace.steps().size()), PlayerWire.FORWARD, sample);
            } else {
                jumpTrace = forecast(sample, jumpSettings.steps());
                jump = new PlayerJump(sample, jumpSettings);
                send(jump.order(owner, JUMP_SEQUENCE), PlayerWire.FORWARD, sample);
            }
            return;
        }
        if (stop != null) {
            if (sample.tick() <= stop.start().tick()) {
                return;
            }
            long support = jumpSupport(sample);
            boolean terminal = nativeJump == null || jump.observeRest(jumpTrace, sample, support,
                settings.motion.positionUncertainty());
            if (stop.observe(sample, neutral() && terminal)) {
                require(support != 0, "Player did not stop on the landing support");
                verifyJumpReception();
                String event = jumpReceptionHeight != 0 ? "RGN_PLAYER_NATIVE_HEIGHT"
                    : jumpGapColumns > 0 ? "RGN_PLAYER_NATIVE_GAP"
                    : nativeJump == null ? "RGN_PLAYER_JUMP" : "RGN_PLAYER_NATIVE_JUMP";
                String nativeEvidence = nativeJump == null ? "" : " deferredTicks=" + jump.deferredTicks()
                    + " work=" + nativeJump.complete(sample, jump.comparedTicks());
                if (jumpGapColumns > 0) {
                    nativeEvidence += " departure=" + jumpTrace.initial().support().orElseThrow() + " reception=" + support;
                }
                if (jumpReceptionHeight != 0) {
                    nativeEvidence += " dy=" + (sample.position().y() - jumpTrace.initial().position().y());
                }
                plugin.getLogger().info(event + " lookTicks=" + jump.lookTicks()
                    + " airTicks=" + jump.airTicks() + " rise=" + jump.rise()
                    + " dx=" + jump.landingTravel() + " quiet=" + stop.quietTicks()
                    + " predictedTicks=" + jump.comparedTicks() + " positionError=" + jump.positionError()
                    + " velocityError=" + jump.velocityError() + nativeEvidence);
                finishProbe();
            }
            return;
        }
        require(!window.expired(sample.tick()), "Jump application or landing was not observed");
        window.observe(sample);
        if (nativeJump == null && window.complete() && jump.landed()) {
            releaseForStop(sample, new Revoke(owner, JUMP_SEQUENCE));
        }
    }

    private void beginJump(Sample sample) {
        if (!nativeJumpCase) {
            require(supported(player) && neutral(), "Jump fixture requires an observed departure support");
            send(new Order(owner, 1, settings.stopSteps, new Vec3(0, 0, 0),
                jumpSettings.yaw(), jumpSettings.pitch(), 0), 0, sample);
            return;
        }
        require(sample.tick() - owner.revision() <= settings.startupTicks, "No settled client for native jump preparation");
        if (neutralJumpTicks < settings.stopSteps || !neutralJumpPose.position().equals(sample.position())) {
            return;
        }
        int total = Math.addExact(jumpSettings.steps(), settings.stopSteps);
        double tolerance = settings.motion.positionUncertainty();
        var prediction = PlayerJumpPrediction.forPlayer(player, sample.position(), settings.motion, settings.surfaceCells);
        // Only a trace with every required coplanar support is admissible.
        // Such a trace shares its kinematics with this uniform-floor envelope.
        var envelope = prediction.trace(sample.position(), jumpSettings.jumpStep(), jumpSettings.steps(), total);
        var scene = new PlayerJumpTerrain.Scene(Integer.getInteger("rgn.minecraft.player.jump-gap-offset", 0),
            jumpGapColumns, jumpReceptionHeight, obstructedJump,
            Double.parseDouble(System.getProperty("rgn.minecraft.player.jump-forward-margin", "0")));
        var terrain = PlayerJumpTerrain.capture(player, envelope, tolerance, scene,
            Integer.getInteger("rgn.minecraft.player.maximum-phase-cells", 0));
        try {
            jumpTrace = jumpReceptionHeight == 0
                ? prediction.trace(sample.position(), jumpSettings.jumpStep(), jumpSettings.steps(), total, terrain::supportAt)
                : prediction.trace(sample.position(), jumpSettings.jumpStep(), jumpSettings.steps(), total, terrain);
            require(!unreachableJump, "The wide gap unexpectedly had a reachable reception");
            if (jumpGapColumns > 0) {
                require(!jumpTrace.initial().support().equals(jumpTrace.steps().getLast().terminal().support()),
                    "The gap did not separate the two supports");
            }
            require(jumpTrace.steps().getLast().terminal().position().y() == sample.position().y() + jumpReceptionHeight,
                "The jump did not reach its declared reception height");
            nativeJump = new NativePlayerJump(player, owner, terrain, jumpTrace, jumpSettings, tolerance);
        } catch (PlayerJumpPrediction.Refusal error) {
            if (!obstructedJump || jumpReceptionHeight == 0 || error.status() != Status.COLLISION
                || error.tick() <= jumpSettings.jumpStep()) {
                throw error;
            }
            blockedAt = sample;
            return;
        } catch (PlayerJumpPrediction.Unreachable error) {
            if (!unreachableJump || error.tick() != envelope.landingTick()) {
                throw error;
            }
            blockedAt = sample;
            return;
        } catch (PlanningException error) {
            if (!obstructedJump || error.report().status() != Status.COLLISION) {
                throw error;
            }
            blockedAt = sample;
            return;
        }
        require(!obstructedJump, "The native jump unexpectedly accepted the reception obstruction");
        send(nativeJump.begin(settings.stopSteps), 0, sample);
    }

    private PlayerJumpPrediction.Trace forecast(Sample sample, int total) {
        return PlayerJumpPrediction.capture(player, sample.position(), settings.motion,
            settings.surfaceCells, jumpSettings.jumpStep(), jumpSettings.steps(), total);
    }

    private long jumpSupport(Sample sample) {
        return nativeJump == null ? (supported(player) ? Terrain.SUPPORT : 0) : nativeJump.support(sample);
    }

    private void verifyJumpReception() {
        require(jump.landed() && jump.comparedTicks() == jumpTrace.steps().size()
            && jumpTrace.landingTick() == jumpSettings.jumpStep() + jump.airTicks(),
            "Jump forecast was not corroborated through reception");
    }

    private boolean neutral() {
        var input = player.getCurrentInput();
        return PlayerWire.actions(input.isForward(), input.isBackward(), input.isLeft(), input.isRight(), input.isJump()) == 0
            && !input.isSneak() && !input.isSprint();
    }

    private Sample observe(long tick) {
        require(Bukkit.getOnlinePlayers().size() == 1 && player.isOnline() && player.isValid()
            && world.equals(player.getWorld()) && !player.isInsideVehicle()
            && (modeFlight != null || (flight == null
                ? !player.isFlying() && (jump != null || stepScenario != null || supported(player)) : flight.active(player))),
            "Player lost its physical observation");
        var location = player.getLocation();
        return new Sample(tick, new Vec3(location.getX(), location.getY(), location.getZ()));
    }

    private static boolean supported(Player player) {
        var body = player.getBoundingBox();
        var block = player.getWorld().getBlockAt((int) Math.floor(body.getCenterX()),
            (int) Math.floor(Math.nextDown(body.getMinY())), (int) Math.floor(body.getCenterZ()));
        // The loopback corpus uses full flat blocks. Check support in the
        // server geometry instead of using the client's on-ground flag.
        return !player.isFlying() && !player.isInsideVehicle() && block.getType().isOccluding()
            && block.getBoundingBox().getMaxY() == body.getMinY();
    }

    private void issue(Sample sample) {
        var step = STEPS[phase];
        int count = switch (step) {
            case STOP -> settings.stopSteps;
            case REVOKE -> settings.revokeSteps;
            default -> settings.movementSteps;
        };
        send(new Order(owner, phase + 1, count, step.direction, step.yaw), step.actions, sample);
    }

    private void send(Order order, int actions, Sample sample) {
        window = new PlayerWindow(order, actions, sample, settings.timeoutTicks, settings.motion, drivingStep);
        player.sendPluginMessage(plugin, PlayerWire.ORDER_CHANNEL, PlayerWire.encode(order));
    }

    private void finish() {
        var step = STEPS[phase];
        var after = window.observed();
        var before = window.start();
        require(window.observations() >= 2, "too few independent Paper observations");
        double x = after.position().x() - before.position().x();
        double z = after.position().z() - before.position().z();
        require(after.position().y() == before.position().y(), "unexpected vertical displacement");
        if (step == Step.STOP) {
            var previous = window.previous().position();
            require(Math.hypot(after.position().x() - previous.x(), after.position().z() - previous.z())
                <= settings.rest, "neutral input did not settle the observed body");
        } else {
            require(x >= settings.distance
                && (step == Step.DIAGONAL ? z >= settings.distance : Math.abs(z) <= settings.rest),
                "player did not move along the expected world axes");
        }
        advance(step, window.observations(), before, after);
    }

    private void advance(Step step, int observations, Sample before, Sample after) {
        var motion = window.kinematics();
        require(motion.outsideEstimateBound() == 0
            && (step == Step.STOP || (motion.estimates() > 0 && motion.ambiguousEstimates() == 0)),
            "Ground velocity estimates did not agree with client diagnostics: " + motion);
        plugin.getLogger().info("RGN_PLAYER_PASS " + step + " samples=" + observations
            + " dx=" + (after.position().x() - before.position().x())
            + " dz=" + (after.position().z() - before.position().z()) + " " + motion);
        if (++phase == STEPS.length) {
            finishProbe();
        }
    }

    private void finishProbe() {
        done = true;
        plugin.getLogger().info("RGN_PLAYER_DONE");
        Bukkit.shutdown();
    }

    private void fail(RuntimeException error) {
        done = true;
        if (nativePhase != null) {
            try {
                nativePhase.unresolved();
            } catch (RuntimeException failure) {
                error.addSuppressed(failure);
            }
        }
        if (nativeJump != null) {
            try {
                nativeJump.unresolved();
            } catch (RuntimeException failure) {
                error.addSuppressed(failure);
            }
        }
        if (nativeStep != null) {
            try {
                nativeStep.unresolved();
            } catch (RuntimeException failure) {
                error.addSuppressed(failure);
            }
        }
        if (nativeFlight != null) {
            try {
                nativeFlight.unresolved();
            } catch (RuntimeException failure) {
                error.addSuppressed(failure);
            }
        }
        if (modeProbe != null) {
            try {
                modeProbe.unresolved();
            } catch (RuntimeException failure) {
                error.addSuppressed(failure);
            }
        }
        plugin.getLogger().log(Level.SEVERE, "RGN_PLAYER_UNRESOLVED", error);
        Bukkit.shutdown();
    }

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new IllegalStateException(message);
        }
    }
}

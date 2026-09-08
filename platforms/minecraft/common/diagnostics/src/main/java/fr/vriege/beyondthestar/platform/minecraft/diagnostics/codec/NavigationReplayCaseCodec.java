package fr.vriege.beyondthestar.platform.minecraft.diagnostics.codec;

import fr.vriege.beyondthestar.platform.minecraft.contract.capture.WorldGeometry;
import fr.vriege.beyondthestar.platform.minecraft.contract.config.MinecraftNavigationSettings;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.PlayerCollisionEnvelope;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.PlayerMovementCapabilities;
import fr.vriege.beyondthestar.platform.minecraft.contract.player.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.diagnostics.model.NavigationReplayCase;
import java.io.BufferedInputStream;
import java.io.BufferedOutputStream;
import java.io.DataInputStream;
import java.io.DataOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.Objects;
import java.util.zip.GZIPInputStream;
import java.util.zip.GZIPOutputStream;

/** Stable compressed binary codec for portable {@code .btscase} artifacts. */
public final class NavigationReplayCaseCodec {
    private static final int MAGIC = 0x42545343;
    private static final int MAXIMUM_TRIANGLE_FLOATS = 4_000_000 * 9;

    private NavigationReplayCaseCodec() {}

    public static void write(OutputStream output, NavigationReplayCase replayCase) throws IOException {
        Objects.requireNonNull(output, "output");
        Objects.requireNonNull(replayCase, "replayCase");
        try (DataOutputStream data = new DataOutputStream(new BufferedOutputStream(new GZIPOutputStream(output)))) {
            data.writeInt(MAGIC);
            // Serialization always upgrades in-memory legacy cases to the current wire layout.
            data.writeInt(NavigationReplayCase.CURRENT_SCHEMA_VERSION);
            data.writeUTF(replayCase.sourceReportId());
            data.writeUTF(replayCase.profile());
            data.writeUTF(replayCase.observedOperation());
            data.writeUTF(replayCase.observedFailureType());
            data.writeDouble(replayCase.arrivalTolerance());
            writeSettings(data, replayCase.settings());
            writeVector(data, replayCase.requestedTarget());
            writePlayer(data, replayCase.playerFrame());
            writeGeometry(data, replayCase.geometry());
        }
    }

    public static NavigationReplayCase read(InputStream input) throws IOException {
        Objects.requireNonNull(input, "input");
        try (DataInputStream data = new DataInputStream(new BufferedInputStream(new GZIPInputStream(input)))) {
            if (data.readInt() != MAGIC) {
                throw new IOException("not a BeyondTheStars navigation replay case");
            }
            int schemaVersion = data.readInt();
            if (schemaVersion < NavigationReplayCase.MINIMUM_SCHEMA_VERSION
                    || schemaVersion > NavigationReplayCase.CURRENT_SCHEMA_VERSION) {
                throw new IOException("unsupported replay-case schema version: " + schemaVersion);
            }
            String sourceReportId = data.readUTF();
            String profile = data.readUTF();
            String observedOperation = data.readUTF();
            String observedFailureType = data.readUTF();
            double arrivalTolerance = data.readDouble();
            MinecraftNavigationSettings settings = readSettings(data, schemaVersion);
            WorldVector requestedTarget = readVector(data);
            PlayerFrame player = readPlayer(data);
            WorldGeometry geometry = readGeometry(data);
            return new NavigationReplayCase(
                    schemaVersion,
                    sourceReportId,
                    profile,
                    observedOperation,
                    observedFailureType,
                    geometry,
                    player,
                    requestedTarget,
                    arrivalTolerance,
                    settings);
        } catch (IllegalArgumentException failure) {
            throw new IOException("invalid navigation replay case", failure);
        }
    }

    private static void writeSettings(DataOutputStream data, MinecraftNavigationSettings settings) throws IOException {
        MinecraftNavigationSettings.Capture capture = settings.capture();
        data.writeInt(capture.blocksPerTick());
        data.writeInt(capture.maximumRouteChunks());
        data.writeInt(capture.maximumTriangles());
        data.writeInt(capture.corridorPaddingChunks());
        data.writeInt(capture.verticalMarginBlocks());
        MinecraftNavigationSettings.GroundMesh ground = settings.groundMesh();
        data.writeFloat(ground.cellSize());
        data.writeFloat(ground.cellHeight());
        data.writeFloat(ground.maximumWalkableSlopeDegrees());
        data.writeFloat(ground.maximumEdgeLength());
        data.writeFloat(ground.maximumEdgeError());
        data.writeInt(ground.minimumRegionSize());
        data.writeInt(ground.mergedRegionSize());
        data.writeInt(ground.maximumVerticesPerPolygon());
        data.writeFloat(ground.detailSampleDistance());
        data.writeFloat(ground.detailSampleMaximumError());
        data.writeInt(ground.spanMergeThreshold());
        data.writeLong(ground.maximumTriangles());
        data.writeLong(ground.maximumCellCount());
        data.writeLong(ground.maximumGeneratedLinks());
        MinecraftNavigationSettings.Query query = settings.query();
        data.writeLong(query.maximumPathPolygons());
        data.writeLong(query.maximumStraightPathPoints());
        data.writeFloat(query.preferredWallMargin());
        data.writeFloat(query.clearanceWeight());
        data.writeInt(query.smoothingIterations());
        data.writeLong(query.maximumExpandedNodes());
        MinecraftNavigationSettings.Agent agent = settings.agent();
        data.writeFloat(agent.maximumSpeed());
        data.writeFloat(agent.maximumAcceleration());
        data.writeFloat(agent.maximumDeceleration());
        data.writeFloat(agent.maximumJerk());
        data.writeFloat(agent.maximumTurnRateRadians());
        data.writeBoolean(agent.moveOnlyInFacingDirection());
        MinecraftNavigationSettings.Following following = settings.following();
        data.writeFloat(following.waypointTolerance());
        data.writeFloat(following.lookAheadDistance());
        data.writeFloat(following.slowdownDistance());
        data.writeFloat(following.keyboardSectorHysteresisDegrees());
        data.writeInt(settings.streaming().maximumCachedRegions());
        data.writeInt(settings.recovery().maximumAttempts());
        data.writeFloat(settings.recovery().nativeOperationTimeoutSeconds());
        data.writeFloat(settings.preview().sampleDistance());
        data.writeInt(settings.preview().maximumPoints());
    }

    private static MinecraftNavigationSettings readSettings(DataInputStream data, int schemaVersion)
            throws IOException {
        MinecraftNavigationSettings.Capture capture = new MinecraftNavigationSettings.Capture(
                data.readInt(), data.readInt(), data.readInt(), data.readInt(), data.readInt());
        MinecraftNavigationSettings.GroundMesh ground = new MinecraftNavigationSettings.GroundMesh(
                data.readFloat(),
                data.readFloat(),
                data.readFloat(),
                data.readFloat(),
                data.readFloat(),
                data.readInt(),
                data.readInt(),
                data.readInt(),
                data.readFloat(),
                data.readFloat(),
                data.readInt(),
                data.readLong(),
                data.readLong(),
                data.readLong());
        long maximumPathPolygons = data.readLong();
        long maximumStraightPathPoints = data.readLong();
        float preferredWallMargin = data.readFloat();
        float clearanceWeight = data.readFloat();
        int smoothingIterations = data.readInt();
        long maximumExpandedNodes = schemaVersion >= 2 ? data.readLong() : 250_000L;
        MinecraftNavigationSettings.Query query = new MinecraftNavigationSettings.Query(
                maximumPathPolygons,
                maximumStraightPathPoints,
                preferredWallMargin,
                clearanceWeight,
                smoothingIterations,
                maximumExpandedNodes);
        MinecraftNavigationSettings.Agent agent = new MinecraftNavigationSettings.Agent(
                data.readFloat(),
                data.readFloat(),
                data.readFloat(),
                data.readFloat(),
                data.readFloat(),
                data.readBoolean());
        MinecraftNavigationSettings.Following following;
        if (schemaVersion >= 5) {
            following = new MinecraftNavigationSettings.Following(
                    data.readFloat(), data.readFloat(), data.readFloat(), data.readFloat());
        } else if (schemaVersion >= 3) {
            following = new MinecraftNavigationSettings.Following(data.readFloat(), data.readFloat(), data.readFloat());
        } else {
            following = MinecraftNavigationSettings.Following.defaults();
        }
        MinecraftNavigationSettings.Streaming streaming = schemaVersion >= 4
                ? new MinecraftNavigationSettings.Streaming(data.readInt())
                : MinecraftNavigationSettings.Streaming.defaults();
        MinecraftNavigationSettings.Recovery recovery =
                new MinecraftNavigationSettings.Recovery(data.readInt(), data.readFloat());
        MinecraftNavigationSettings.Preview preview = schemaVersion >= 6
                ? new MinecraftNavigationSettings.Preview(data.readFloat(), data.readInt())
                : MinecraftNavigationSettings.Preview.defaults();
        return new MinecraftNavigationSettings(capture, ground, query, agent, following, streaming, recovery, preview);
    }

    private static void writeGeometry(DataOutputStream data, WorldGeometry geometry) throws IOException {
        writeVector(data, geometry.minimum());
        writeVector(data, geometry.maximum());
        writeVector(data, geometry.planningTarget());
        data.writeBoolean(geometry.finalTarget());
        float[] triangles = geometry.triangles();
        data.writeInt(triangles.length);
        for (float value : triangles) {
            data.writeFloat(value);
        }
    }

    private static WorldGeometry readGeometry(DataInputStream data) throws IOException {
        WorldVector minimum = readVector(data);
        WorldVector maximum = readVector(data);
        WorldVector planningTarget = readVector(data);
        boolean finalTarget = data.readBoolean();
        int floatCount = data.readInt();
        if (floatCount <= 0 || floatCount % 9 != 0 || floatCount > MAXIMUM_TRIANGLE_FLOATS) {
            throw new IOException("invalid replay geometry float count: " + floatCount);
        }
        float[] triangles = new float[floatCount];
        for (int index = 0; index < triangles.length; ++index) {
            triangles[index] = data.readFloat();
        }
        return new WorldGeometry(minimum, maximum, planningTarget, finalTarget, triangles);
    }

    private static void writePlayer(DataOutputStream data, PlayerFrame frame) throws IOException {
        data.writeLong(frame.tick());
        data.writeFloat(frame.deltaSeconds());
        writeVector(data, frame.position());
        writeVector(data, frame.velocity());
        data.writeFloat(frame.yawDegrees());
        data.writeFloat(frame.pitchDegrees());
        data.writeBoolean(frame.onGround());
        data.writeBoolean(frame.horizontalCollision());
        data.writeBoolean(frame.verticalCollision());
        PlayerMovementCapabilities movement = frame.movementCapabilities();
        data.writeDouble(movement.stepHeight());
        data.writeDouble(movement.jumpVelocity());
        data.writeDouble(movement.gravity());
        data.writeDouble(movement.movementSpeed());
        data.writeDouble(movement.safeFallDistance());
        PlayerCollisionEnvelope collision = frame.collisionEnvelope();
        data.writeDouble(collision.radius());
        data.writeDouble(collision.height());
    }

    private static PlayerFrame readPlayer(DataInputStream data) throws IOException {
        long tick = data.readLong();
        float deltaSeconds = data.readFloat();
        WorldVector position = readVector(data);
        WorldVector velocity = readVector(data);
        float yaw = data.readFloat();
        float pitch = data.readFloat();
        boolean onGround = data.readBoolean();
        boolean horizontalCollision = data.readBoolean();
        boolean verticalCollision = data.readBoolean();
        PlayerMovementCapabilities movement = new PlayerMovementCapabilities(
                data.readDouble(), data.readDouble(), data.readDouble(), data.readDouble(), data.readDouble());
        PlayerCollisionEnvelope collision = new PlayerCollisionEnvelope(data.readDouble(), data.readDouble());
        return new PlayerFrame(
                tick,
                deltaSeconds,
                position,
                velocity,
                yaw,
                pitch,
                onGround,
                horizontalCollision,
                verticalCollision,
                movement,
                collision);
    }

    private static void writeVector(DataOutputStream data, WorldVector value) throws IOException {
        data.writeDouble(value.x());
        data.writeDouble(value.y());
        data.writeDouble(value.z());
    }

    private static WorldVector readVector(DataInputStream data) throws IOException {
        return new WorldVector(data.readDouble(), data.readDouble(), data.readDouble());
    }
}

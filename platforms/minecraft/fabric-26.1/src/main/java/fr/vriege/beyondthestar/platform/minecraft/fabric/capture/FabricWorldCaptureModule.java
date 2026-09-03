package fr.vriege.beyondthestar.platform.minecraft.fabric.capture;

import fr.vriege.beyondthestar.platform.minecraft.contract.capture.CaptureChunkState;
import fr.vriege.beyondthestar.platform.minecraft.contract.capture.WorldCaptureChunk;
import fr.vriege.beyondthestar.platform.minecraft.contract.capture.WorldGeometry;
import fr.vriege.beyondthestar.platform.minecraft.contract.config.MinecraftNavigationSettings;
import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.event.EventPublisher;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationCaptureChunksEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationCaptureProgressEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationFailureEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationGeometryEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationStopEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationTargetEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.player.PlayerFrameEvent;
import fr.vriege.beyondthestar.platform.minecraft.runtime.EventRouter;
import fr.vriege.beyondthestar.platform.minecraft.runtime.PlatformModule;
import java.util.ArrayList;
import java.util.LinkedHashSet;
import java.util.List;
import net.minecraft.client.Minecraft;
import net.minecraft.client.multiplayer.ClientLevel;
import net.minecraft.client.player.LocalPlayer;
import net.minecraft.core.BlockPos;
import net.minecraft.core.Direction;
import net.minecraft.tags.FluidTags;
import net.minecraft.world.level.ChunkPos;
import net.minecraft.world.level.block.Block;
import net.minecraft.world.level.block.state.BlockState;
import net.minecraft.world.level.chunk.ChunkAccess;
import net.minecraft.world.level.chunk.LevelChunkSection;
import net.minecraft.world.level.levelgen.Heightmap;
import net.minecraft.world.level.material.FluidState;
import net.minecraft.world.phys.AABB;
import net.minecraft.world.phys.shapes.CollisionContext;
import net.minecraft.world.phys.shapes.VoxelShape;

public final class FabricWorldCaptureModule implements PlatformModule {
    private static final int PRIORITY = 400;
    private final MinecraftNavigationSettings.Capture settings;
    private Capture capture;

    public FabricWorldCaptureModule() {
        this(MinecraftNavigationSettings.defaults().capture());
    }

    public FabricWorldCaptureModule(MinecraftNavigationSettings.Capture settings) {
        this.settings = settings;
    }

    @Override
    public void install(EventRouter router) {
        router.subscribe(NavigationTargetEvent.class, PRIORITY, this::onTarget);
        router.subscribe(NavigationStopEvent.class, PRIORITY, (event, publisher) -> capture = null);
        router.subscribe(PlayerFrameEvent.class, PRIORITY, this::onFrame);
    }

    private void onTarget(NavigationTargetEvent event, EventPublisher publisher) {
        Minecraft minecraft = Minecraft.getInstance();
        if (minecraft.player == null || minecraft.level == null) {
            capture = null;
            return;
        }
        capture = new Capture(event.sequence(), minecraft.level, minecraft.player, event.target(), settings);
        publisher.publish(
                new NavigationCaptureChunksEvent(event.sequence(), capture.requestId, capture.chunkSnapshot()));
    }

    private void onFrame(PlayerFrameEvent event, EventPublisher publisher) {
        if (capture == null) {
            return;
        }
        WorldGeometry geometry;
        try {
            geometry = capture.step(settings.blocksPerTick());
        } catch (RuntimeException failure) {
            long requestId = capture.requestId;
            capture = null;
            publisher.publish(
                    NavigationFailureEvent.fromThrowable(event.sequence(), "world-capture-" + requestId, failure));
            return;
        }
        if (geometry != null) {
            long requestId = capture.requestId;
            publisher.publish(new NavigationCaptureChunksEvent(event.sequence(), requestId, capture.chunkSnapshot()));
            capture = null;
            publisher.publish(new NavigationGeometryEvent(event.sequence(), requestId, geometry));
        } else {
            publisher.publish(new NavigationCaptureProgressEvent(
                    event.sequence(), capture.requestId, capture.progress(), capture.triangles.triangleCount()));
            publisher.publish(
                    new NavigationCaptureChunksEvent(event.sequence(), capture.requestId, capture.chunkSnapshot()));
        }
    }

    private static final class Capture {
        private final long requestId;
        private final ClientLevel level;
        private final LocalPlayer player;
        private final List<ChunkPos> chunks;
        private final List<ChunkPos> routeChunks;
        private final WorldVector requestedTarget;
        private final int startY;
        private final FloatBuffer triangles;
        private final int minimumY;
        private final int maximumY;
        private final long blocksPerChunk;
        private final long totalWork;
        private final BlockPos.MutableBlockPos position = new BlockPos.MutableBlockPos();
        private final BlockPos.MutableBlockPos neighbor = new BlockPos.MutableBlockPos();
        private ChunkAccess currentChunk;
        private int chunkIndex;
        private int localX;
        private int localZ;
        private int y;

        private Capture(
                long requestId,
                ClientLevel level,
                LocalPlayer player,
                WorldVector target,
                MinecraftNavigationSettings.Capture settings) {
            this.requestId = requestId;
            this.level = level;
            this.player = player;
            BlockPos start = player.blockPosition();
            startY = start.getY();
            requestedTarget = target;
            routeChunks = route(
                    ChunkPos.containing(start),
                    ChunkPos.containing(BlockPos.containing(target.x(), target.y(), target.z())),
                    settings.maximumRouteChunks());
            chunks = expand(routeChunks, settings.corridorPaddingChunks());
            int targetY =
                    BlockPos.containing(target.x(), target.y(), target.z()).getY();
            minimumY = Math.max(level.getMinY(), Math.min(startY, targetY) - settings.verticalMarginBlocks());
            maximumY = Math.min(level.getMaxY(), Math.max(startY, targetY) + settings.verticalMarginBlocks() + 3);
            if (maximumY <= minimumY) {
                throw new IllegalArgumentException("navigation capture has an empty vertical range");
            }
            y = minimumY;
            blocksPerChunk = 16L * 16L * (maximumY - minimumY);
            totalWork = Math.multiplyExact(blocksPerChunk, chunks.size());
            triangles = new FloatBuffer(settings.maximumTriangles());
        }

        private WorldGeometry step(int budget) {
            int visited = 0;
            CollisionContext collisionContext = CollisionContext.of(player);
            while (chunkIndex < chunks.size() && visited < budget) {
                ChunkPos chunk = chunks.get(chunkIndex);
                if (!level.hasChunk(chunk.x(), chunk.z())) {
                    advanceChunk();
                    continue;
                }
                if (currentChunk == null) {
                    currentChunk = level.getChunk(chunk.x(), chunk.z());
                }
                if (skipEmptySection()) {
                    continue;
                }
                int worldX = chunk.getMinBlockX() + localX;
                int worldZ = chunk.getMinBlockZ() + localZ;
                position.set(worldX, y, worldZ);
                BlockState state = currentChunk.getBlockState(position);
                FluidState fluid = state.getFluidState();
                if (fluid.is(FluidTags.LAVA)) {
                    triangles.addHazardSurface(worldX, y + fluid.getHeight(level, position), worldZ);
                }
                if (!state.isAir()) {
                    VoxelShape collisionShape = state.getCollisionShape(level, position, collisionContext);
                    boolean fullBlock = Block.isShapeFullBlock(collisionShape);
                    for (AABB box : collisionShape.toAabbs()) {
                        AABB worldBox = box.move(worldX, y, worldZ);
                        if (fullBlock) {
                            triangles.addBox(
                                    worldBox,
                                    !hasFullCollision(Direction.DOWN, collisionContext),
                                    !hasFullCollision(Direction.UP, collisionContext),
                                    !hasFullCollision(Direction.NORTH, collisionContext),
                                    !hasFullCollision(Direction.SOUTH, collisionContext),
                                    !hasFullCollision(Direction.WEST, collisionContext),
                                    !hasFullCollision(Direction.EAST, collisionContext));
                        } else {
                            triangles.addBox(worldBox, true, true, true, true, true, true);
                        }
                    }
                }
                advanceBlock();
                ++visited;
            }
            if (chunkIndex < chunks.size()) {
                return null;
            }
            if (triangles.size == 0) {
                throw new IllegalStateException("loaded corridor contains no collision geometry");
            }
            int minimumX =
                    chunks.stream().mapToInt(ChunkPos::getMinBlockX).min().orElseThrow();
            int minimumZ =
                    chunks.stream().mapToInt(ChunkPos::getMinBlockZ).min().orElseThrow();
            int maximumX = chunks.stream()
                    .mapToInt(chunk -> chunk.getMaxBlockX() + 1)
                    .max()
                    .orElseThrow();
            int maximumZ = chunks.stream()
                    .mapToInt(chunk -> chunk.getMaxBlockZ() + 1)
                    .max()
                    .orElseThrow();
            ChunkPos requestedChunk = ChunkPos.containing(
                    BlockPos.containing(requestedTarget.x(), requestedTarget.y(), requestedTarget.z()));
            ChunkPos routeEnd = routeChunks.get(routeChunks.size() - 1);
            boolean finalTarget = routeEnd.equals(requestedChunk) && level.hasChunk(routeEnd.x(), routeEnd.z());
            WorldVector planningTarget = finalTarget ? requestedTarget : frontierTarget();
            return new WorldGeometry(
                    new WorldVector(minimumX, minimumY, minimumZ),
                    new WorldVector(maximumX, maximumY, maximumZ),
                    planningTarget,
                    finalTarget,
                    triangles.toArray());
        }

        private boolean hasFullCollision(Direction direction, CollisionContext collisionContext) {
            neighbor.setWithOffset(position, direction);
            if (!level.hasChunk(neighbor.getX() >> 4, neighbor.getZ() >> 4)) {
                return false;
            }
            BlockState neighborState = currentChunk != null
                            && currentChunk.getPos().x() == neighbor.getX() >> 4
                            && currentChunk.getPos().z() == neighbor.getZ() >> 4
                    ? currentChunk.getBlockState(neighbor)
                    : level.getBlockState(neighbor);
            return Block.isShapeFullBlock(neighborState.getCollisionShape(level, neighbor, collisionContext));
        }

        private boolean skipEmptySection() {
            LevelChunkSection section = currentChunk.getSection(level.getSectionIndex(y));
            if (!section.hasOnlyAir() || section.hasFluid()) {
                return false;
            }
            y = Math.min(maximumY, ((y >> 4) + 1) << 4);
            if (y >= maximumY) {
                advanceColumn();
            }
            return true;
        }

        private double progress() {
            long column = (long) localX * 16L + localZ;
            long positionInChunk = column * (maximumY - minimumY) + (y - minimumY);
            long completed = Math.min(totalWork, chunkIndex * blocksPerChunk + positionInChunk);
            return totalWork == 0L ? 1.0 : (double) completed / totalWork;
        }

        private List<WorldCaptureChunk> chunkSnapshot() {
            List<WorldCaptureChunk> result = new ArrayList<>(chunks.size());
            for (int index = 0; index < chunks.size(); ++index) {
                ChunkPos chunk = chunks.get(index);
                boolean loaded = level.hasChunk(chunk.x(), chunk.z());
                CaptureChunkState state;
                if (!loaded) {
                    state = CaptureChunkState.UNAVAILABLE;
                } else if (index < chunkIndex) {
                    state = CaptureChunkState.CAPTURED;
                } else if (index == chunkIndex) {
                    state = CaptureChunkState.CAPTURING;
                } else {
                    state = CaptureChunkState.PENDING;
                }
                result.add(new WorldCaptureChunk(
                        new WorldVector(chunk.getMinBlockX(), minimumY, chunk.getMinBlockZ()),
                        new WorldVector(chunk.getMaxBlockX() + 1, maximumY, chunk.getMaxBlockZ() + 1),
                        routeChunks.contains(chunk),
                        state));
            }
            return List.copyOf(result);
        }

        private void advanceBlock() {
            if (++y < maximumY) {
                return;
            }
            advanceColumn();
        }

        private void advanceColumn() {
            y = minimumY;
            if (++localZ < 16) {
                return;
            }
            localZ = 0;
            if (++localX < 16) {
                return;
            }
            advanceChunk();
        }

        private void advanceChunk() {
            ++chunkIndex;
            currentChunk = null;
            localX = 0;
            localZ = 0;
            y = minimumY;
        }

        private WorldVector frontierTarget() {
            ChunkPos frontier = routeChunks.get(0);
            for (ChunkPos chunk : routeChunks) {
                if (!level.hasChunk(chunk.x(), chunk.z())) {
                    break;
                }
                frontier = chunk;
            }
            int x = frontier.getMiddleBlockX();
            int z = frontier.getMiddleBlockZ();
            int surfaceY;
            try {
                surfaceY = level.getHeight(Heightmap.Types.MOTION_BLOCKING, x, z);
            } catch (RuntimeException ignored) {
                surfaceY = startY;
            }
            return new WorldVector(x + 0.5, surfaceY, z + 0.5);
        }

        private static List<ChunkPos> route(ChunkPos start, ChunkPos goal, int maximumChunks) {
            List<ChunkPos> result = new ArrayList<>();
            int x = start.x();
            int z = start.z();
            int dx = Math.abs(goal.x() - x);
            int dz = Math.abs(goal.z() - z);
            int stepX = Integer.compare(goal.x(), x);
            int stepZ = Integer.compare(goal.z(), z);
            int error = dx - dz;
            while (true) {
                result.add(new ChunkPos(x, z));
                if ((x == goal.x() && z == goal.z()) || result.size() == maximumChunks) {
                    return List.copyOf(result);
                }
                int doubled = error * 2;
                if (doubled > -dz) {
                    error -= dz;
                    x += stepX;
                }
                if (doubled < dx) {
                    error += dx;
                    z += stepZ;
                }
            }
        }

        private static List<ChunkPos> expand(List<ChunkPos> route, int padding) {
            LinkedHashSet<ChunkPos> result = new LinkedHashSet<>();
            for (ChunkPos chunk : route) {
                for (int offsetX = -padding; offsetX <= padding; ++offsetX) {
                    for (int offsetZ = -padding; offsetZ <= padding; ++offsetZ) {
                        result.add(new ChunkPos(chunk.x() + offsetX, chunk.z() + offsetZ));
                    }
                }
            }
            return List.copyOf(result);
        }
    }

    private static final class FloatBuffer {
        private final int maximumTriangles;
        private float[] values = new float[16_384];
        private int size;

        private FloatBuffer(int maximumTriangles) {
            this.maximumTriangles = maximumTriangles;
        }

        private void addBox(
                AABB box, boolean down, boolean up, boolean north, boolean south, boolean west, boolean east) {
            float x0 = (float) box.minX;
            float y0 = (float) box.minY;
            float z0 = (float) box.minZ;
            float x1 = (float) box.maxX;
            float y1 = (float) box.maxY;
            float z1 = (float) box.maxZ;
            if (up) {
                addQuad(x0, y1, z0, x0, y1, z1, x1, y1, z1, x1, y1, z0);
            }
            if (down) {
                addQuad(x0, y0, z0, x1, y0, z0, x1, y0, z1, x0, y0, z1);
            }
            if (north) {
                addQuad(x0, y0, z0, x0, y1, z0, x1, y1, z0, x1, y0, z0);
            }
            if (south) {
                addQuad(x1, y0, z1, x1, y1, z1, x0, y1, z1, x0, y0, z1);
            }
            if (west) {
                addQuad(x0, y0, z1, x0, y1, z1, x0, y1, z0, x0, y0, z0);
            }
            if (east) {
                addQuad(x1, y0, z0, x1, y1, z0, x1, y1, z1, x1, y0, z1);
            }
        }

        private void addQuad(
                float ax,
                float ay,
                float az,
                float bx,
                float by,
                float bz,
                float cx,
                float cy,
                float cz,
                float dx,
                float dy,
                float dz) {
            add(ax, ay, az);
            add(bx, by, bz);
            add(cx, cy, cz);
            add(ax, ay, az);
            add(cx, cy, cz);
            add(dx, dy, dz);
        }

        /** Downward winding keeps a fluid surface in the raster field while marking it non-walkable. */
        private void addHazardSurface(float x, float y, float z) {
            addQuad(x, y, z, x + 1.0F, y, z, x + 1.0F, y, z + 1.0F, x, y, z + 1.0F);
        }

        private void add(float x, float y, float z) {
            ensure(size + 3);
            values[size++] = x;
            values[size++] = y;
            values[size++] = z;
        }

        private void ensure(int required) {
            if (required > maximumTriangles * 9) {
                throw new IllegalStateException(
                        "world capture exceeded the " + maximumTriangles + " triangle memory budget");
            }
            if (required > values.length) {
                values = java.util.Arrays.copyOf(values, Math.max(required, values.length * 2));
            }
        }

        private float[] toArray() {
            return java.util.Arrays.copyOf(values, size);
        }

        private long triangleCount() {
            return size / 9L;
        }
    }
}

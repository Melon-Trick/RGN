package fr.vriege.beyondthestar.platform.minecraft.fabric;

import fr.vriege.beyondthestar.platform.minecraft.contract.WorldGeometry;
import fr.vriege.beyondthestar.platform.minecraft.contract.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationGeometryEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationFailureEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationStopEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationTargetEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.PlayerFrameEvent;
import fr.vriege.beyondthestar.platform.minecraft.runtime.EventRouter;
import fr.vriege.beyondthestar.platform.minecraft.runtime.PlatformModule;
import java.util.ArrayList;
import java.util.LinkedHashSet;
import java.util.List;
import net.minecraft.client.Minecraft;
import net.minecraft.client.multiplayer.ClientLevel;
import net.minecraft.core.BlockPos;
import net.minecraft.world.level.ChunkPos;
import net.minecraft.world.level.levelgen.Heightmap;
import net.minecraft.world.level.block.state.BlockState;
import net.minecraft.world.phys.AABB;
import net.minecraft.world.phys.shapes.CollisionContext;

public final class FabricWorldCaptureModule implements PlatformModule {
    private static final int PRIORITY = 400;
    private static final int BLOCK_BUDGET_PER_TICK = 30_000;
    private Capture capture;

    @Override
    public void install(EventRouter router) {
        router.subscribe(NavigationTargetEvent.class, PRIORITY, this::onTarget);
        router.subscribe(NavigationStopEvent.class, PRIORITY, (event, publisher) -> capture = null);
        router.subscribe(PlayerFrameEvent.class, PRIORITY, this::onFrame);
    }

    private void onTarget(
        NavigationTargetEvent event,
        fr.vriege.beyondthestar.platform.minecraft.event.EventPublisher publisher
    ) {
        Minecraft minecraft = Minecraft.getInstance();
        if (minecraft.player == null || minecraft.level == null) {
            capture = null;
            return;
        }
        capture = new Capture(
            event.sequence(), minecraft.level, minecraft.player.blockPosition(), event.target());
    }

    private void onFrame(
        PlayerFrameEvent event,
        fr.vriege.beyondthestar.platform.minecraft.event.EventPublisher publisher
    ) {
        if (capture == null) {
            return;
        }
        WorldGeometry geometry;
        try {
            geometry = capture.step(BLOCK_BUDGET_PER_TICK);
        } catch (RuntimeException failure) {
            long requestId = capture.requestId;
            capture = null;
            publisher.publish(new NavigationFailureEvent(
                event.sequence(), "world-capture-" + requestId,
                failure.getMessage() == null ? failure.getClass().getSimpleName()
                    : failure.getMessage()));
            return;
        }
        if (geometry != null) {
            long requestId = capture.requestId;
            capture = null;
            publisher.publish(new NavigationGeometryEvent(event.sequence(), requestId, geometry));
        }
    }

    private static final class Capture {
        private final long requestId;
        private final ClientLevel level;
        private final List<ChunkPos> chunks;
        private final List<ChunkPos> routeChunks;
        private final WorldVector requestedTarget;
        private final int startY;
        private final FloatBuffer triangles = new FloatBuffer();
        private final int minimumY;
        private final int maximumY;
        private final BlockPos.MutableBlockPos position = new BlockPos.MutableBlockPos();
        private int chunkIndex;
        private int localX;
        private int localZ;
        private int y;

        private Capture(long requestId, ClientLevel level, BlockPos start, WorldVector target) {
            this.requestId = requestId;
            this.level = level;
            minimumY = level.getMinY();
            maximumY = level.getMaxY();
            startY = start.getY();
            requestedTarget = target;
            y = minimumY;
            routeChunks = route(
                new ChunkPos(start),
                new ChunkPos(BlockPos.containing(target.x(), target.y(), target.z())));
            chunks = expand(routeChunks);
        }

        private WorldGeometry step(int budget) {
            int visited = 0;
            while (chunkIndex < chunks.size() && visited < budget) {
                ChunkPos chunk = chunks.get(chunkIndex);
                if (!level.hasChunk(chunk.x, chunk.z)) {
                    advanceChunk();
                    continue;
                }
                int worldX = chunk.getMinBlockX() + localX;
                int worldZ = chunk.getMinBlockZ() + localZ;
                position.set(worldX, y, worldZ);
                BlockState state = level.getBlockState(position);
                if (!state.isAir()) {
                    for (AABB box : state.getCollisionShape(
                             level, position, CollisionContext.empty()).toAabbs()) {
                        triangles.addBox(box.move(worldX, y, worldZ));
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
            int minimumX = chunks.stream().mapToInt(ChunkPos::getMinBlockX).min().orElseThrow();
            int minimumZ = chunks.stream().mapToInt(ChunkPos::getMinBlockZ).min().orElseThrow();
            int maximumX = chunks.stream().mapToInt(chunk -> chunk.getMaxBlockX() + 1).max().orElseThrow();
            int maximumZ = chunks.stream().mapToInt(chunk -> chunk.getMaxBlockZ() + 1).max().orElseThrow();
            boolean finalTarget = level.hasChunk(
                routeChunks.get(routeChunks.size() - 1).x,
                routeChunks.get(routeChunks.size() - 1).z);
            WorldVector planningTarget = finalTarget ? requestedTarget : frontierTarget();
            return new WorldGeometry(
                new WorldVector(minimumX, minimumY, minimumZ),
                new WorldVector(maximumX, maximumY, maximumZ),
                planningTarget,
                finalTarget,
                triangles.toArray());
        }

        private void advanceBlock() {
            if (++y < maximumY) {
                return;
            }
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
            localX = 0;
            localZ = 0;
            y = minimumY;
        }

        private WorldVector frontierTarget() {
            ChunkPos frontier = routeChunks.get(0);
            for (ChunkPos chunk : routeChunks) {
                if (!level.hasChunk(chunk.x, chunk.z)) {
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

        private static List<ChunkPos> route(ChunkPos start, ChunkPos goal) {
            List<ChunkPos> result = new ArrayList<>();
            int x = start.x;
            int z = start.z;
            int dx = Math.abs(goal.x - x);
            int dz = Math.abs(goal.z - z);
            int stepX = Integer.compare(goal.x, x);
            int stepZ = Integer.compare(goal.z, z);
            int error = dx - dz;
            while (true) {
                result.add(new ChunkPos(x, z));
                if (x == goal.x && z == goal.z) {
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

        private static List<ChunkPos> expand(List<ChunkPos> route) {
            LinkedHashSet<ChunkPos> result = new LinkedHashSet<>();
            for (ChunkPos chunk : route) {
                for (int offsetX = -2; offsetX <= 2; ++offsetX) {
                    for (int offsetZ = -2; offsetZ <= 2; ++offsetZ) {
                        result.add(new ChunkPos(chunk.x + offsetX, chunk.z + offsetZ));
                    }
                }
            }
            return List.copyOf(result);
        }
    }

    private static final class FloatBuffer {
        private float[] values = new float[16_384];
        private int size;

        private void addBox(AABB box) {
            float x0 = (float) box.minX;
            float y0 = (float) box.minY;
            float z0 = (float) box.minZ;
            float x1 = (float) box.maxX;
            float y1 = (float) box.maxY;
            float z1 = (float) box.maxZ;
            addQuad(x0,y1,z0, x0,y1,z1, x1,y1,z1, x1,y1,z0);
            addQuad(x0,y0,z0, x1,y0,z0, x1,y0,z1, x0,y0,z1);
            addQuad(x0,y0,z0, x0,y1,z0, x1,y1,z0, x1,y0,z0);
            addQuad(x1,y0,z1, x1,y1,z1, x0,y1,z1, x0,y0,z1);
            addQuad(x0,y0,z1, x0,y1,z1, x0,y1,z0, x0,y0,z0);
            addQuad(x1,y0,z0, x1,y1,z0, x1,y1,z1, x1,y0,z1);
        }

        private void addQuad(
            float ax, float ay, float az, float bx, float by, float bz,
            float cx, float cy, float cz, float dx, float dy, float dz
        ) {
            add(ax,ay,az); add(bx,by,bz); add(cx,cy,cz);
            add(ax,ay,az); add(cx,cy,cz); add(dx,dy,dz);
        }

        private void add(float x, float y, float z) {
            ensure(size + 3);
            values[size++] = x;
            values[size++] = y;
            values[size++] = z;
        }

        private void ensure(int required) {
            if (required > values.length) {
                values = java.util.Arrays.copyOf(values, Math.max(required, values.length * 2));
            }
        }

        private float[] toArray() {
            return java.util.Arrays.copyOf(values, size);
        }
    }
}

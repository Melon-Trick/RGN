package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.geometry.VoxelCoordinate;
import fr.vriege.beyondthestar.navigation.world.BoundaryFace;
import fr.vriege.beyondthestar.navigation.world.ChunkBoundary;
import fr.vriege.beyondthestar.navigation.world.ChunkLimits;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import fr.vriege.beyondthestar.navigation.world.WorldArchiveLimits;
import fr.vriege.beyondthestar.navigation.world.WorldChunk;
import fr.vriege.beyondthestar.navigation.world.WorldDelta;
import fr.vriege.beyondthestar.runtime.NativeException;
import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.OutputStream;
import java.util.Arrays;
import java.util.List;

final class JavaArchiveTest {
    private JavaArchiveTest() {}

    static void run() {
        try {
            runIo();
        } catch (IOException failure) {
            throw new AssertionError("archive I/O", failure);
        }
    }

    private static void runIo() throws IOException {
        var sdk = BeyondTheStars.loadDefault();
        var bounds = new Bounds3(Vec3.ZERO, new Vec3(8, 8, 8));
        byte[] serialized;
        try (var volume = sdk.createVolume(VolumeConfig.defaults(bounds, 1));
                var unloaded = sdk.createVolume(VolumeConfig.defaults(bounds, 1));
                var chunk = sdk.chunk(List.of(volume));
                var archive = sdk.worldArchive()) {
            var adjacent = new ChunkBoundary.Adjacent(unloaded.id(), 123);
            var boundary = new ChunkBoundary(0, 0, 0, BoundaryFace.MINIMUM_X.bit(), true, List.of(adjacent));
            check(adjacent.volume() != volume.id(), "unloaded neighbour has a distinct identity");
            chunk.boundaries(List.of(boundary));
            check(chunk.boundary(0).equals(boundary), "boundary access");
            try (var decoded = sdk.readChunk(chunk.toBytes(), ChunkLimits.defaults())) {
                check(decoded.boundary(0).equals(boundary), "chunk codec retains adjacency");
                check(decoded.info().bounds().orElseThrow().equals(bounds), "chunk bounds");
            }
            archive.addChunk(new WorldChunk(5, 1024, chunk));
            var delta = new WorldDelta(1, 5, bounds, List.of(new VoxelCoordinate(1, 1, 1)));
            archive.addDelta(delta);
            check(archive.delta(0).equals(delta), "delta roundtrip");
            check(archive.applyDeltas().voxelsChanged() == 1, "occupancy repaired");
            serialized = archive.toBytes();
            var hostFailure = new IOException("host disk failure");
            try {
                archive.writeTo(new OutputStream() {
                    @Override
                    public void write(int value) throws IOException {
                        throw hostFailure;
                    }
                });
                throw new AssertionError("I/O error hidden");
            } catch (IOException expected) {
                check(expected == hostFailure, "original I/O exception");
            }
            check(Arrays.equals(serialized, archive.toBytes()), "successful retry after write failure");
            var output = new ByteArrayOutputStream() {
                @Override
                public synchronized void write(byte[] bytes, int offset, int length) {
                    try {
                        archive.clear();
                        throw new AssertionError("reentrant mutation accepted");
                    } catch (NativeException expected) {
                    }
                    super.write(bytes, offset, length);
                }
            };
            archive.writeTo(output);
            check(Arrays.equals(serialized, output.toByteArray()), "callback admission leaves archive unchanged");
            archive.clear();
            check(archive.info().chunkCount() == 0, "clear");
            var generated = archive.prepare(List.of(new WorldChunk(5, 1024, chunk)), s -> s.workerCount(1));
            check(generated.chunks() == 1 && generated.boundaryVoxels() > 0, "native boundary preparation");
            check(chunk.info().boundaryCount() == 1, "preparation did not modify input");
            try {
                archive.rebuild(List.of(new WorldChunk(9, 1024, chunk)), s -> s.workerCount(1));
                throw new AssertionError("unknown replacement accepted");
            } catch (NativeException expected) {
            }
            check(archive.info().chunkCount() == 1, "failed rebuild retains generation");
            check(
                    archive.rebuild(List.of(new WorldChunk(5, 1024, chunk)), s -> s.workerCount(1))
                                    .chunksRebuilt()
                            == 1,
                    "incremental rebuild");
            var retained = archive.chunk(0);
            archive.clear();
            try (var owned = retained.data();
                    var child = owned.volume(0)) {
                check(owned.info().volumeCount() == 1, "child survives archive clear");
                owned.clearVolumes();
                check(owned.info().bounds().isEmpty(), "empty bounds");
                owned.addVolume(child);
                check(owned.replaceOccupied(bounds, List.of()).voxelsChanged() == 1, "chunk repair");
            }
        }
        try (var memory = sdk.readWorldArchive(serialized, WorldArchiveLimits.defaults());
                var streaming = sdk.streaming(s -> s.memoryBudgetBytes(100000))) {
            var shortReads = new ByteArrayInputStream(serialized) {
                @Override
                public synchronized int read(byte[] data, int offset, int size) {
                    return super.read(data, offset, Math.min(3, size));
                }
            };
            try (var decoded = sdk.readWorldArchive(shortReads, WorldArchiveLimits.defaults())) {
                check(Arrays.equals(serialized, decoded.toBytes()), "short reads exact roundtrip");
            }
            memory.install(streaming);
            memory.clear();
            streaming.addInvoker(new Vec3(4, 4, 4), 1, 2);
            streaming.update();
            check(streaming.stats().loadedChunks() == 1, "native loaders retain installed payload");
            reject(() -> sdk.readWorldArchive(serialized, WorldArchiveLimits.configure(s -> s.maximumArchiveBytes(8))));
            reject(() -> sdk.readWorldArchive(
                    Arrays.copyOf(serialized, serialized.length - 1), WorldArchiveLimits.defaults()));
            byte[] corrupt = serialized.clone();
            corrupt[corrupt.length - 1] ^= 1;
            reject(() -> sdk.readWorldArchive(corrupt, WorldArchiveLimits.defaults()));
        }
        System.out.println("Java archive contracts passed");
    }

    private static void reject(Runnable operation) {
        try {
            operation.run();
            throw new AssertionError("invalid archive accepted");
        } catch (NativeException expected) {
        }
    }

    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }
}

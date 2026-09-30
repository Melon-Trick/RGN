package fr.vriege.beyondthestar.navigation.world;

import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeHandles;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.internal.world.semantic.NativeSemantics;
import fr.vriege.beyondthestar.navigation.query.NavigationPath;
import fr.vriege.beyondthestar.navigation.query.QueryPolicyOperation;
import fr.vriege.beyondthestar.navigation.query.RetainedQueryPolicy;
import fr.vriege.beyondthestar.runtime.NativeException;
import fr.vriege.beyondthestar.runtime.NativeResource;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;
import java.util.Set;
import java.util.function.BiConsumer;
import java.util.function.Consumer;

/** Owned native generation. Policies retain the generation after this handle closes. */
@SuppressWarnings("exports")
public final class SemanticSnapshot extends NativeResource {
    /** Infrastructure owner.
     * @param runtime library
     * @param handle owned capture
     * @hidden */
    public SemanticSnapshot(NativeFunctions runtime, MemorySegment handle) {
        super(runtime, handle);
    }
    /** Generation metadata.
     * @param revision captured revision
     * @param count number of areas */
    public record Info(long revision, long count) {}
    /** Native annotation of one discrete path point.
     * @param pathPointIndex original point index
     * @param area selected area */
    public record Annotation(long pathPointIndex, SemanticArea area) {}
    /** Reads the captured generation metadata.
     * @return generation metadata */
    public Info info() {
        try (var arena = Arena.ofConfined()) {
            var revision = arena.allocate(JAVA_LONG);
            var count = arena.allocate(JAVA_LONG);
            nativeFunctions().semantics().semanticSnapshotInfo(handle(), revision, count);
            return new Info(revision.get(JAVA_LONG, 0), count.get(JAVA_LONG, 0));
        }
    }
    /** Copies all captured areas in native insertion order.
     * @return immutable values */
    public List<SemanticArea> areas() {
        int count = Math.toIntExact(info().count());
        var result = new ArrayList<SemanticArea>(count);
        try (var arena = Arena.ofConfined()) {
            var out = NativeStructures.structure(arena, NativeAbi.SemanticArea.SIZE);
            for (int i = 0; i < count; i++) {
                nativeFunctions().semantics().semanticSnapshotArea(handle(), i, out);
                result.add(NativeSemantics.read(out));
            }
        }
        return List.copyOf(result);
    }
    /** Looks up a captured identity.
     * @param id area identity
     * @return matching area */
    public Optional<SemanticArea> area(long id) {
        return readMatch((arena, out) -> nativeFunctions().semantics().semanticSnapshotFind(handle(), id, out));
    }
    /** Resolves overlapping regions at a position.
     * @param point provider-frame position
     * @return highest-priority area, ties resolved by lowest identity */
    public Optional<SemanticArea> resolve(Vec3 point) {
        return readMatch((arena, out) -> {
            var p = arena.allocate(NativeAbi.Size.VEC3, JAVA_FLOAT.byteAlignment());
            NativeGeometry.writeVec3(p, 0, point);
            nativeFunctions().semantics().semanticSnapshotResolve(handle(), p, out);
        });
    }

    private Optional<SemanticArea> readMatch(BiConsumer<Arena, MemorySegment> read) {
        try (var arena = Arena.ofConfined()) {
            var out = NativeStructures.structure(arena, NativeAbi.SemanticArea.SIZE);
            read.accept(arena, out);
            return Optional.of(NativeSemantics.read(out));
        } catch (NativeException failure) {
            if (failure.status() == NativeStatus.NOT_READY) return Optional.empty();
            throw failure;
        }
    }
    /** Samples each point through the native resolver; this does not create executable links.
     * @param path owned route
     * @return native annotations */
    public List<Annotation> annotate(NavigationPath path) {
        return path.borrow(nativeFunctions(), route -> {
            try (var arena = Arena.ofConfined()) {
                var count = arena.allocate(JAVA_LONG);
                nativeFunctions().semantics().semanticSnapshotAnnotate(handle(), route, MemorySegment.NULL, 0, count);
                int size = Math.toIntExact(count.get(JAVA_LONG, 0));
                var data = arena.allocate(Math.multiplyExact((long) size, NativeAbi.SemanticAnnotation.SIZE), 8);
                nativeFunctions().semantics().semanticSnapshotAnnotate(handle(), route, data, size, count);
                var result = new ArrayList<Annotation>(size);
                for (int i = 0; i < size; i++) {
                    var item = data.asSlice(
                            (long) i * NativeAbi.SemanticAnnotation.SIZE, NativeAbi.SemanticAnnotation.SIZE);
                    result.add(new Annotation(
                            item.get(JAVA_LONG, NativeAbi.SemanticAnnotation.PATH_POINT_INDEX),
                            NativeSemantics.read(
                                    item.asSlice(NativeAbi.SemanticAnnotation.AREA, NativeAbi.SemanticArea.SIZE))));
                }
                return List.copyOf(result);
            }
        });
    }
    /** Retains the default native filter and cost policy.
     * @return native policy with default admission */
    public RetainedQueryPolicy policy() {
        return policy(SemanticPolicyConfig.defaults());
    }
    /** Retains a configured native policy.
     * @param config admission options
     * @return native filter/cost policy; close explicitly */
    public RetainedQueryPolicy policy(SemanticPolicyConfig config) {
        return NativeHandles.create(
                arena -> nativeFunctions()
                        .semantics()
                        .semanticSnapshotPolicy(handle(), NativeSemantics.policy(arena, config), arena),
                value -> new RetainedQueryPolicy(
                        nativeFunctions(),
                        value,
                        Set.of(QueryPolicyOperation.FILTER, QueryPolicyOperation.TRAVERSAL_COST)),
                nativeFunctions().policy()::queryPolicyDestroy);
    }
    /** Configures and retains a native policy.
     * @param configure admission setup
     * @return retained native policy */
    public RetainedQueryPolicy policy(Consumer<SemanticPolicySetup> configure) {
        return policy(SemanticPolicyConfig.configure(configure));
    }

    @Override
    protected void destroy(MemorySegment value) {
        nativeFunctions().semantics().semanticSnapshotDestroy(value);
    }
}

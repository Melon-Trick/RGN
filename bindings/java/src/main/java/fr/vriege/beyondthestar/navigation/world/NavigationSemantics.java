package fr.vriege.beyondthestar.navigation.world;

import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeHandles;
import fr.vriege.beyondthestar.internal.world.semantic.NativeSemantics;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;

/** Native revisioned area store. Captured generations are independent of subsequent edits. */
@SuppressWarnings("exports")
public final class NavigationSemantics extends NativeResource {
    /** Infrastructure owner.
     * @param runtime library
     * @param handle owned store
     * @hidden */
    public NavigationSemantics(NativeFunctions runtime, MemorySegment handle) {
        super(runtime, handle);
    }
    /** Inserts when identity is zero, otherwise updates an existing area.
     * @param area metadata
     * @return assigned or preserved identity */
    public long put(SemanticArea area) {
        try (var arena = Arena.ofConfined()) {
            var out = arena.allocate(JAVA_LONG);
            nativeFunctions().semantics().semanticPut(handle(), NativeSemantics.write(arena, area), out);
            return out.get(JAVA_LONG, 0);
        }
    }
    /** Removes an existing identity; absent identities report NOT_READY.
     * @param id area identity */
    public void remove(long id) {
        nativeFunctions().semantics().semanticRemove(handle(), id);
    }
    /** Clears current areas without invalidating captures. */
    public void clear() {
        nativeFunctions().semantics().semanticClear(handle());
    }
    /** Reads the current generation.
     * @return current native revision */
    public long revision() {
        try (var arena = Arena.ofConfined()) {
            var out = arena.allocate(JAVA_LONG);
            nativeFunctions().semantics().semanticRevision(handle(), out);
            return out.get(JAVA_LONG, 0);
        }
    }
    /** Captures the current generation atomically.
     * @return independently owned immutable generation */
    public SemanticSnapshot snapshot() {
        return NativeHandles.create(
                arena -> nativeFunctions().semantics().semanticSnapshot(handle(), arena),
                value -> new SemanticSnapshot(nativeFunctions(), value),
                nativeFunctions().semantics()::semanticSnapshotDestroy);
    }

    @Override
    protected void destroy(MemorySegment value) {
        nativeFunctions().semantics().semanticDestroy(value);
    }
}

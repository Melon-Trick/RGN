package fr.vriege.beyondthestar.navigation.world;

import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeHandles;
import fr.vriege.beyondthestar.internal.planning.modifiers.NativeModifiers;
import fr.vriege.beyondthestar.navigation.query.NavigationPath;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.List;
import java.util.Optional;

/** Native semantic-region store with bounded invalidation history. */
@SuppressWarnings("exports")
public final class NavigationModifiers extends NativeResource {
    /** Infrastructure owner.
     * @param runtime native library
     * @param handle owned store
     * @hidden */
    public NavigationModifiers(NativeFunctions runtime, MemorySegment handle) {
        super(runtime, handle);
    }

    @Override
    protected void destroy(MemorySegment value) {
        nativeFunctions().modifiers().modifiersDestroy(value);
    }
    /** Adds a region, assigning a fresh identity.
     * @param value region
     * @return assigned identity */
    public long add(ModifierVolume value) {
        try (var arena = Arena.ofConfined()) {
            var out = arena.allocate(JAVA_LONG);
            nativeFunctions().modifiers().modifiersAdd(handle(), NativeModifiers.write(arena, value), out);
            return out.get(JAVA_LONG, 0);
        }
    }
    /** Replaces an existing region; an absent identity reports NOT_READY.
     * @param value replacement */
    public void update(ModifierVolume value) {
        try (var arena = Arena.ofConfined()) {
            nativeFunctions().modifiers().modifiersUpdate(handle(), NativeModifiers.write(arena, value));
        }
    }
    /** Removes an existing identity; absent identities report NOT_READY.
     * @param id identity */
    public void remove(long id) {
        nativeFunctions().modifiers().modifiersRemove(handle(), id);
    }
    /** Removes all regions. */
    public void clear() {
        nativeFunctions().modifiers().modifiersClear(handle());
    }
    /** Current invalidation revision.
     * @return revision */
    public long revision() {
        try (var arena = Arena.ofConfined()) {
            var out = arena.allocate(JAVA_LONG);
            nativeFunctions().modifiers().modifiersRevision(handle(), out);
            return out.get(JAVA_LONG, 0);
        }
    }
    /** Conservative native path invalidation, including history overflow.
     * @param path retained route
     * @param sinceRevision last observed revision
     * @return affected */
    public boolean pathAffected(NavigationPath path, long sinceRevision) {
        return path.borrow(nativeFunctions(), route -> {
            try (var arena = Arena.ofConfined()) {
                var out = arena.allocate(JAVA_INT);
                nativeFunctions().modifiers().modifiersPathAffected(handle(), route, sinceRevision, out);
                return out.get(JAVA_INT, 0) != 0;
            }
        });
    }
    /** Captures an independently owned immutable generation.
     * @return snapshot */
    public ModifierSnapshot snapshot() {
        return NativeHandles.create(
                arena -> nativeFunctions().modifiers().modifiersSnapshot(handle(), arena),
                value -> new ModifierSnapshot(nativeFunctions(), value),
                nativeFunctions().modifiers()::modifierSnapshotDestroy);
    }
    /** Captures all current regions.
     * @return regions */
    public List<ModifierVolume> modifiers() {
        try (var state = snapshot()) {
            return state.volumes();
        }
    }
    /** Finds an identity in one captured generation.
     * @param id identity
     * @return region if present */
    public Optional<ModifierVolume> modifier(long id) {
        return modifiers().stream().filter(value -> value.id() == id).findFirst();
    }
}

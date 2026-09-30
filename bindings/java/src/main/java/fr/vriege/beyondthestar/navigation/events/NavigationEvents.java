package fr.vriege.beyondthestar.navigation.events;

import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;

/** Native bounded stream shared by producers. Closing this handle does not stop attached producers.
 * Drain removes the oldest retained events. Capacity pressure drops oldest events and increments
 * the loss counter. Reads and producers use the native synchronization contract.
 */
@SuppressWarnings("exports")
public final class NavigationEvents extends NativeResource {
    /** Infrastructure constructor.
     * @param functions runtime
     * @param handle owned stream
     * @hidden */
    public NavigationEvents(NativeFunctions functions, MemorySegment handle) {
        super(functions, handle);
    }
    /** Reads lifetime counters.
     * @return stream counters */
    public EventStreamStats stats() {
        return withBorrowedHandle(owner -> {
            try (var arena = Arena.ofConfined()) {
                var output = NativeStructures.structure(arena, NativeAbi.EventStats.SIZE);
                nativeFunctions().events().eventsGetStats(owner, output);
                return new EventStreamStats(
                        output.get(JAVA_LONG, NativeAbi.EventStats.BUFFERED),
                        output.get(JAVA_LONG, NativeAbi.EventStats.PUBLISHED),
                        output.get(JAVA_LONG, NativeAbi.EventStats.DROPPED));
            }
        });
    }
    /** Removes up to the requested number of events in publication order.
     * @param maximum maximum count, zero leaves the stream unchanged
     * @return immutable copied events, valid after closing the stream */
    public List<NavigationEvent> drain(int maximum) {
        if (maximum < 0) throw new IllegalArgumentException("negative event drain capacity");
        return withBorrowedHandle(owner -> {
            try (var arena = Arena.ofConfined()) {
                var data = arena.allocate((long) maximum * NativeAbi.Event.SIZE, 8);
                var count = arena.allocate(JAVA_LONG);
                nativeFunctions().events().eventsDrain(owner, data, maximum, count);
                int size = Math.toIntExact(count.get(JAVA_LONG, 0));
                var result = new ArrayList<NavigationEvent>(size);
                for (int i = 0; i < size; ++i)
                    result.add(read(data.asSlice((long) i * NativeAbi.Event.SIZE, NativeAbi.Event.SIZE)));
                return List.copyOf(result);
            }
        });
    }

    private static NavigationEvent read(MemorySegment event) {
        long id = event.get(JAVA_LONG, NativeAbi.Event.IDENTITY), detail = event.get(JAVA_LONG, NativeAbi.Event.DETAIL);
        int phase = event.get(JAVA_INT, NativeAbi.Event.PHASE);
        NavigationEvent.Payload payload =
                switch (event.get(JAVA_INT, NativeAbi.Event.KIND)) {
                    case 1 ->
                        new NavigationEvent.Query(
                                id,
                                NavigationEvent.QueryPhase.values()[phase],
                                detail == 0
                                        ? Optional.empty()
                                        : Optional.of(
                                                NavigationEvent.PathOutcome.values()[Math.toIntExact(detail - 1)]));
                    case 2 -> new NavigationEvent.Chunk(id, NavigationEvent.ChunkPhase.values()[phase], detail);
                    case 3 ->
                        new NavigationEvent.Registry(
                                id,
                                NavigationEvent.RegistryPhase.values()[phase],
                                NavigationEvent.RegistryKind.values()[Math.toIntExact(detail)]);
                    default -> throw new IllegalStateException("unknown native event kind");
                };
        return new NavigationEvent(
                event.get(JAVA_LONG, NativeAbi.Event.SEQUENCE),
                event.get(JAVA_LONG, NativeAbi.Event.TIMESTAMP_NANOSECONDS),
                payload);
    }

    @Override
    protected void destroy(MemorySegment handle) {
        nativeFunctions().events().eventsDestroy(handle);
    }
}

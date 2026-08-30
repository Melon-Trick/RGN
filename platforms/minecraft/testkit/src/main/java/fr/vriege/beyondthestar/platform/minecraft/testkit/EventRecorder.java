package fr.vriege.beyondthestar.platform.minecraft.testkit;

import fr.vriege.beyondthestar.platform.minecraft.event.EventPublisher;
import fr.vriege.beyondthestar.platform.minecraft.event.PlatformEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.PlatformEventListener;
import java.util.ArrayList;
import java.util.List;

/** Reusable event observer that exposes immutable snapshots to deterministic tests. */
public final class EventRecorder<E extends PlatformEvent> implements PlatformEventListener<E> {
    private final List<E> events = new ArrayList<>();

    @Override
    public void onEvent(E event, EventPublisher publisher) {
        events.add(event);
    }

    public List<E> events() {
        return List.copyOf(events);
    }

    public E last() {
        if (events.isEmpty()) {
            throw new IllegalStateException("no event was recorded");
        }
        return events.getLast();
    }
}

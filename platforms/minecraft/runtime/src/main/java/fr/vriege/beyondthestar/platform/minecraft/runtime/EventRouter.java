package fr.vriege.beyondthestar.platform.minecraft.runtime;

import fr.vriege.beyondthestar.platform.minecraft.event.EventPublisher;
import fr.vriege.beyondthestar.platform.minecraft.event.PlatformEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.PlatformEventListener;
import java.util.ArrayDeque;
import java.util.ArrayList;
import java.util.Comparator;
import java.util.HashMap;
import java.util.List;
import java.util.Map;
import java.util.Objects;

/**
 * Thread-confined, typed event router with deterministic priority and FIFO reentrant publication.
 * Registration is closed before the first game tick, so dispatch performs no reflective lookup or
 * concurrent synchronization.
 */
public final class EventRouter implements EventPublisher {
    private static final Comparator<Subscriber<?>> SUBSCRIBER_ORDER =
        Comparator.<Subscriber<?>, Integer>comparing(Subscriber::priority)
            .reversed()
            .thenComparingLong(Subscriber::registrationOrder);

    private final Thread ownerThread = Thread.currentThread();
    private final Map<Class<? extends PlatformEvent>, List<Subscriber<?>>> subscribers =
        new HashMap<>();
    private final ArrayDeque<PlatformEvent> pending = new ArrayDeque<>();
    private long registrationOrder;
    private boolean dispatching;
    private boolean sealed;

    public <E extends PlatformEvent> void subscribe(
        Class<E> eventType,
        int priority,
        PlatformEventListener<? super E> listener
    ) {
        requireOwnerThread();
        if (sealed) {
            throw new IllegalStateException("event router registrations are sealed");
        }
        Objects.requireNonNull(eventType, "eventType");
        Objects.requireNonNull(listener, "listener");
        subscribers.computeIfAbsent(eventType, ignored -> new ArrayList<>())
            .add(new Subscriber<>(priority, registrationOrder++, listener));
    }

    public void seal() {
        requireOwnerThread();
        subscribers.values().forEach(list -> list.sort(SUBSCRIBER_ORDER));
        sealed = true;
    }

    @Override
    public void publish(PlatformEvent event) {
        requireOwnerThread();
        if (!sealed) {
            throw new IllegalStateException("event router must be sealed before publication");
        }
        pending.addLast(Objects.requireNonNull(event, "event"));
        if (dispatching) {
            return;
        }

        dispatching = true;
        try {
            while (!pending.isEmpty()) {
                dispatch(pending.removeFirst());
            }
        } catch (RuntimeException | Error failure) {
            pending.clear();
            throw failure;
        } finally {
            dispatching = false;
        }
    }

    private void dispatch(PlatformEvent event) {
        List<Subscriber<?>> eventSubscribers = subscribers.get(event.getClass());
        if (eventSubscribers == null) {
            return;
        }
        for (Subscriber<?> subscriber : eventSubscribers) {
            subscriber.dispatch(event, this);
        }
    }

    private void requireOwnerThread() {
        if (Thread.currentThread() != ownerThread) {
            throw new IllegalStateException("platform events must run on the owning client thread");
        }
    }

    private record Subscriber<E extends PlatformEvent>(
        int priority,
        long registrationOrder,
        PlatformEventListener<? super E> listener
    ) {
        @SuppressWarnings("unchecked")
        void dispatch(PlatformEvent event, EventPublisher publisher) {
            listener.onEvent((E) event, publisher);
        }
    }
}

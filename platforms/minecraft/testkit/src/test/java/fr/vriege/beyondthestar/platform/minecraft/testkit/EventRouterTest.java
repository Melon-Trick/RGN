package fr.vriege.beyondthestar.platform.minecraft.testkit;

import static org.junit.jupiter.api.Assertions.assertEquals;

import fr.vriege.beyondthestar.platform.minecraft.event.PlatformEvent;
import fr.vriege.beyondthestar.platform.minecraft.runtime.EventRouter;
import java.util.ArrayList;
import java.util.List;
import org.junit.jupiter.api.Test;

final class EventRouterTest {
    @Test
    void preservesPriorityAndQueuesReentrantEvents() {
        EventRouter router = new EventRouter();
        List<String> calls = new ArrayList<>();
        router.subscribe(TestEvent.class, 0,
            (event, publisher) -> calls.add("low-" + event.name()));
        router.subscribe(TestEvent.class, 100, (event, publisher) -> {
            calls.add("high-" + event.name());
            if (event.name().equals("first")) {
                publisher.publish(new TestEvent(1L, "second"));
            }
        });
        router.seal();

        router.publish(new TestEvent(0L, "first"));

        assertEquals(
            List.of("high-first", "low-first", "high-second", "low-second"), calls);
    }

    private record TestEvent(long sequence, String name) implements PlatformEvent {}
}

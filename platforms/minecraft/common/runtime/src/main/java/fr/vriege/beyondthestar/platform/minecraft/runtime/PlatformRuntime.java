package fr.vriege.beyondthestar.platform.minecraft.runtime;

import fr.vriege.beyondthestar.platform.minecraft.contract.camera.CameraIntent;
import fr.vriege.beyondthestar.platform.minecraft.contract.capture.WorldGeometry;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementIntent;
import fr.vriege.beyondthestar.platform.minecraft.contract.player.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.event.PlatformEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.PlatformEventListener;
import fr.vriege.beyondthestar.platform.minecraft.event.camera.CameraIntentEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.movement.MovementIntentEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationGeometryEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationRequestMode;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationStopEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationTargetEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.player.PlayerFrameEvent;
import java.util.ArrayList;
import java.util.List;
import java.util.Objects;

public final class PlatformRuntime {
    private final EventRouter events;
    private long nextSequence;

    private PlatformRuntime(EventRouter events) {
        this.events = events;
    }

    public static Builder builder() {
        return new Builder();
    }

    public long tick(PlayerFrame frame) {
        long sequence = nextSequence();
        events.publish(new PlayerFrameEvent(sequence, frame));
        return sequence;
    }

    public long navigateTo(WorldVector target, double arrivalTolerance) {
        return requestNavigation(target, arrivalTolerance, NavigationRequestMode.EXECUTE);
    }

    public long previewTo(WorldVector target, double arrivalTolerance) {
        return requestNavigation(target, arrivalTolerance, NavigationRequestMode.PREVIEW);
    }

    private long requestNavigation(WorldVector target, double arrivalTolerance, NavigationRequestMode mode) {
        long sequence = nextSequence();
        events.publish(new NavigationTargetEvent(sequence, target, arrivalTolerance, mode));
        return sequence;
    }

    public long publishGeometry(long requestId, WorldGeometry geometry) {
        long sequence = nextSequence();
        events.publish(new NavigationGeometryEvent(sequence, requestId, geometry));
        return sequence;
    }

    public long stopNavigation() {
        long sequence = nextSequence();
        events.publish(new NavigationStopEvent(sequence));
        return sequence;
    }

    public long submitMovement(MovementIntent intent) {
        long sequence = nextSequence();
        events.publish(new MovementIntentEvent(sequence, intent));
        return sequence;
    }

    public long submitCamera(CameraIntent intent) {
        long sequence = nextSequence();
        events.publish(new CameraIntentEvent(sequence, intent));
        return sequence;
    }

    public void publish(PlatformEvent event) {
        events.publish(event);
    }

    private long nextSequence() {
        if (nextSequence == Long.MAX_VALUE) {
            throw new IllegalStateException("platform event sequence exhausted");
        }
        return nextSequence++;
    }

    public static final class Builder {
        private final EventRouter router = new EventRouter();
        private final List<PlatformModule> modules = new ArrayList<>();
        private boolean built;

        public Builder install(PlatformModule module) {
            requireNotBuilt();
            modules.add(Objects.requireNonNull(module, "module"));
            return this;
        }

        public <E extends PlatformEvent> Builder observe(
                Class<E> eventType, int priority, PlatformEventListener<? super E> listener) {
            requireNotBuilt();
            router.subscribe(eventType, priority, listener);
            return this;
        }

        public PlatformRuntime build() {
            requireNotBuilt();
            built = true;
            modules.forEach(module -> module.install(router));
            router.seal();
            return new PlatformRuntime(router);
        }

        private void requireNotBuilt() {
            if (built) {
                throw new IllegalStateException("platform runtime builder was already consumed");
            }
        }
    }
}

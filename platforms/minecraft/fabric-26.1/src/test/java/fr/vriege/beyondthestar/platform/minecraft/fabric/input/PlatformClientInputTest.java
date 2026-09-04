package fr.vriege.beyondthestar.platform.minecraft.fabric.input;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertTrue;

import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementActuation;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementKeyChord;
import fr.vriege.beyondthestar.platform.minecraft.event.movement.MovementActuationEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.movement.MovementKeyChordEvent;
import fr.vriege.beyondthestar.platform.minecraft.fabric.actuation.FabricMovementActuator;
import fr.vriege.beyondthestar.platform.minecraft.runtime.EventRouter;
import net.minecraft.client.player.ClientInput;
import net.minecraft.world.entity.player.Input;
import net.minecraft.world.phys.Vec2;
import org.junit.jupiter.api.Test;

final class PlatformClientInputTest {
    @Test
    void usesTheSelectedKeyboardChordAsTheOnlyMovementAuthority() {
        FabricMovementActuator actuator =
                actuatorWith(new MovementActuation(-0.25F, 0.5F, true, true, false, true), new MovementKeyChord(1, 1));
        PlatformClientInput input = new PlatformClientInput(new StubInput(), actuator);

        input.tick();

        float diagonalAxis = (float) (1.0 / Math.sqrt(2.0));
        assertEquals(-diagonalAxis, input.getMoveVector().x, 1.0E-6F);
        assertEquals(diagonalAxis, input.getMoveVector().y, 1.0E-6F);
        assertTrue(input.keyPresses.forward());
        assertTrue(input.keyPresses.right());
        assertTrue(input.keyPresses.jump());
        assertTrue(input.keyPresses.sprint());
    }

    @Test
    void neverMovesWhenTheDigitalChordIsIdle() {
        FabricMovementActuator actuator =
                actuatorWith(new MovementActuation(1.0F, -1.0F, false, false, false, true), MovementKeyChord.idle());
        PlatformClientInput input = new PlatformClientInput(new StubInput(), actuator);

        input.tick();

        assertEquals(0.0F, input.getMoveVector().x, 1.0E-6F);
        assertEquals(0.0F, input.getMoveVector().y, 1.0E-6F);
        assertFalse(input.keyPresses.forward());
        assertFalse(input.keyPresses.backward());
        assertFalse(input.keyPresses.left());
        assertFalse(input.keyPresses.right());
    }

    @Test
    void delegatesUnmodifiedInputWhileNavigationIsIdle() {
        PlatformClientInput input = new PlatformClientInput(
                new StubInput(), actuatorWith(MovementActuation.idle(), MovementKeyChord.idle()));

        input.tick();

        assertEquals(1.0F, input.getMoveVector().x, 1.0E-6F);
        assertEquals(0.0F, input.getMoveVector().y, 1.0E-6F);
        assertTrue(input.keyPresses.left());
        assertFalse(input.keyPresses.right());
    }

    private static FabricMovementActuator actuatorWith(MovementActuation command, MovementKeyChord chord) {
        FabricMovementActuator actuator = new FabricMovementActuator();
        EventRouter router = new EventRouter();
        actuator.install(router);
        router.seal();
        router.publish(new MovementActuationEvent(0L, command));
        router.publish(new MovementKeyChordEvent(0L, chord));
        return actuator;
    }

    private static final class StubInput extends ClientInput {
        @Override
        public void tick() {
            keyPresses = new Input(false, false, true, false, false, false, false);
            moveVector = new Vec2(1.0F, 0.0F);
        }
    }
}

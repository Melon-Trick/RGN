package fr.vriege.beyondthestar.platform.minecraft.fabric;

import fr.vriege.beyondthestar.platform.minecraft.contract.MovementActuation;
import net.minecraft.client.player.ClientInput;
import net.minecraft.world.entity.player.Input;
import net.minecraft.world.phys.Vec2;

/** Decorates vanilla input and substitutes logical movement only while navigation is active. */
final class PlatformClientInput extends ClientInput {
    private static final float DIGITAL_THRESHOLD = 1.0E-4F;

    private final ClientInput delegate;
    private final FabricMovementActuator actuator;

    PlatformClientInput(ClientInput delegate, FabricMovementActuator actuator) {
        this.delegate = delegate;
        this.actuator = actuator;
    }

    @Override
    public void tick() {
        delegate.tick();
        MovementActuation command = actuator.latest();
        if (!command.active()) {
            keyPresses = delegate.keyPresses;
            moveVector = delegate.getMoveVector();
            return;
        }

        float left = -command.strafe();
        moveVector = new Vec2(left, command.forward());
        keyPresses = new Input(
            command.forward() > DIGITAL_THRESHOLD,
            command.forward() < -DIGITAL_THRESHOLD,
            left > DIGITAL_THRESHOLD,
            left < -DIGITAL_THRESHOLD,
            command.jump(),
            command.crouch(),
            command.sprint());
    }

    ClientInput delegate() {
        return delegate;
    }
}

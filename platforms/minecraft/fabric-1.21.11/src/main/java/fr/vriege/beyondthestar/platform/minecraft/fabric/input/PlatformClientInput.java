package fr.vriege.beyondthestar.platform.minecraft.fabric.input;

import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementActuation;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementKeyChord;
import fr.vriege.beyondthestar.platform.minecraft.fabric.actuation.FabricMovementActuator;
import net.minecraft.client.player.ClientInput;
import net.minecraft.world.entity.player.Input;
import net.minecraft.world.phys.Vec2;

public final class PlatformClientInput extends ClientInput {
    private static final float DIGITAL_THRESHOLD = 1.0E-4F;

    private final ClientInput delegate;
    private final FabricMovementActuator actuator;

    public PlatformClientInput(ClientInput delegate, FabricMovementActuator actuator) {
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
        Vec2 requestedDirection = new Vec2(left, command.forward());
        float lengthSquared = requestedDirection.lengthSquared();
        moveVector = lengthSquared <= DIGITAL_THRESHOLD
                ? Vec2.ZERO
                : lengthSquared > 1.0F ? requestedDirection.normalized() : requestedDirection;
        MovementKeyChord chord = actuator.latestChord();
        keyPresses = new Input(
                chord.forward() > 0,
                chord.forward() < 0,
                chord.strafe() < 0,
                chord.strafe() > 0,
                command.jump(),
                command.crouch(),
                command.sprint());
    }

    public ClientInput delegate() {
        return delegate;
    }
}
